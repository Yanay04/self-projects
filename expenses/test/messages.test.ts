import test from "node:test";
import assert from "node:assert/strict";

import { Messages } from "../src/messages.ts";
import {
    NO_COLON, OTHER_SMS, PayMail, SMS, SmsMail
} from "./samples.ts";

test("ParseIsracardSms reads the made-up sample", () =>
{
    assert.deepEqual(Messages.ParseIsracardSms(SMS, "2030-03-19"),
        { amount: 1800, merchant: "TEST BAKERY", date: "2030-03-19" });
});

test("ParseIsracardSms handles one line and dots in the name", () =>
{
    const body = "אושרה עסקה ב-1/3 בסך 2,000.10 ש\"ח בA.B. STORE. למידע";
    const parsed = Messages.ParseIsracardSms(body, "2030-03-01");

    assert.equal(parsed!.merchant, "A.B. STORE");
    assert.equal(parsed!.amount, 200010);
});

test("ParseIsracardSms picks the previous year in January", () =>
{
    const body = SMS.replace("19/03", "31/12");

    assert.equal(Messages.ParseIsracardSms(body, "2031-01-01")!.date,
        "2030-12-31");
});

test("ParseIsracardSms rejects other text and impossible dates", () =>
{
    assert.equal(Messages.ParseIsracardSms("hello", "2030-03-19"), null);
    assert.equal(Messages.ParseIsracardSms(SMS.replace("19/03", "31/02"),
        "2030-03-19"), null);
});

test("ParseApplePay reads labelled lines", () =>
{
    assert.deepEqual(Messages.ParseApplePay(PayMail("p").body, "2030-03-19"),
        { amount: 1800, merchant: "Test Bakery Ltd", date: "2030-03-19" });
    assert.equal(Messages.ParseApplePay("amount: 5", "2030-03-19"), null);
});

test("ParseMail ignores other subjects and keeps unparsed text", () =>
{
    assert.equal(Messages.ParseMail({
        id: "x", subject: "hi", body: SMS, date: "2030-03-19" }), null);

    const review = Messages.ParseMail(SmsMail("x", "עסקה בדולר"));

    assert.equal(review!.type, "review");
    assert.equal(review!.text, "עסקה בדולר");
});

test("a forwarded mail is not imported", () =>
{
    const mail = { ...SmsMail("f"), subject: "Fwd: [EXP] sms" };

    assert.equal(Messages.ParseMail(mail), null);
});

test("the word for info inside a name does not cut it", () =>
{
    const body = "אושרה עסקה ב-18/03 בסך 5 ש\"ח במרכז למידע. למידע";

    assert.equal(Messages.ParseIsracardSms(body, "2030-03-18")!.merchant,
        "מרכז למידע");
});

test("GuessDetails reads one amount and a date", () =>
{
    assert.deepEqual(Messages.GuessDetails(OTHER_SMS, "2030-03-19"),
        { amount: 4250, date: "2030-03-18" });
    assert.deepEqual(Messages.GuessDetails("חיוב 1,200 ש\"ח", "2030-03-19"),
        { amount: 120000, date: "2030-03-19" });
});

test("GuessDetails does not choose between different amounts", () =>
{
    const body = "רכישה 10 ש\"ח ועוד 500 ש\"ח ב-31/02";

    assert.deepEqual(Messages.GuessDetails(body, "2030-03-19"),
        { amount: null, date: "2030-03-19" });
});

test("an unknown company's message is a review with details", () =>
{
    const record = Messages.ParseMail(SmsMail("o", OTHER_SMS));

    assert.equal(record!.type, "review");
    assert.equal(record!.amount, 4250);
    assert.equal(record!.date, "2030-03-18");
    assert.equal("amount" in Messages.ParseMail(SmsMail("n", "hello"))!, false);
});

test("GuessDetails takes the number that belongs to the sign", () =>
{
    const bodies = [
        "רכישה בכרטיס 1234 ₪42.50 בחנות", "רכישה בכרטיס 1234\n₪42.50",
        "רכישה 18/03/30 ₪42.50", "רכישה 18/03 ₪42.50",
        "רכישה 18.03.30 ₪ 42.50", "רכישה בשעה 12:45 ₪42.50",
        "רכישה 42.50 שח", "רכישה 42.50 ש\'\'ח", "רכישה 42.50 שקלים",
        "רכישה 42.50 ש\"ח 3 תשלומים", "רכישה 42.50₪ 3 תשלומים",
        "רכישה 42.50 ש\"ח, יתרה 500 ש\"ח",
        "רכישה 42.50 ש\"ח. יתרת מסגרת 5,000 ש\"ח"
    ];

    for (const body of bodies)
    {
        assert.equal(Messages.GuessDetails(body, "2030-03-19").amount, 4250,
            body);
    }
});

test("GuessDetails gives no amount when it is not a clear purchase", () =>
{
    const bodies = [
        "כרטיס 1234 ₪ 42.50", "זיכוי על סך ₪42.50",
        "עסקה על סך ₪42.50 נדחתה", "עסקה בסך 42.50 ש\"ח בוטלה",
        "עסקה 42.50 ש\"ח לא אושרה", "עסקה 20 USD. חיוב 75 ש\"ח",
        "עסקה על סך 20$. יתרת מסגרת 5,000 ש\"ח", "יתרה 500 ש\"ח"
    ];

    for (const body of bodies)
    {
        assert.equal(Messages.GuessDetails(body, "2030-03-19").amount, null,
            body);
    }
});

test("GuessDetails ignores dates that are far from the mail", () =>
{
    for (const body of ["מועד חיוב 10/04", "לבירורים 24/7", "תשלום 1/3"])
    {
        assert.equal(Messages.GuessDetails(body, "2030-03-19").date,
            "2030-03-19", body);
    }
});

test("ParseApplePay reads labels without a colon", () =>
{
    assert.deepEqual(Messages.ParseApplePay(NO_COLON, "2030-03-19"),
        { amount: 6420, merchant: "Demo 7 Shop", date: "2030-03-19" });
});
