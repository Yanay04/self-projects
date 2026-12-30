import type { DateText, Entry, RecurringExpense } from "./types.ts";

// Turns the user's monthly expenses into ordinary entries when they are due.
export interface IRecurring
{
    // Returns only the entries that are new or changed: one for every month
    // from the first charge up to today that has none yet. A card charge that
    // already came from mail is marked as that month's charge instead.
    Due(entries: Entry[], expenses: RecurringExpense[],
        today: DateText): Entry[];

    // The first charge after that day; null when there are no more.
    Next(expense: RecurringExpense, today: DateText): DateText | null;
}
