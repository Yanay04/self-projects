import type { DateText, Mail } from "./types.ts";

export interface IMailSource
{
    // Mails the user's shortcuts sent since that date, oldest first, without
    // the known ones. Rejects with the connector's error.
    Load(knownIds: ReadonlySet<string>, since: DateText): Promise<Mail[]>;
}
