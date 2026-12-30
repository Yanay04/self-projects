import test from "node:test";
import assert from "node:assert/strict";

import type { RecurringExpense } from "../include/types.ts";
import { Importer } from "../src/importer.ts";
import { Recurring } from "../src/recurring.ts";
import { MakeExpense, PayMail, SmsMail } from "./samples.ts";

function Monthly(overrides: Partial<RecurringExpense> = {}): RecurringExpense
{
    return { id: "r", merchant: "Demo club", amount: 1800, category: "פנאי",
        method: "credit", from: "2030-01-19", ...overrides };
}

function DatesOf(expense: RecurringExpense, today: string): string[]
{
    return Recurring.Due([], [expense], today).map((entry) => entry.date);
}

test("nothing is listed before the first charge", () =>
{
    assert.deepEqual(DatesOf(Monthly(), "2030-01-18"), []);
    assert.deepEqual(DatesOf(Monthly(), "2030-01-19"), ["2030-01-19"]);
});

test("every missed month is listed once", () =>
{
    const first = Recurring.Due([], [Monthly()], "2030-03-20");

    assert.deepEqual(first.map((entry) => entry.date),
        ["2030-01-19", "2030-02-19", "2030-03-19"]);
    assert.deepEqual(first[0], { id: "recurring-r-2030-01", type: "expense",
        merchant: "Demo club", amount: 1800, category: "פנאי",
        method: "credit", date: "2030-01-19", installments: 1, sources: [],
        deleted: false, edited: false, recurring: "r/2030-01" });
    assert.deepEqual(Recurring.Due(first, [Monthly()], "2030-03-20"), []);
});

test("a short month is charged on its last day", () =>
{
    assert.deepEqual(DatesOf(Monthly({ from: "2030-01-31" }), "2030-04-30"),
        ["2030-01-31", "2030-02-28", "2030-03-31", "2030-04-30"]);
});

test("the last day is included and ends the charges", () =>
{
    assert.deepEqual(DatesOf(Monthly({ until: "2030-02-19" }), "2031-01-01"),
        ["2030-01-19", "2030-02-19"]);
    assert.deepEqual(DatesOf(Monthly({ until: "2030-02-18" }), "2031-01-01"),
        ["2030-01-19"]);
});

test("an edited, moved or deleted month is not listed again", () =>
{
    const [entry] = Recurring.Due([], [Monthly()], "2030-01-19");

    assert.deepEqual(Recurring.Due([{ ...entry!, date: "2030-02-03",
        edited: true }], [Monthly()], "2030-01-30"), []);
    assert.deepEqual(Recurring.Due([{ ...entry!, deleted: true }],
        [Monthly({ amount: 9900 })], "2030-01-30"), []);
});

test("a card charge that came first becomes that month's charge", () =>
{
    const [charge] = Importer.ImportMails([],
        [SmsMail("s", undefined, "2030-03-19")], {});
    const monthly = Monthly({ from: "2030-03-20" });

    assert.deepEqual(Recurring.Due([charge!], [monthly], "2030-03-20"),
        [{ ...charge!, merchant: "Demo club", category: "פנאי",
            mailMerchant: "TEST BAKERY", recurring: "r/2030-03" }]);

    const edited = { ...charge!, edited: true };

    assert.deepEqual(Recurring.Due([edited], [monthly], "2030-03-20"),
        [{ ...edited, recurring: "r/2030-03" }]);
});

test("one charge is not taken by two monthly expenses", () =>
{
    const charge = MakeExpense({ id: "c", amount: 1800, method: "credit",
        date: "2030-01-19", sources: [{ kind: "sms", mailId: "1" }] });
    const due = Recurring.Due([charge],
        [Monthly(), Monthly({ id: "q" })], "2030-01-19");

    assert.deepEqual(due.map((entry) => entry.id),
        ["c", "recurring-q-2030-01"]);
});

test("a charge that is not by card is never matched with mail", () =>
{
    const charge = MakeExpense({ id: "c", amount: 1800, method: "credit",
        date: "2030-01-19", sources: [{ kind: "sms", mailId: "1" }] });

    for (const method of ["bit", "transfer"] as const)
    {
        assert.deepEqual(Recurring.Due([charge], [Monthly({ method })],
            "2030-01-19").map((entry) => entry.id), ["recurring-r-2030-01"]);
    }
});

test("both mails of the charge join the listed month", () =>
{
    const [entry] = Recurring.Due([], [Monthly({ from: "2030-03-19" })],
        "2030-03-19");
    const joined = Importer.ImportMails([entry!],
        [PayMail("p"), SmsMail("s")], {});

    assert.equal(joined.length, 1);
    assert.equal(joined[0]?.merchant, "Demo club");
    assert.deepEqual(joined[0]?.sources.map(({ mailId }) => mailId),
        ["p", "s"]);
});

test("mail does not join a month that the user deleted", () =>
{
    const [entry] = Recurring.Due([], [Monthly({ from: "2030-03-19" })],
        "2030-03-19");

    assert.equal(Importer.ImportMails([{ ...entry!, deleted: true }],
        [PayMail("p")], {})[0]?.id, "mail-p");
});

test("the next charge is after today and within the period", () =>
{
    assert.equal(Recurring.Next(Monthly(), "2029-11-02"), "2030-01-19");
    assert.equal(Recurring.Next(Monthly(), "2030-01-18"), "2030-01-19");
    assert.equal(Recurring.Next(Monthly(), "2030-01-19"), "2030-02-19");
    assert.equal(Recurring.Next(Monthly({ from: "2030-01-31" }),
        "2030-02-01"), "2030-02-28");
    assert.equal(Recurring.Next(Monthly({ until: "2030-02-18" }),
        "2030-01-19"), null);
});

test("an unread card message that came first becomes that month's charge", () =>
{
    const review = { id: "v", type: "review" as const, amount: 1800,
        text: "made up", merchant: "", category: "אחר", date: "2030-01-18",
        sources: [{ kind: "sms" as const, mailId: "1" }],
        deleted: false, edited: false };
    const due = Recurring.Due([review], [Monthly()], "2030-01-19");

    assert.equal(due.length, 1);
    assert.equal(due[0]?.type, "expense");
    assert.equal(due[0]?.id, "v");
    assert.equal(due[0]?.date, "2030-01-18");
    assert.equal(due[0]?.recurring, "r/2030-01");
    assert.deepEqual(due[0]?.sources, review.sources);
    assert.equal(Object.hasOwn(due[0]!, "text"), false);

    // Its mail is already in another expense, so it is not a new charge.
    const joined = MakeExpense({ id: "j", amount: 1800, method: "credit",
        date: "2030-01-10", sources: review.sources });

    assert.equal(Recurring.Due([review, joined], [Monthly()],
        "2030-01-19")[0]?.id, "recurring-r-2030-01");
});

test("the closest charge is the month's charge", () =>
{
    const charge = (id: string, date: string) => MakeExpense({ id, date,
        amount: 1800, method: "credit",
        sources: [{ kind: "sms", mailId: id }] });

    assert.deepEqual(Recurring.Due(
        [charge("a", "2030-01-18"), charge("b", "2030-01-19")],
        [Monthly()], "2030-01-19").map((entry) => entry.id), ["b"]);
});
