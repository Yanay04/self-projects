"use strict";

// Pure logic of the expenses app. The contract is in API.md.
// Wrapped in a function so the browser gets a single global, `Logic`.
(function ()
{
    const EXPENSE_CATEGORIES = ["מזון", "מסעדות", "תחבורה", "קניות",
        "חשבונות", "בריאות", "פנאי", "אחר"];
    const INCOME_CATEGORIES = ["משכורת", "ביט", "אחר"];
    const DEFAULT_CATEGORY = "אחר";
    const MS_PER_DAY = 24 * 60 * 60 * 1000;
    const MAX_DAYS_AFTER_MAIL = 2;
    const MAX_DAYS_BETWEEN_REPORTS = 1;

    // Mail and SMS text carries invisible direction marks and hard spaces.
    const DIRECTION_MARKS = /[\u200e\u200f\u202a-\u202e\u2066-\u2069]/g;
    const AMOUNT = /^(\d{1,3}(?:,\d{3})+|\d+)(?:\.(\d{1,2}))?$/;
    const SHEKEL = "(?:₪|ILS|NIS|ש[\"״”]ח)";
    const ISRACARD = new RegExp(
        "אושרה עסקה ב-?\\s*(\\d{1,2})/(\\d{1,2})\\s+בסך\\s+([\\d.,]+)\\s*" +
        SHEKEL + "\\s+ב-?([^\\n]+?)[ \\t]*(?=\\n|(?<=\\.)[ \\t]*למידע|$)");

    function Clean(text)
    {
        return String(text).replace(DIRECTION_MARKS, "")
            .replace(/\u00a0/g, " ").replace(/\r/g, "");
    }

    function ParseAmount(text)
    {
        const bare = Clean(text).trim()
            .replace(new RegExp(`^${SHEKEL}|${SHEKEL}$`, "g"), "").trim();
        const match = AMOUNT.exec(bare);
        let agorot = null;

        if (null !== match)
        {
            const whole = Number(match[1].replace(/,/g, ""));
            const part = Number((match[2] ?? "").padEnd(2, "0"));
            const total = whole * 100 + part;

            agorot = (0 < total && Number.isSafeInteger(total)) ? total : null;
        }

        return agorot;
    }

    function ToUtc(date)
    {
        const [year, month, day] = date.split("-").map(Number);

        return Date.UTC(year, month - 1, day);
    }

    function DaysBetween(from, to)
    {
        return (ToUtc(to) - ToUtc(from)) / MS_PER_DAY;
    }

    // The SMS has no year: take the latest one that is not in the future.
    function ResolveDate(day, month, mailDate)
    {
        const mailYear = Number(mailDate.slice(0, 4));
        const Pad = (value) => String(value).padStart(2, "0");
        let resolved = null;

        for (let year = mailYear + 1;
            null === resolved && mailYear - 1 <= year; --year)
        {
            const date = `${year}-${Pad(month)}-${Pad(day)}`;
            const isReal = date ===
                new Date(ToUtc(date)).toISOString().slice(0, 10);

            if (isReal &&
                MAX_DAYS_AFTER_MAIL >= DaysBetween(mailDate, date))
            {
                resolved = date;
            }
        }

        return resolved;
    }

    function ParseIsracardSms(body, mailDate)
    {
        const match = ISRACARD.exec(Clean(body));
        let parsed = null;

        if (null !== match)
        {
            const amount = ParseAmount(match[3]);
            const merchant = match[4].replace(/\.$/, "").trim();
            const date = ResolveDate(Number(match[1]), Number(match[2]),
                mailDate);

            if (null !== amount && null !== date && "" !== merchant)
            {
                parsed = { amount, merchant, date };
            }
        }

        return parsed;
    }

    function ParseApplePay(body, mailDate)
    {
        const text = Clean(body);
        const merchant = /^[ \t]*merchant:(.*)$/im.exec(text)?.[1].trim();
        const amountText = /^[ \t]*amount:(.*)$/im.exec(text)?.[1];
        const amount = undefined === amountText
            ? null : ParseAmount(amountText);
        let parsed = null;

        if (merchant && null !== amount)
        {
            parsed = { amount, merchant, date: mailDate };
        }

        return parsed;
    }

    function ParseMail({ id, subject, body, date })
    {
        const found = /^\s*\[exp\]\s*(sms|applepay)\s*$/i.exec(Clean(subject));
        let record = null;

        if (null !== found)
        {
            const kind = found[1].toLowerCase();
            const Parse = "sms" === kind ? ParseIsracardSms : ParseApplePay;
            const parsed = Parse(body, date);
            const base = {
                id: `mail-${id}`,
                category: DEFAULT_CATEGORY,
                sources: [{ kind, mailId: id }],
                deleted: false,
                edited: false
            };

            record = null === parsed
                ? { ...base, type: "review", date, merchant: "", text: body }
                : { ...base, type: "expense", ...parsed, method: "credit",
                    installments: 1 };
        }

        return record;
    }

    function MerchantKey(merchant)
    {
        return String(merchant).trim().toLowerCase().replace(/\s+/g, " ");
    }

    function HasSource(record, kind)
    {
        return record.sources.some((source) => kind === source.kind);
    }

    function FindTwin(records, incoming)
    {
        const kind = incoming.sources[0].kind;
        const otherKind = "sms" === kind ? "applepay" : "sms";
        const Distance = (record) =>
            Math.abs(DaysBetween(record.date, incoming.date));

        return records
            .filter((record) => "expense" === record.type &&
                "credit" === record.method &&
                incoming.amount === record.amount &&
                HasSource(record, otherKind) && !HasSource(record, kind) &&
                MAX_DAYS_BETWEEN_REPORTS >= Distance(record))
            .sort((a, b) => Distance(a) - Distance(b) ||
                a.deleted - b.deleted)[0];
    }

    function Join(record, incoming)
    {
        const takeDate = "sms" === incoming.sources[0].kind &&
            !record.edited && !record.deleted;

        return {
            ...record,
            date: takeDate ? incoming.date : record.date,
            sources: [...record.sources, ...incoming.sources]
        };
    }

    function ImportMails(records, mails, memory)
    {
        const all = new Map(records.map((record) => [record.id, record]));
        const changed = new Map();
        const seen = new Set(records.flatMap(
            (record) => record.sources.map((source) => source.mailId)));

        for (const mail of mails)
        {
            const incoming = seen.has(mail.id) ? null : ParseMail(mail);

            if (null !== incoming)
            {
                const twin = "expense" === incoming.type
                    ? FindTwin([...all.values()], incoming) : undefined;
                let result = incoming;

                if (undefined !== twin)
                {
                    result = Join(twin, incoming);
                }
                else if ("expense" === incoming.type)
                {
                    const key = MerchantKey(incoming.merchant);

                    if (Object.hasOwn(memory, key))
                    {
                        result = { ...incoming, category: memory[key] };
                    }
                }

                seen.add(mail.id);
                all.set(result.id, result);
                changed.set(result.id, result);
            }
        }

        return [...changed.values()];
    }

    function AddMonths(month, count)
    {
        const [year, number] = month.split("-").map(Number);
        const date = new Date(Date.UTC(year, number - 1 + count, 1));

        return date.toISOString().slice(0, 7);
    }

    function Shares(record)
    {
        let shares = [];

        if (!record.deleted && "review" !== record.type)
        {
            const parts = "expense" === record.type
                ? Math.max(1, record.installments ?? 1) : 1;
            const each = Math.floor(record.amount / parts);
            const first = record.amount - each * (parts - 1);
            const start = record.date.slice(0, 7);

            shares = Array.from({ length: parts }, (_, i) => ({
                month: AddMonths(start, i),
                amount: 0 === i ? first : each
            }));
        }

        return shares;
    }

    function MonthSummary(records, month)
    {
        const items = records.flatMap((record) =>
        {
            const shares = Shares(record);

            return shares
                .map((share, i) => ({ record, amount: share.amount,
                    part: i + 1, parts: shares.length, month: share.month }))
                .filter((item) => month === item.month)
                .map(({ month: _, ...item }) => item);
        });
        const categories = new Map();
        let income = 0;
        let expense = 0;

        for (const { record, amount } of items)
        {
            if ("income" === record.type)
            {
                income += amount;
            }
            else
            {
                expense += amount;
                categories.set(record.category,
                    (categories.get(record.category) ?? 0) + amount);
            }
        }

        items.sort((a, b) => b.record.date.localeCompare(a.record.date));

        const byCategory = [...categories]
            .map(([category, amount]) => ({ category, amount }))
            .sort((a, b) => b.amount - a.amount);

        return { income, expense, balance: income - expense, byCategory,
            items };
    }

    function Trend(records, month, count)
    {
        return Array.from({ length: count }, (_, i) =>
        {
            const current = AddMonths(month, i - count + 1);
            const { income, expense } = MonthSummary(records, current);

            return { month: current, income, expense };
        });
    }

    const api = {
        EXPENSE_CATEGORIES, INCOME_CATEGORIES, ParseAmount,
        ParseIsracardSms, ParseApplePay, ParseMail, ImportMails, MerchantKey,
        Shares, MonthSummary, Trend
    };

    if ("undefined" === typeof module)
    {
        globalThis.Logic = api;
    }
    else
    {
        module.exports = api;
    }
}());
