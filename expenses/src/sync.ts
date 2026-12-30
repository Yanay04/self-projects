// Moves new mails into the store, by request and automatically.

import type { IMailSource } from "../include/i_mail_source.ts";
import type { IStore } from "../include/i_store.ts";
import type { ISync, SyncStatus } from "../include/i_sync.ts";
import type { PlatformError } from "../include/platform.ts";
import type {
    CategoryMemory, DateText, Entry, Mail
} from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Classifier } from "./classifier.ts";
import { Dates } from "./dates.ts";
import { Importer } from "./importer.ts";
import { Recurring } from "./recurring.ts";

const MS_PER_DAY = 24 * 60 * 60 * 1000;
const FIRST_SYNC_DAYS = 365;
const OVERLAP_DAYS = 14;

interface Change
{
    entry: Entry;
    base: Entry | undefined;
}

export class Sync implements ISync
{
    private readonly m_store: IStore;
    private readonly m_findSource: () => Promise<IMailSource | null>;
    private readonly m_onStatus: (status: SyncStatus) => void;
    private m_isRunning = false;
    private m_canRunAuto = true;

    // findSource gives null when this view has no access to mail.
    constructor(store: IStore, findSource: () => Promise<IMailSource | null>,
        onStatus: (status: SyncStatus) => void)
    {
        this.m_store = store;
        this.m_findSource = findSource;
        this.m_onStatus = onStatus;
    }

    async Run(): Promise<void>
    {
        if (this.m_store.isReady && !this.m_isRunning)
        {
            this.m_isRunning = true;
            this.m_onStatus({ state: "running" });

            const status = await this.Import();

            this.m_isRunning = false;
            this.m_onStatus(status);
        }
    }

    async RunAuto(): Promise<void>
    {
        if (this.m_canRunAuto)
        {
            await this.Run();
        }
        else
        {
            await this.RunLocal();
        }
    }

    // Monthly expenses fall due also while mail waits for the user. The status
    // keeps showing why the mail failed.
    private async RunLocal(): Promise<void>
    {
        if (this.m_store.isReady && !this.m_isRunning)
        {
            this.m_isRunning = true;

            try
            {
                await this.SaveChanges([]);
            }
            catch
            {
                // The next run tries again.
            }

            this.m_isRunning = false;
        }
    }

    private async Import(): Promise<SyncStatus>
    {
        let status: SyncStatus = { state: "unavailable" };

        try
        {
            // Rules apply to stored entries also when mail is not available.
            const local = await this.SaveChanges([]);
            const source = await this.m_findSource();

            if (null !== source)
            {
                status = { state: "done",
                    changed: local + await this.ImportFrom(source) };
            }

            this.m_canRunAuto = true;
        }
        catch (error)
        {
            const { code, retryable } = error as PlatformError;

            this.m_canRunAuto = true === retryable;
            status = { state: "failed", code };
        }

        return status;
    }

    private async ImportFrom(source: IMailSource): Promise<number>
    {
        const knownIds = new Set(this.m_store.entries.flatMap(
            (entry) => entry.sources.map(({ mailId }) => mailId)));

        return this.SaveChanges(
            await source.Load(knownIds, this.StartDate()));
    }

    private async SaveChanges(mails: Mail[]): Promise<number>
    {
        let choices = this.Choices();
        let changes = this.FindChanges(mails);
        let saved = 0;

        while (0 < changes.length)
        {
            const { entry, base } = changes[0]!;

            // The user may have changed the entry, a rule or a remembered
            // category while an earlier entry was being saved. Writing ours
            // would ignore that, so decide again.
            if (base === this.Stored(entry.id) && choices === this.Choices())
            {
                await this.m_store.Save(entry);
                saved += 1;
                changes = changes.slice(1);
            }
            else
            {
                choices = this.Choices();
                changes = this.FindChanges(mails);
            }
        }

        return saved;
    }

    // What the monthly expenses, the mails and the category rules change now,
    // each with the stored entry it was based on.
    private FindChanges(mails: Mail[]): Change[]
    {
        const { settings, recurring } = this.m_store;
        const all = new Map(this.m_store.entries
            .map((entry) => [entry.id, entry]));
        const changed = new Map<string, Entry>();
        const add = (entries: Entry[]): void => entries.forEach((entry) =>
        {
            all.set(entry.id, entry);
            changed.set(entry.id, entry);
        });
        const memory = this.ListedMemory();
        const listed = Categories.Listed(settings, "expense");
        const rules = (settings.rules ?? [])
            .filter(({ category }) => listed.includes(category));

        // Each step sees what the one before it changed.
        add(Recurring.Due([...all.values()], recurring,
            Dates.Local(Date.now())));
        add(Importer.ImportMails([...all.values()], mails, memory));
        add(Classifier.Classify([...all.values()], memory, rules));

        return [...changed.values()]
            .map((entry) => ({ entry, base: this.Stored(entry.id) }));
    }

    // As text, because the store may rebuild these objects unchanged.
    private Choices(): string
    {
        const { memory, settings, recurring } = this.m_store;

        return JSON.stringify([memory, settings, recurring]);
    }

    // The store keeps the same object for as long as an entry is unchanged.
    private Stored(id: string): Entry | undefined
    {
        return this.m_store.entries.find((entry) => id === entry.id);
    }

    // Reads a little further back than the newest imported mail.
    private StartDate(): DateText
    {
        const newest = this.m_store.entries
            .filter((entry) => 0 < entry.sources.length && !entry.edited)
            .map((entry) => entry.date).sort().at(-1);
        const from = undefined === newest
            ? Date.now() - FIRST_SYNC_DAYS * MS_PER_DAY
            : Date.parse(newest) - OVERLAP_DAYS * MS_PER_DAY;

        return new Date(from).toISOString().slice(0, 10);
    }

    // A category the user removed from the list is no longer applied.
    private ListedMemory(): CategoryMemory
    {
        const listed = Categories.Listed(this.m_store.settings, "expense");

        return Object.fromEntries(Object.entries(this.m_store.memory)
            .filter(([, category]) => listed.includes(category)));
    }
}
