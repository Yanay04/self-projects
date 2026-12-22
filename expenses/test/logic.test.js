"use strict";

// Contract tests for src/logic.js (see API.md). All data is made up.

const test = require("node:test");
const assert = require("node:assert/strict");

const Logic = require("../src/logic.js");

const SMS = "שלום,\nבכרטיסך המסתיים ב- 0000, אושרה עסקה ב-19/03 בסך " +
    "18.00 ש\"ח בTEST BAKERY.\nלמידע נוסף באפליקציה.\n";

function SmsMail(id, body = SMS, date = "2030-03-19")
{
    return { id, subject: "[EXP] sms", body, date };
}

function PayMail(id, amount = "₪18.00", date = "2030-03-19")
{
    const body = `merchant: Test Bakery Ltd\namount: ${amount}`;

    return { id, subject: "[EXP] applepay", body, date };
}

function Expense(overrides = {})
{
    return {
        id: "e1", type: "expense", amount: 1000, date: "2030-03-10",
        merchant: "Shop", category: "אחר", method: "cash", installments: 1,
        sources: [], deleted: false, edited: false, ...overrides
    };
}

test("ParseAmount accepts shekel formats", () =>
{
    assert.equal(Logic.ParseAmount("18"), 1800);
    assert.equal(Logic.ParseAmount("18.5"), 1850);
    assert.equal(Logic.ParseAmount("1,234.50 ₪"), 123450);
    assert.equal(Logic.ParseAmount("\u200f₪\u00a018.00"), 1800);
    assert.equal(Logic.ParseAmount("0.29 ש\"ח"), 29);
});

test("ParseAmount rejects invalid amounts", () =>
{
    for (const text of ["", "0", "-5", "1.234", "$18.00", "abc", "1,2,3"])
    {
        assert.equal(Logic.ParseAmount(text), null, text);
    }
});

test("ParseIsracardSms reads the made-up sample", () =>
{
    assert.deepEqual(Logic.ParseIsracardSms(SMS, "2030-03-19"),
        { amount: 1800, merchant: "TEST BAKERY", date: "2030-03-19" });
});

test("ParseIsracardSms handles one line and dots in the name", () =>
{
    const body = "אושרה עסקה ב-1/3 בסך 2,000.10 ש\"ח בA.B. STORE. למידע";
    const parsed = Logic.ParseIsracardSms(body, "2030-03-01");

    assert.equal(parsed.merchant, "A.B. STORE");
    assert.equal(parsed.amount, 200010);
});

test("ParseIsracardSms picks the previous year in January", () =>
{
    const body = SMS.replace("19/03", "31/12");

    assert.equal(Logic.ParseIsracardSms(body, "2031-01-01").date,
        "2030-12-31");
});

test("ParseIsracardSms rejects other text and impossible dates", () =>
{
    assert.equal(Logic.ParseIsracardSms("hello", "2030-03-19"), null);
    assert.equal(Logic.ParseIsracardSms(SMS.replace("19/03", "31/02"),
        "2030-03-19"), null);
});

test("ParseApplePay reads labelled lines", () =>
{
    assert.deepEqual(Logic.ParseApplePay(PayMail("p").body, "2030-03-19"),
        { amount: 1800, merchant: "Test Bakery Ltd", date: "2030-03-19" });
    assert.equal(Logic.ParseApplePay("amount: 5", "2030-03-19"), null);
});

test("ParseMail ignores other subjects and keeps unparsed text", () =>
{
    assert.equal(Logic.ParseMail({
        id: "x", subject: "hi", body: SMS, date: "2030-03-19" }), null);

    const review = Logic.ParseMail(SmsMail("x", "עסקה בדולר"));

    assert.equal(review.type, "review");
    assert.equal(review.text, "עסקה בדולר");
});

test("ImportMails joins the two reports of one purchase", () =>
{
    const out = Logic.ImportMails([], [PayMail("p"), SmsMail("s")], {});

    assert.equal(out.length, 1);
    assert.equal(out[0].sources.length, 2);
});

test("ImportMails keeps two equal purchases apart", () =>
{
    const mails = [PayMail("p1"), PayMail("p2"), SmsMail("s1"),
        SmsMail("s2")];

    assert.equal(Logic.ImportMails([], mails, {}).length, 2);
});

test("ImportMails is idempotent and never revives deleted", () =>
{
    const [record] = Logic.ImportMails([], [PayMail("p")], {});
    const deleted = { ...record, deleted: true };

    assert.deepEqual(Logic.ImportMails([deleted], [PayMail("p")], {}), []);

    const [joined] = Logic.ImportMails([deleted], [SmsMail("s")], {});

    assert.equal(joined.id, record.id);
    assert.equal(joined.deleted, true);
    assert.equal(record.sources.length, 1);
});

test("ImportMails does not join dates two days apart", () =>
{
    const mails = [PayMail("p", "18", "2030-03-21"), SmsMail("s")];

    assert.equal(Logic.ImportMails([], mails, {}).length, 2);
});

test("ImportMails uses the category memory", () =>
{
    const [record] = Logic.ImportMails([], [PayMail("p")],
        { "test bakery ltd": "מזון" });

    assert.equal(record.category, "מזון");
});

test("Shares splits installments across years", () =>
{
    const record = Expense({
        amount: 1000, installments: 3, date: "2030-11-05" });

    assert.deepEqual(Logic.Shares(record), [
        { month: "2030-11", amount: 334 },
        { month: "2030-12", amount: 333 },
        { month: "2031-01", amount: 333 }
    ]);
});

test("Shares skips deleted and review records", () =>
{
    assert.deepEqual(Logic.Shares(Expense({ deleted: true })), []);
    assert.deepEqual(Logic.Shares(Expense({ type: "review" })), []);
});

test("MonthSummary and Trend add income against expenses", () =>
{
    const records = [
        Expense({ id: "a", amount: 500, category: "מזון" }),
        Expense({ id: "b", amount: 900, date: "2030-03-12" }),
        Expense({ id: "i", type: "income", amount: 2000, category: "ביט" }),
        Expense({ id: "old", amount: 70, date: "2030-02-01" })
    ];
    const summary = Logic.MonthSummary(records, "2030-03");

    assert.equal(summary.income, 2000);
    assert.equal(summary.expense, 1400);
    assert.equal(summary.balance, 600);
    assert.deepEqual(summary.byCategory.map((c) => c.amount), [900, 500]);
    assert.equal(summary.items[0].record.id, "b");
    assert.deepEqual(Logic.Trend(records, "2030-03", 2), [
        { month: "2030-02", income: 0, expense: 70 },
        { month: "2030-03", income: 2000, expense: 1400 }
    ]);
});

test("a forwarded mail is not imported", () =>
{
    const mail = { ...SmsMail("f"), subject: "Fwd: [EXP] sms" };

    assert.equal(Logic.ParseMail(mail), null);
});

test("the word for info inside a name does not cut it", () =>
{
    const body = "אושרה עסקה ב-18/03 בסך 5 ש\"ח במרכז למידע. למידע";

    assert.equal(Logic.ParseIsracardSms(body, "2030-03-18").merchant,
        "מרכז למידע");
});

test("a live record takes the second report before a deleted one", () =>
{
    const [live] = Logic.ImportMails([], [PayMail("p")], {});
    const gone = { ...live, id: "gone", deleted: true,
        sources: [{ kind: "applepay", mailId: "g" }] };
    const [joined] = Logic.ImportMails([gone, live], [SmsMail("s")], {});

    assert.equal(joined.id, live.id);
});
