import test from "node:test";
import assert from "node:assert/strict";

import type { Expense } from "../include/types.ts";
import { Classifier } from "../src/classifier.ts";
import { MakeExpense, MakeIncome, MakeReview } from "./samples.ts";

const CATEGORIES = ["מזון", "מסעדות", "בריאות", "אחר"];

function Charge(merchant: string, overrides: Partial<Expense> = {}): Expense
{
    return MakeExpense({ merchant, method: "credit",
        sources: [{ kind: "applepay", mailId: "1" }], ...overrides });
}

function CategoryOf(merchant: string, rulesText: string): string
{
    const { rules } = Classifier.ParseRules(rulesText, CATEGORIES);

    return Classifier.Classify([Charge(merchant)], {}, rules)[0]?.category ??
        "אחר";
}

test("rules are read one per line, with several words", () =>
{
    assert.deepEqual(Classifier.ParseRules(
        " Bar , cafe = מסעדות \n\nסופר=מזון\n", CATEGORIES), {
        rules: [{ word: "Bar", category: "מסעדות" },
            { word: "cafe", category: "מסעדות" },
            { word: "סופר", category: "מזון" }],
        badLine: null });
    assert.deepEqual(Classifier.ParseRules("", CATEGORIES),
        { rules: [], badLine: null });
});

test("a line that is not a rule is reported", () =>
{
    for (const line of ["bar", "bar = טיסות", "= מזון", "bar =", "-- = מזון"])
    {
        assert.equal(Classifier.ParseRules(`a = מזון\n${line}`,
            CATEGORIES).badLine, line);
    }
});

test("rules survive being shown and read again", () =>
{
    const { rules } =
        Classifier.ParseRules("a, b = מזון\nc=d = מסעדות", CATEGORIES);

    assert.deepEqual(Classifier.ParseRules(Classifier.FormatRules(rules),
        CATEGORIES).rules, rules);
});

test("a word matches whole words only, in any case", () =>
{
    assert.equal(CategoryOf("Test Bar", "bar = מסעדות"), "מסעדות");
    assert.equal(CategoryOf("BAR-22", "bar = מסעדות"), "מסעדות");
    assert.equal(CategoryOf("Barber", "bar = מסעדות"), "אחר");
    assert.equal(CategoryOf("קפה הדגמה", "קפה = מסעדות"), "מסעדות");
    assert.equal(CategoryOf("Demo (x) shop", "(x) shop = מזון"), "מזון");
});

test("the longest word wins, then the first rule", () =>
{
    assert.equal(CategoryOf("סופר-פארם",
        "סופר = מזון\nסופר פארם = בריאות"), "בריאות");
    assert.equal(CategoryOf("one two", "one = מזון\ntwo = מסעדות"), "מזון");
});

test("what the user chose for a merchant comes before the rules", () =>
{
    const rules = [{ word: "bar", category: "מסעדות" }];

    assert.equal(Classifier.Classify([Charge("Bar")],
        { bar: "מזון" }, rules)[0]?.category, "מזון");
    assert.deepEqual(Classifier.Classify([Charge("Bar")],
        { bar: "אחר" }, rules), []);
});

test("only untouched charges in the default category change", () =>
{
    const rules = [{ word: "bar", category: "מסעדות" }];

    assert.deepEqual(Classifier.Classify([
        Charge("bar", { edited: true }),
        Charge("bar", { deleted: true }),
        Charge("bar", { category: "מזון" }),
        Charge("bar", { sources: [] }),
        MakeIncome({ merchant: "bar" }),
        MakeReview("r", "sms", "bar")
    ], {}, rules), []);
});

test("a renamed entry is remembered by its name in the mail", () =>
{
    assert.equal(Classifier.MemoryKey(
        Charge("Haircut", { mailMerchant: " Demo  Salon" })), "demo salon");
    assert.equal(Classifier.MemoryKey(Charge("Haircut")), "haircut");
});
