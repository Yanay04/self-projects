// Joins the SMS and the Apple Pay report of one purchase into one entry.

import type { IImporter } from "../include/i_importer.ts";
import type {
    CategoryMemory, Entry, Expense, Mail, MailKind, Review
} from "../include/types.ts";
import { Dates } from "./dates.ts";
import { Messages } from "./messages.ts";

const MAX_DAYS_BETWEEN_REPORTS = 1;

function MerchantKey(merchant: string): string
{
    return merchant.trim().toLowerCase().replace(/\s+/g, " ");
}

function Distance(a: Entry, b: Entry): number
{
    return Math.abs(Dates.DaysBetween(a.date, b.date));
}

function HasSource(entry: Entry, kind: MailKind): boolean
{
    return entry.sources.some((source) => kind === source.kind);
}

// A monthly expense that was created before its card charge was reported.
function IsUnreported(entry: Entry): boolean
{
    return undefined !== entry.recurring && 0 === entry.sources.length &&
        !entry.deleted;
}

// The closest entry that holds only the other report of this purchase.
function FindReport<T extends Entry>(candidates: T[],
    incoming: Expense | Review): T | undefined
{
    const kind = incoming.sources[0]!.kind;
    const otherKind = "sms" === kind ? "applepay" : "sms";

    return candidates
        .filter((entry) => incoming.amount === entry.amount &&
            (HasSource(entry, otherKind) || IsUnreported(entry)) &&
            !HasSource(entry, kind) &&
            MAX_DAYS_BETWEEN_REPORTS >= Distance(entry, incoming))
        .sort((a, b) => Distance(a, incoming) - Distance(b, incoming) ||
            Number(a.deleted) - Number(b.deleted))[0];
}

function FindExpense(entries: Entry[],
    incoming: Expense | Review): Expense | undefined
{
    return undefined === incoming.amount ? undefined : FindReport(
        entries.filter((entry) => "expense" === entry.type)
            .filter((entry) => "credit" === entry.method), incoming);
}

function FindReview(entries: Entry[], incoming: Expense): Review | undefined
{
    return HasSource(incoming, "applepay") ? FindReport(
        entries.filter((entry) => "review" === entry.type)
            .filter((entry) => !entry.deleted), incoming) : undefined;
}

function Join(expense: Expense, incoming: Expense | Review): Expense
{
    const takeDate = "sms" === incoming.sources[0]!.kind &&
        !expense.edited && !expense.deleted;

    return {
        ...expense,
        date: takeDate ? incoming.date : expense.date,
        sources: [...expense.sources, ...incoming.sources]
    };
}

function AddExpense(entries: Entry[], incoming: Expense,
    memory: CategoryMemory): Expense
{
    const key = MerchantKey(incoming.merchant);
    const category = Object.hasOwn(memory, key)
        ? memory[key]! : incoming.category;
    const review = FindReview(entries, incoming);

    return undefined === review
        ? { ...incoming, category }
        : { ...incoming, category, id: review.id, date: review.date,
            sources: [...review.sources, ...incoming.sources] };
}

// Decides what an incoming entry turns into beside the existing ones.
function Combine(entries: Entry[], incoming: Expense | Review,
    memory: CategoryMemory): Entry
{
    const expense = FindExpense(entries, incoming);
    let result: Entry = incoming;

    if (undefined !== expense)
    {
        result = Join(expense, incoming);
    }
    else if ("expense" === incoming.type)
    {
        result = AddExpense(entries, incoming, memory);
    }

    return result;
}

// Reads a review again, in case the parsers have learned its format.
function Reread(review: Review): Expense | Review | null
{
    const { kind, mailId } = review.sources[0]!;

    return Messages.ParseMail({ id: mailId, subject: `[EXP] ${kind}`,
        body: review.text, date: review.date });
}

// Whether a joined purchase already holds this review's mail: an earlier import
// stopped before it could mark the review as deleted.
function IsJoined(entries: Iterable<Entry>, review: Entry): boolean
{
    const { mailId } = review.sources[0]!;

    return [...entries].some((entry) => entry.id !== review.id &&
        entry.sources.some((source) => mailId === source.mailId));
}

function ResolveReviews(entries: Entry[],
    memory: CategoryMemory): Map<string, Entry>
{
    const all = new Map(entries.map((entry) => [entry.id, entry]));
    const changed = new Map<string, Entry>();

    for (const review of entries)
    {
        const reread = "review" === review.type && !review.deleted
            ? Reread(review) : null;

        if ("expense" === reread?.type && IsJoined(all.values(), review))
        {
            changed.set(review.id, { ...review, deleted: true });
        }
        else if ("expense" === reread?.type)
        {
            all.delete(review.id);

            const result = Combine([...all.values()], reread, memory);

            all.set(result.id, result);
            changed.set(result.id, result);

            // Keep the mail known when its purchase is already listed. The
            // purchase comes first: if saving stops between the two, the
            // next import can still finish.
            if (result.id !== review.id)
            {
                changed.set(review.id, { ...review, deleted: true });
            }
        }
    }

    return changed;
}

function ImportMails(entries: Entry[], mails: Mail[],
    memory: CategoryMemory): Entry[]
{
    const changed = ResolveReviews(entries, memory);
    const all = new Map<string, Entry>([
        ...entries.map((entry): [string, Entry] => [entry.id, entry]),
        ...changed]);
    const seen = new Set(entries.flatMap(
        (entry) => entry.sources.map((source) => source.mailId)));

    for (const mail of mails)
    {
        const incoming = seen.has(mail.id) ? null : Messages.ParseMail(mail);

        if (null !== incoming)
        {
            const result = Combine([...all.values()], incoming, memory);

            seen.add(mail.id);
            all.set(result.id, result);
            changed.set(result.id, result);
        }
    }

    return [...changed.values()];
}

function HasTwin(entries: Entry[], entry: Entry): boolean
{
    return entries.some((other) => other.id !== entry.id &&
        "expense" === other.type && !other.deleted &&
        other.amount === entry.amount &&
        MAX_DAYS_BETWEEN_REPORTS >= Distance(other, entry));
}

export const Importer: IImporter = { ImportMails, MerchantKey, HasTwin };
