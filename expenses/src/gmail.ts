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
const SUBJECT = /^\s*\[exp\]/i;

// Bank texts are private: do not leave copies in the call cache.
const OPTIONS = { cache: false };

function IsNew(message: Message, knownIds: ReadonlySet<string>): boolean
{
    return SUBJECT.test(message.subject ?? "") && !knownIds.has(message.id);
}

export class Gmail implements IMailSource
{
    private readonly m_connectors: Connectors;

    constructor(connectors: Connectors)
    {
        this.m_connectors = connectors;
    }

    async Load(knownIds: ReadonlySet<string>, since: DateText): Promise<Mail[]>
    {
        const messages: Message[] = [];

        for (const thread of await this.FindThreads(since))
        {
            const listed = thread.messages ?? [];

            // A search result lists only some of a long thread's messages.
            if (listed.length !== thread.messageCount ||
                listed.some((message) => IsNew(message, knownIds)))
            {
                messages.push(...await this.ReadThread(thread.id));
            }
        }

        // Only mail that this account really sent is trusted.
        return messages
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
        const { payload } = await this.m_connectors.callTool(SERVER, tool,
            input, OPTIONS);

        return payload as T | undefined;
    }
}
