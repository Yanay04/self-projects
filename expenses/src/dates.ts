// Calendar arithmetic on date strings, in UTC so no time zone can shift it.

import type { IDates, Period } from "../include/i_dates.ts";
import type { DateText, MonthText } from "../include/types.ts";

const MS_PER_DAY = 24 * 60 * 60 * 1000;

function Pad(value: number): string
{
    return String(value).padStart(2, "0");
}

function ToText(utc: number): DateText
{
    return new Date(utc).toISOString().slice(0, 10);
}

function ToUtc(date: DateText): number
{
    const [year = NaN, month = NaN, day = NaN] = date.split("-").map(Number);

    return Date.UTC(year, month - 1, day);
}

function Local(timestamp: string | number): DateText
{
    const date = new Date(timestamp);

    return `${date.getFullYear()}-${Pad(date.getMonth() + 1)}-` +
        Pad(date.getDate());
}

function DaysBetween(from: DateText, to: DateText): number
{
    return (ToUtc(to) - ToUtc(from)) / MS_PER_DAY;
}

function IsReal(date: DateText): boolean
{
    // An impossible day, such as 31/02, moves to another date.
    return date === ToText(ToUtc(date));
}

function AddMonths(month: MonthText, count: number): MonthText
{
    const [year = NaN, number = NaN] = month.split("-").map(Number);

    return ToText(Date.UTC(year, number - 1 + count, 1)).slice(0, 7);
}

function PeriodOf(date: DateText, startDay = 1): MonthText
{
    const month = date.slice(0, 7);

    return startDay > Number(date.slice(8)) ? AddMonths(month, -1) : month;
}

function PeriodRange(month: MonthText, startDay = 1): Period
{
    const day = Pad(startDay);
    const next = ToUtc(`${AddMonths(month, 1)}-${day}`);

    return { from: `${month}-${day}`, to: ToText(next - MS_PER_DAY) };
}

export const Dates: IDates = {
    Local, DaysBetween, IsReal, AddMonths, PeriodOf, PeriodRange
};
