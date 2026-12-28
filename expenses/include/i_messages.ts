import type { Agorot, DateText, Expense, Mail, Review } from "./types.ts";

export interface Purchase
{
    amount: Agorot;
    merchant: string;
    date: DateText;
}

export interface Guess
{
    amount: Agorot | null;
    date: DateText;
}

// Turns message text into entries. The exact formats are in docs/api.md.
export interface IMessages
{
    // Null when the text is not an approved purchase in the known format.
    ParseIsracardSms(body: string, mailDate: DateText): Purchase | null;

    ParseApplePay(body: string, mailDate: DateText): Purchase | null;

    // For unknown companies. Prefers no amount over a doubtful one.
    GuessDetails(body: string, mailDate: DateText): Guess;

    // Null when the subject is not ours; a review when the body is unclear.
    ParseMail(mail: Mail): Expense | Review | null;
}
