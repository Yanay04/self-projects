import type { CategoryMemory, Entry, Mail } from "./types.ts";

// Adds mails to the existing entries without listing a purchase twice.
export interface IImporter
{
    // Returns only the entries that are new or changed. The SMS and the
    // Apple Pay report of one purchase become one entry.
    ImportMails(entries: Entry[], mails: Mail[],
        memory: CategoryMemory): Entry[];

    // The key a merchant's category is remembered under.
    MerchantKey(merchant: string): string;

    // Whether another expense has the same amount within a day.
    HasTwin(entries: Entry[], entry: Entry): boolean;
}
