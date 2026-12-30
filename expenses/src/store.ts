// Keeps the user's private collection in memory. Each entry is one document;
// "memory", "settings" and "recurring" are more documents beside them.

import type { IStore } from "../include/i_store.ts";
import type { Collection, PlatformError } from "../include/platform.ts";
import type {
    CategoryMemory, Entry, RecurringExpense, Settings
} from "../include/types.ts";

const MEMORY_ID = "memory";
const SETTINGS_ID = "settings";
const RECURRING_ID = "recurring";

export class Store implements IStore
{
    private m_collection: Collection | null = null;
    private m_isReady = false;
    private m_entries: Entry[] = [];
    private m_memory: CategoryMemory = {};
    private m_settings: Settings = {};
    private m_recurring: RecurringExpense[] = [];
    private readonly m_listeners: (() => void)[] = [];

    get isReady(): boolean
    {
        return this.m_isReady;
    }

    get entries(): Entry[]
    {
        return this.m_entries;
    }

    get memory(): CategoryMemory
    {
        return this.m_memory;
    }

    get settings(): Settings
    {
        return this.m_settings;
    }

    get recurring(): RecurringExpense[]
    {
        return this.m_recurring;
    }

    // onError runs when the data can no longer be followed.
    Connect(collection: Collection,
        onError: (error: PlatformError) => void): void
    {
        this.m_collection = collection;
        collection.onSnapshot((snapshot) =>
        {
            const documents = new Map(
                snapshot.docs.map((entry) => [entry.id, entry.data()]));
            const memory = documents.get(MEMORY_ID) as
                { map?: CategoryMemory } | undefined;
            const recurring = documents.get(RECURRING_ID) as
                { list?: RecurringExpense[] } | undefined;

            this.m_memory = memory?.map ?? {};
            this.m_settings = (documents.get(SETTINGS_ID) ?? {}) as Settings;
            this.m_recurring = recurring?.list ?? [];
            documents.delete(MEMORY_ID);
            documents.delete(RECURRING_ID);
            documents.delete(SETTINGS_ID);
            this.m_entries = [...documents.values()] as Entry[];

            // A cached view may be partial, so it does not count as ready.
            this.m_isReady ||= !snapshot.metadata.fromCache;
            this.m_listeners.forEach((listener) => listener());
        }, (error) =>
        {
            this.m_isReady = false;
            onError(error);
        });
    }

    Subscribe(listener: () => void): void
    {
        this.m_listeners.push(listener);
    }

    async Save(entry: Entry): Promise<void>
    {
        await this.Write(entry.id, entry);
    }

    async Remove(entry: Entry): Promise<void>
    {
        const isGenerated = 0 < entry.sources.length ||
            undefined !== entry.recurring;

        await this.Write(entry.id, isGenerated
            ? { ...entry, deleted: true } : null);
    }

    async SaveRecurring(expenses: RecurringExpense[]): Promise<void>
    {
        await this.Write(RECURRING_ID, { list: expenses });
    }

    async SaveSettings(settings: Settings): Promise<void>
    {
        await this.Write(SETTINGS_ID, settings);
    }

    async Remember(merchantKey: string, category: string): Promise<void>
    {
        this.m_memory = { ...this.m_memory, [merchantKey]: category };
        await this.Write(MEMORY_ID, { map: this.m_memory });
    }

    private async Write(id: string, data: object | null): Promise<void>
    {
        if (null === this.m_collection)
        {
            throw new Error("the store is not connected");
        }

        const target = this.m_collection.doc(id);

        await (null === data ? target.delete() : target.set(data));
    }
}
