// Moves new mails into the store, by request and automatically.

import type { IMailSource } from "../include/i_mail_source.ts";
import type { IStore } from "../include/i_store.ts";
import type { ISync, SyncStatus } from "../include/i_sync.ts";
import type { PlatformError } from "../include/platform.ts";
import type { CategoryMemory, DateText } from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Importer } from "./importer.ts";

const MS_PER_DAY = 24 * 60 * 60 * 1000;
const FIRST_SYNC_DAYS = 365;
const OVERLAP_DAYS = 14;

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
    }

    private async Import(): Promise<SyncStatus>
    {
        let status: SyncStatus = { state: "unavailable" };

        try
        {
            const source = await this.m_findSource();

            if (null !== source)
            {
                status = { state: "done",
                    changed: await this.ImportFrom(source) };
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
        const mails = await source.Load(knownIds, this.StartDate());
        const changed = Importer.ImportMails(this.m_store.entries, mails,
            this.ListedMemory());

        for (const entry of changed)
        {
            await this.m_store.Save(entry);
        }

        return changed.length;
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
