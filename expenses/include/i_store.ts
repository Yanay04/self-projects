import type { CategoryMemory, Entry, Settings } from "./types.ts";

// The user's saved data. Writes reject when they fail, and the listeners run
// after every change, including changes from another device.
export interface IStore
{
    // False until the server has answered. Nothing may be edited before that.
    readonly isReady: boolean;
    readonly entries: Entry[];
    readonly memory: CategoryMemory;
    readonly settings: Settings;

    Subscribe(listener: () => void): void;
    Save(entry: Entry): Promise<void>;

    // Marks an entry that came from mail; erases one entered by hand.
    Remove(entry: Entry): Promise<void>;

    SaveSettings(settings: Settings): Promise<void>;
    Remember(merchantKey: string, category: string): Promise<void>;
}
