// Sums the entries of a budget month.

import type {
    IBudget, Share, Summary, SummaryItem, TrendPoint
} from "../include/i_budget.ts";
import type { Entry, MonthText } from "../include/types.ts";
import { Dates } from "./dates.ts";

function Shares(entry: Entry, startDay = 1): Share[]
{
    let shares: Share[] = [];

    if (!entry.deleted && "review" !== entry.type)
    {
        const parts = "expense" === entry.type
            ? Math.max(1, entry.installments ?? 1) : 1;
        const each = Math.floor(entry.amount / parts);
        const first = entry.amount - each * (parts - 1);
        const start = Dates.PeriodOf(entry.date, startDay);

        shares = Array.from({ length: parts }, (_, i) => ({
            month: Dates.AddMonths(start, i),
            amount: 0 === i ? first : each
        }));
    }

    return shares;
}

function ItemsOf(entry: Entry, month: MonthText,
    startDay: number): SummaryItem[]
{
    const shares = Shares(entry, startDay);
    const index = shares.findIndex((share) => month === share.month);

    return "review" === entry.type || -1 === index ? [] : [{
        entry, amount: shares[index]!.amount,
        part: index + 1, parts: shares.length
    }];
}

function MonthSummary(entries: Entry[], month: MonthText,
    startDay = 1): Summary
{
    const items = entries.flatMap(
        (entry) => ItemsOf(entry, month, startDay));
    const categories = new Map<string, number>();
    let income = 0;
    let expense = 0;

    for (const { entry, amount } of items)
    {
        if ("income" === entry.type)
        {
            income += amount;
        }
        else
        {
            expense += amount;
            categories.set(entry.category,
                (categories.get(entry.category) ?? 0) + amount);
        }
    }

    items.sort((a, b) => b.entry.date.localeCompare(a.entry.date));

    const byCategory = [...categories]
        .map(([category, amount]) => ({ category, amount }))
        .sort((a, b) => b.amount - a.amount);

    return { income, expense, balance: income - expense, byCategory, items };
}

function Trend(entries: Entry[], month: MonthText, count: number,
    startDay = 1): TrendPoint[]
{
    return Array.from({ length: count }, (_, i) =>
    {
        const current = Dates.AddMonths(month, i - count + 1);
        const { income, expense } = MonthSummary(entries, current, startDay);

        return { month: current, income, expense };
    });
}

export const Budget: IBudget = { Shares, MonthSummary, Trend };
