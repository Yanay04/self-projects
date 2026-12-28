// The data every module shares. No behavior.

// A positive integer number of agorot.
export type Agorot = number;

// YYYY-MM-DD.
export type DateText = string;

// YYYY-MM.
export type MonthText = string;

export type MailKind = "sms" | "applepay";
export type Method = "credit" | "cash" | "bit";

export interface Mail
{
    id: string;
    subject: string;
    body: string;
    // The device's local date of the mail.
    date: DateText;
}

export interface Source
{
    kind: MailKind;
    mailId: string;
}

interface EntryBase
{
    id: string;
    date: DateText;
    // Free text; a description when entered by hand.
    merchant: string;
    category: string;
    // The mails this entry came from. Empty when entered by hand.
    sources: Source[];
    // Entries from mail are marked, not erased, so they are not re-imported.
    deleted: boolean;
    // True once the user changed it.
    edited: boolean;
}

export interface Expense extends EntryBase
{
    type: "expense";
    amount: Agorot;
    method: Method;
    // At least 1.
    installments: number;
}

export interface Income extends EntryBase
{
    type: "income";
    amount: Agorot;
}

// A mail that could not be read in full and waits for the user.
export interface Review extends EntryBase
{
    type: "review";
    amount?: Agorot;
    text: string;
}

export type Entry = Expense | Income | Review;
export type MoneyType = "expense" | "income";

// Category by merchant key.
export type CategoryMemory = Readonly<Record<string, string>>;

export interface Settings
{
    // The day a budget month starts on, 1 to 28. Default: 1.
    startDay?: number;
    expense?: string[];
    income?: string[];
}
