// Made-up mails and entries shared by the tests.

import type { Expense, Income, Mail, MailKind, Review } from
    "../include/types.ts";

export const SMS = "שלום,\nבכרטיסך המסתיים ב- 0000, אושרה עסקה ב-19/03 " +
    "בסך 18.00 ש\"ח בTEST BAKERY.\nלמידע נוסף באפליקציה.\n";
export const OTHER_SMS =
    "בוצעה רכישה בכרטיסך בתאריך 18/03/30 על סך ₪42.50 בחנות";
export const NO_COLON = "merchantDemo 7 Shop\namount₪64.20";

export function SmsMail(id: string, body = SMS, date = "2030-03-19"): Mail
{
    return { id, subject: "[EXP] sms", body, date };
}

export function PayMail(id: string, amount = "₪18.00",
    date = "2030-03-19"): Mail
{
    const body = `merchant: Test Bakery Ltd\namount: ${amount}`;

    return { id, subject: "[EXP] applepay", body, date };
}

export function MakeExpense(overrides: Partial<Expense> = {}): Expense
{
    return {
        id: "e1", type: "expense", amount: 1000, date: "2030-03-10",
        merchant: "Shop", category: "אחר", method: "cash", installments: 1,
        sources: [], deleted: false, edited: false, ...overrides
    };
}

export function MakeIncome(overrides: Partial<Income> = {}): Income
{
    return {
        id: "i1", type: "income", amount: 2000, date: "2030-03-10",
        merchant: "Work", category: "ביט", sources: [], deleted: false,
        edited: false, ...overrides
    };
}

export function MakeReview(id: string, kind: MailKind, text: string): Review
{
    return { id: `mail-${id}`, type: "review", amount: 6420,
        date: "2030-03-19", merchant: "", category: "אחר", text,
        sources: [{ kind, mailId: id }], deleted: false, edited: false };
}
