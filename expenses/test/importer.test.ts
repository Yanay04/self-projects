import test from "node:test";
import assert from "node:assert/strict";

import type { Entry } from "../include/types.ts";
import { Budget } from "../src/budget.ts";
import { Importer } from "../src/importer.ts";
import {
    MakeReview, NO_COLON, OTHER_SMS, PayMail, SMS, SmsMail
} from "./samples.ts";

test("ImportMails joins the two reports of one purchase", () =>
{
    const out = Importer.ImportMails([], [PayMail("p"), SmsMail("s")], {});

    assert.equal(out.length, 1);
    assert.equal(out[0]!.sources.length, 2);
});

test("ImportMails keeps two equal purchases apart", () =>
{
    const mails = [PayMail("p1"), PayMail("p2"), SmsMail("s1"),
        SmsMail("s2")];

    assert.equal(Importer.ImportMails([], mails, {}).length, 2);
});

test("ImportMails is idempotent and never revives deleted", () =>
{
    const [record] =
        Importer.ImportMails([], [PayMail("p")], {}) as [Entry];
    const deleted = { ...record, deleted: true };

    assert.deepEqual(Importer.ImportMails([deleted], [PayMail("p")], {}), []);

    const [joined] =
        Importer.ImportMails([deleted], [SmsMail("s")], {}) as [Entry];

    assert.equal(joined.id, record.id);
    assert.equal(joined.deleted, true);
    assert.equal(record.sources.length, 1);
});

test("ImportMails does not join dates two days apart", () =>
{
    const mails = [PayMail("p", "18", "2030-03-21"), SmsMail("s")];

    assert.equal(Importer.ImportMails([], mails, {}).length, 2);
});

test("ImportMails uses the category memory", () =>
{
    const [record] = Importer.ImportMails([], [PayMail("p")],
        { "test bakery ltd": "מזון" }) as [Entry];

    assert.equal(record.category, "מזון");
});

test("a live record takes the second report before a deleted one", () =>
{
    const [live] =
        Importer.ImportMails([], [PayMail("p")], {}) as [Entry];
    const gone = { ...live, id: "gone", deleted: true,
        sources: [{ kind: "applepay" as const, mailId: "g" }] };
    const [joined] =
        Importer.ImportMails([gone, live], [SmsMail("s")], {}) as [Entry];

    assert.equal(joined.id, live.id);
});

test("an unknown message and Apple Pay become one expense", () =>
{
    const pay = PayMail("p", "42.50");
    const sms = SmsMail("s", OTHER_SMS);

    for (const mails of [[pay, sms], [sms, pay]])
    {
        const out = Importer.ImportMails([], mails, {});

        assert.equal(out.length, 1);
        assert.equal(out[0]!.type, "expense");
        assert.equal(out[0]!.merchant, "Test Bakery Ltd");
        assert.equal(out[0]!.date, "2030-03-18");
        assert.equal(out[0]!.sources.length, 2);
        assert.equal("text" in out[0]!, false);
    }
});

test("a deleted review does not swallow a payment", () =>
{
    const [review] =
        Importer.ImportMails([], [SmsMail("s", OTHER_SMS)], {}) as [Entry];
    const [out] = Importer.ImportMails([{ ...review, deleted: true }],
        [PayMail("p", "42.50")], {}) as [Entry];

    assert.equal(out.id, "mail-p");
    assert.equal(out.deleted, false);
});

test("a refund stays visible beside the purchase", () =>
{
    const refund = SmsMail("r", "זיכוי על סך ₪42.50");

    for (const mails of [[PayMail("p", "42.50"), refund],
        [refund, PayMail("p", "42.50")]])
    {
        const out = Importer.ImportMails([], mails, {});

        assert.deepEqual(out.map((record) => record.type).sort(),
            ["expense", "review"]);
    }
});

test("a stored review that can now be read becomes an expense", () =>
{
    const review = MakeReview("a", "applepay", NO_COLON);
    const [out, ...rest] =
        Importer.ImportMails([review], [], {}) as [Entry, ...Entry[]];

    assert.equal(rest.length, 0);
    assert.equal(out.id, review.id);
    assert.equal(out.type, "expense");
    assert.equal(out.merchant, "Demo 7 Shop");
    assert.equal(Budget.MonthSummary([out], "2030-03").expense, 6420);
    assert.deepEqual(Importer.ImportMails([out], [], {}), []);
});

test("a reread review joins a purchase that is already listed", () =>
{
    const review = MakeReview("a", "applepay", NO_COLON);
    const [listed] = Importer.ImportMails([], [SmsMail("s",
        SMS.replace("18.00", "64.20"))], {}) as [Entry];
    const out = Importer.ImportMails([listed, review], [], {});
    const records = new Map([listed, review, ...out]
        .map((record) => [record.id, record]));

    assert.equal(records.get(listed.id)!.sources.length, 2);
    assert.equal(records.get(review.id)!.deleted, true);
    assert.equal(Budget.MonthSummary([...records.values()],
        "2030-03").expense, 6420);
});

test("deleted and unreadable reviews are left alone", () =>
{
    const deleted = { ...MakeReview("a", "applepay", NO_COLON),
        deleted: true };
    const unreadable = MakeReview("b", "sms", "hello");

    assert.deepEqual(Importer.ImportMails([deleted, unreadable], [], {}), []);
});
