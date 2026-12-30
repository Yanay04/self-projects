import type { DateText, Mail } from "./types.ts";

export interface IMailSource
{
    // Mails the user's shortcuts sent since that date, oldest first, without
    // the known ones. Rejects with the connector's error, or with a
    // retryable "timeout" when it does not answer.
    Load(knownIds: ReadonlySet<string>, since: DateText): Promise<Mail[]>;
}
