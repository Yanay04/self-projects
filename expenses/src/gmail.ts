// Finds the "[EXP]" mails through the user's Gmail connector.

import type { IMailSource } from "../include/i_mail_source.ts";
import type { Connectors } from "../include/platform.ts";
import type { DateText, Mail } from "../include/types.ts";
import { Dates } from "./dates.ts";

interface Message
{
    id: string;
    date: string;
    subject?: string;
    labelIds?: string[];
    plaintextBody?: string;
}

interface Thread
{
    id: string;
    messageCount?: number;
    messages?: Message[];
}

interface SearchPage
{
    threads?: Thread[];
    nextPageToken?: string;
}

const SERVER = "Gmail";
const PAGE_SIZE = 50;
const MAX_PARALLEL_READS = 5;

// Long enough to answer a permission question on the first call.
const CALL_TIMEOUT_MS = 60000;
const SUBJECT = /^\s*\[exp\]/i;

function IsNew(message: Message, knownIds: ReadonlySet<string>): boolean
{
    return SUBJECT.test(message.subject ?? "") && !knownIds.has(message.id);
}

// Runs action on every item, at most limit at a time. The results keep the
// order of the items. After a failure no other item is started.
async function MapParallel<T, R>(items: readonly T[], limit: number,
    action: (item: T) => Promise<R>): Promise<R[]>
{
    const results: R[] = [];
    let next = 0;

    async function Work(): Promise<void>
    {
        while (items.length > next)
        {
            // No await between reading next and advancing it, so two workers
            // never take the same item.
            const index = next;

            next += 1;

            try
            {
                results[index] = await action(items[index]!);
            }
            catch (error)
            {
                next = items.length;
                throw error;
            }
        }
    }

    await Promise.all(Array.from({ length: limit }, Work));

    return results;
}

export class Gmail implements IMailSource
{
    private readonly m_connectors: Connectors;
    private readonly m_timeoutMs: number;

    // timeoutMs limits each call, not the whole load.
    constructor(connectors: Connectors, timeoutMs = CALL_TIMEOUT_MS)
    {
        this.m_connectors = connectors;
        this.m_timeoutMs = timeoutMs;
    }

    async Load(knownIds: ReadonlySet<string>, since: DateText): Promise<Mail[]>
    {
        const threads = await this.FindThreads(since);
        const unread = threads.filter((thread) =>
        {
            const listed = thread.messages ?? [];

            // A search result lists only some of a long thread's messages.
            return listed.length !== thread.messageCount ||
                listed.some((message) => IsNew(message, knownIds));
        });
        const read = await MapParallel(unread, MAX_PARALLEL_READS,
            (thread) => this.ReadThread(thread.id));

        // Only mail that this account really sent is trusted.
        return read.flat()
            .filter((message) => IsNew(message, knownIds) &&
                (message.labelIds ?? []).includes("SENT"))
            .sort((a, b) => Date.parse(a.date) - Date.parse(b.date))
            .map((message) => ({
                id: message.id,
                subject: message.subject ?? "",
                body: message.plaintextBody ?? "",
                date: Dates.Local(message.date)
            }));
    }

    private async FindThreads(since: DateText): Promise<Thread[]>
    {
        const query = "from:me to:me subject:exp after:" +
            since.replaceAll("-", "/");
        const threads: Thread[] = [];
        let pageToken = "";

        do
        {
            const page = await this.Call<SearchPage>("search_threads",
                { query, pageSize: PAGE_SIZE,
                    ...("" === pageToken ? {} : { pageToken }) });

            threads.push(...(page?.threads ?? []));
            pageToken = page?.nextPageToken ?? "";
        }
        while ("" !== pageToken);

        return threads;
    }

    private async ReadThread(threadId: string): Promise<Message[]>
    {
        const thread = await this.Call<Thread>("get_thread",
            { threadId, messageFormat: "PLAIN_TEXT" });

        return thread?.messages ?? [];
    }

    private async Call<T>(tool: string, input: object): Promise<T | undefined>
    {
        const signal = AbortSignal.timeout(this.m_timeoutMs);

        try
        {
            // Bank texts are private: do not leave copies in the call cache.
            const { payload } = await this.m_connectors.callTool(SERVER,
                tool, input, { cache: false, signal });

            return payload as T | undefined;
        }
        catch (error)
        {
            // Reading again is safe, so the next automatic run may retry.
            throw signal.aborted
                ? { code: "timeout", retryable: true } : error;
        }
    }
}
