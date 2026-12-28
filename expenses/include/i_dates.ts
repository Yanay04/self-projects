import type { DateText, MonthText } from "./types.ts";

export interface Period
{
    // Both included.
    from: DateText;
    to: DateText;
}

// Calendar arithmetic. Budget months start on startDay (1 to 28, default 1)
// and are named by the calendar month they start in.
export interface IDates
{
    // The device's local date of a timestamp.
    Local(timestamp: string | number): DateText;

    // Positive when `to` is later.
    DaysBetween(from: DateText, to: DateText): number;

    IsReal(date: DateText): boolean;
    AddMonths(month: MonthText, count: number): MonthText;
    PeriodOf(date: DateText, startDay?: number): MonthText;
    PeriodRange(month: MonthText, startDay?: number): Period;
}
