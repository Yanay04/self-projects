import test from "node:test";
import assert from "node:assert/strict";

import { Budget } from "../src/budget.ts";
import {
    MakeExpense, MakeIncome, MakeReview
} from "./samples.ts";

test("Shares splits installments across years", () =>
{
    const record = MakeExpense({
        amount: 1000, installments: 3, date: "2030-11-05" });

    assert.deepEqual(Budget.Shares(record), [
        { month: "2030-11", amount: 334 },
        { month: "2030-12", amount: 333 },
        { month: "2031-01", amount: 333 }
    ]);
});

test("Shares skips deleted and review records", () =>
{
    assert.deepEqual(Budget.Shares(MakeExpense({ deleted: true })), []);
    assert.deepEqual(Budget.Shares(MakeReview("r", "sms", "hi")), []);
});

test("MonthSummary and Trend add income against expenses", () =>
{
    const records = [
        MakeExpense({ id: "a", amount: 500, category: "מזון" }),
        MakeExpense({ id: "b", amount: 900, date: "2030-03-12" }),
        MakeIncome(),
        MakeExpense({ id: "old", amount: 70, date: "2030-02-01" })
    ];
    const summary = Budget.MonthSummary(records, "2030-03");

    assert.equal(summary.income, 2000);
    assert.equal(summary.expense, 1400);
    assert.equal(summary.balance, 600);
    assert.deepEqual(summary.byCategory.map((c) => c.amount), [900, 500]);
    assert.equal(summary.items[0]!.entry.id, "b");
    assert.deepEqual(Budget.Trend(records, "2030-03", 2), [
        { month: "2030-02", income: 0, expense: 70 },
        { month: "2030-03", income: 2000, expense: 1400 }
    ]);
});

test("sums, installments and the trend follow the start day", () =>
{
    const records = [
        MakeExpense({ amount: 1000, date: "2030-03-10" }),
        MakeExpense({ amount: 200, date: "2030-04-09" }),
        MakeExpense({ amount: 30, date: "2030-04-10" }),
        MakeExpense({ amount: 900, date: "2030-03-09", installments: 3 })
    ];

    assert.equal(Budget.MonthSummary(records, "2030-03", 10).expense, 1500);
    assert.equal(Budget.MonthSummary(records, "2030-02", 10).expense, 300);
    assert.deepEqual(Budget.Trend(records, "2030-04", 2, 10)
        .map((point) => point.expense), [1500, 330]);
});
