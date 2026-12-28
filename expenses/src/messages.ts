// Parsers for the mails that the phone's shortcuts send.

import type { Guess, IMessages, Purchase } from "../include/i_messages.ts";
import type {
    Agorot, DateText, Expense, Mail, MailKind, Review
} from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Dates } from "./dates.ts";
import { CleanText, Money, SHEKEL, SHEKEL_WORD } from "./money.ts";

const MAX_DAYS_AFTER_MAIL = 2;
const MAX_DAYS_BEFORE_MAIL = 7;

const SUBJECT = /^\s*\[exp\]\s*(sms|applepay)\s*$/i;
const ISRACARD = new RegExp(
    "אושרה עסקה ב-?\\s*(\\d{1,2})/(\\d{1,2})\\s+בסך\\s+([\\d.,]+)\\s*" +
    SHEKEL + "\\s+ב-?([^\\n]+?)[ \\t]*(?=\\n|(?<=\\.)[ \\t]*למידע|$)");

// Messages that are not a plain shekel purchase must never be merged with
// one, so no amount is taken from them.
const NOT_A_PURCHASE = new RegExp("זיכוי|זוכה|זיכינו|החזר|(?<!ל)ביטול|" +
    "בוטל|נדח|סורב|סירוב|לא אושר|" +
    "[$€£]|USD|EUR|GBP|דולר|אירו|יורו", "i");
const BALANCE = /יתר[הת]|מסגרת|נותר/;

// A number that is not a part of a date, a time or a longer number.
const NUMBER = "(?<![\\d.,:/])\\d+(?:,\\d{3})*(?:\\.\\d+)?" +
    "(?![\\d:/]|[.,]\\d)";

// DD/MM, DD/MM/YY(YY) or DD.MM.YY(YY).
const DATE = new RegExp("(?<![\\d./])(\\d{1,2})(?:" +
    "\\/(\\d{1,2})(?:\\/(\\d{4}|\\d{2}))?|" +
    "\\.(\\d{1,2})\\.(\\d{4}|\\d{2}))(?![\\d/])", "g");

// The SMS has no year: take the latest one that is not in the future.
function ResolveDate(day: string, month: string,
    mailDate: DateText): DateText | null
{
    const mailYear = Number(mailDate.slice(0, 4));
    const tail = `${month.padStart(2, "0")}-${day.padStart(2, "0")}`;

    return [mailYear + 1, mailYear, mailYear - 1]
        .map((year) => `${year}-${tail}`)
        .find((date) => Dates.IsReal(date) &&
            MAX_DAYS_AFTER_MAIL >= Dates.DaysBetween(mailDate, date)) ?? null;
}

function ParseIsracardSms(body: string, mailDate: DateText): Purchase | null
{
    const match = ISRACARD.exec(CleanText(body));
    let parsed = null;

    if (null !== match)
    {
        const amount = Money.Parse(match[3]!);
        const merchant = match[4]!.replace(/\.$/, "").trim();
        const date = ResolveDate(match[1]!, match[2]!, mailDate);

        if (null !== amount && null !== date && "" !== merchant)
        {
            parsed = { amount, merchant, date };
        }
    }

    return parsed;
}

function ParseApplePay(body: string, mailDate: DateText): Purchase | null
{
    const text = CleanText(body);
    const merchant =
        /^[ \t]*merchant[ \t]*:?(.*)$/im.exec(text)?.[1]?.trim() ?? "";
    const amount = Money.Parse(
        /^[ \t]*amount[ \t]*:?(.*)$/im.exec(text)?.[1] ?? "");

    return "" !== merchant && null !== amount
        ? { amount, merchant, date: mailDate } : null;
}

function GuessDate(text: string, mailDate: DateText): DateText
{
    const dates = [...text.matchAll(DATE)].map((match) =>
    {
        const date = ResolveDate(match[1]!, (match[2] ?? match[4])!,
            mailDate);
        const year = match[3] ?? match[5] ?? "";

        // Billing dates and phrases such as 24/7 are not close to the mail.
        return null !== date && date.slice(0, 4).endsWith(year) &&
            MAX_DAYS_BEFORE_MAIL >= Dates.DaysBetween(date, mailDate)
            ? date : null;
    });

    return dates.find((date) => null !== date) ?? mailDate;
}

// The number that a shekel sign belongs to, or null when unclear.
function NumberBeside(before: string, sign: string,
    after: string): string | null
{
    const left = new RegExp(`(${NUMBER})([ \\t]*)$`).exec(before);
    const right = new RegExp(`^([ \\t]*)(${NUMBER})`).exec(after);
    const isWord = new RegExp(SHEKEL_WORD).test(sign);
    let chosen = null;

    if (null === left || null === right)
    {
        chosen = left?.[1] ?? right?.[2] ?? null;
    }
    else if (isWord || ("" === left[2] && "" !== right[1]))
    {
        chosen = left[1]!;
    }
    else if ("" === right[1] && "" !== left[2])
    {
        chosen = right[2]!;
    }

    return chosen;
}

function IsBalance(before: string): boolean
{
    return BALANCE.test(before.split(/[.;\n]|,\s/).at(-1)!);
}

function GuessAmount(text: string): Agorot | null
{
    const amounts = new Set<Agorot | null>();

    for (const match of text.matchAll(new RegExp(SHEKEL, "g")))
    {
        const before = text.slice(0, match.index);
        const number = NumberBeside(before, match[0],
            text.slice(match.index + match[0].length));

        if (!IsBalance(before))
        {
            amounts.add(null === number ? null : Money.Parse(number));
        }
    }

    const [only = null] = amounts;

    return 1 === amounts.size && !NOT_A_PURCHASE.test(text) ? only : null;
}

function GuessDetails(body: string, mailDate: DateText): Guess
{
    const text = CleanText(body);

    return { amount: GuessAmount(text), date: GuessDate(text, mailDate) };
}

function ParseMail({ id, subject, body, date }: Mail): Expense | Review | null
{
    const kind = SUBJECT.exec(CleanText(subject))?.[1]
        ?.toLowerCase() as MailKind | undefined;
    let entry: Expense | Review | null = null;

    if (undefined !== kind)
    {
        const purchase = "sms" === kind
            ? ParseIsracardSms(body, date) : ParseApplePay(body, date);
        const base = {
            id: `mail-${id}`,
            category: Categories.DEFAULT,
            sources: [{ kind, mailId: id }],
            deleted: false,
            edited: false
        };

        if (null !== purchase)
        {
            entry = { ...base, type: "expense", ...purchase,
                method: "credit", installments: 1 };
        }
        else
        {
            const guess = GuessDetails(body, date);

            entry = { ...base, type: "review", merchant: "", text: body,
                date: guess.date,
                ...(null === guess.amount ? {} : { amount: guess.amount }) };
        }
    }

    return entry;
}

export const Messages: IMessages = {
    ParseIsracardSms, ParseApplePay, GuessDetails, ParseMail
};
