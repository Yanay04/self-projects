// Creates the entries of monthly expenses. Nothing is created ahead of time,
// so a change to a monthly expense never touches the months behind it.

import type { IRecurring } from "../include/i_recurring.ts";
import type {
    DateText, Entry, Expense, MonthText, RecurringExpense, Review
} from "../include/types.ts";
import { Dates } from "./dates.ts";

const MAX_DAYS_FROM_MAIL = 1;

// The day of the first charge, or the last day of a shorter month.
function DateIn(month: MonthText, expense: RecurringExpense): DateText
{
    const wanted = `${month}-${expense.from.slice(8)}`;
    const last = Dates.PeriodRange(month).to;

    return wanted > last ? last : wanted;
}

function DueDates(expense: RecurringExpense, today: DateText): DateText[]
{
    const end = undefined !== expense.until && today > expense.until
        ? expense.until : today;
    const dates: DateText[] = [];
    let month = expense.from.slice(0, 7);

    while (end >= DateIn(month, expense))
    {
        dates.push(DateIn(month, expense));
        month = Dates.AddMonths(month, 1);
    }

    return dates;
}

// Names one month of one expense, also after the entry's date was edited.
function KeyOf(expense: RecurringExpense, date: DateText): string
{
    return `${expense.id}/${date.slice(0, 7)}`;
}

// A review whose mail another entry holds is a leftover of a stopped import.
function IsLeftover(entries: Entry[], entry: Entry): boolean
{
    const mailId = entry.sources[0]?.mailId;

    return "review" === entry.type && entries.some((other) =>
        entry.id !== other.id &&
        other.sources.some((source) => mailId === source.mailId));
}

// The closest card charge from mail that belongs to no month yet.
function FindCharge(entries: Entry[], expense: RecurringExpense,
    date: DateText): Expense | Review | undefined
{
    const distance = (entry: Entry): number =>
        Math.abs(Dates.DaysBetween(entry.date, date));

    return "credit" !== expense.method ? undefined : entries
        .filter((entry) => "income" !== entry.type)
        .filter((entry) => ("review" === entry.type ||
            "credit" === entry.method) && !entry.deleted &&
            undefined === entry.recurring && 0 < entry.sources.length &&
            expense.amount === entry.amount &&
            MAX_DAYS_FROM_MAIL >= distance(entry) &&
            !IsLeftover(entries, entry))
        .sort((a, b) => distance(a) - distance(b))[0];
}

function MakeEntry(expense: RecurringExpense, date: DateText): Expense
{
    const { id, merchant, amount, category, method } = expense;

    return { id: `recurring-${id}-${date.slice(0, 7)}`, type: "expense",
        merchant, amount, category, method, date, installments: 1,
        sources: [], deleted: false, edited: false,
        recurring: KeyOf(expense, date) };
}

function MarkCharge(charge: Expense | Review, expense: RecurringExpense,
    date: DateText): Expense
{
    const { merchant, category } = expense;
    const recurring = KeyOf(expense, date);
    let marked: Expense;

    if ("review" === charge.type)
    {
        marked = { ...MakeEntry(expense, date), id: charge.id,
            date: charge.date, sources: charge.sources };
    }
    else if (charge.edited)
    {
        marked = { ...charge, recurring };
    }
    else
    {
        marked = { ...charge, recurring, merchant, category,
            mailMerchant: charge.mailMerchant ?? charge.merchant };
    }

    return marked;
}

function Due(entries: Entry[], expenses: RecurringExpense[],
    today: DateText): Entry[]
{
    const done = new Set(entries.map((entry) => entry.recurring));
    const changed: Entry[] = [];

    for (const expense of expenses)
    {
        for (const date of DueDates(expense, today)
            .filter((due) => !done.has(KeyOf(expense, due))))
        {
            const taken = new Set(changed.map((entry) => entry.id));
            const charge = FindCharge(
                entries.filter((entry) => !taken.has(entry.id)),
                expense, date);

            changed.push(undefined === charge
                ? MakeEntry(expense, date)
                : MarkCharge(charge, expense, date));
        }
    }

    return changed;
}

function Next(expense: RecurringExpense, today: DateText): DateText | null
{
    const month = today.slice(0, 7);
    const next = [expense.from, DateIn(month, expense),
        DateIn(Dates.AddMonths(month, 1), expense)]
        .filter((date) => date > today && date >= expense.from).sort()[0]!;

    return undefined !== expense.until && next > expense.until ? null : next;
}

export const Recurring: IRecurring = { Due, Next };
