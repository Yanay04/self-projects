import type { Agorot, Entry, Expense, Income, MonthText } from "./types.ts";

export interface Share
{
    month: MonthText;
    amount: Agorot;
}

export interface SummaryItem
{
    entry: Expense | Income;
    amount: Agorot;
    // Which installment this is, from 1, out of `parts`.
    part: number;
    parts: number;
}

export interface CategoryTotal
{
    category: string;
    amount: Agorot;
}

export interface Summary
{
    income: Agorot;
    expense: Agorot;
    // Income minus expense; may be negative.
    balance: number;
    // Expenses only, largest first.
    byCategory: CategoryTotal[];
    // Newest first.
    items: SummaryItem[];
}

export interface TrendPoint
{
    month: MonthText;
    income: Agorot;
    expense: Agorot;
}

// Totals per budget month. Deleted entries and reviews never count.
export interface IBudget
{
    // Splits installments over consecutive months; the first takes the rest.
    Shares(entry: Entry, startDay?: number): Share[];

    MonthSummary(entries: Entry[], month: MonthText,
        startDay?: number): Summary;

    // `count` months ending at `month`, oldest first.
    Trend(entries: Entry[], month: MonthText, count: number,
        startDay?: number): TrendPoint[];
}
