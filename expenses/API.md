# Contract of `src/logic.js`

CommonJS in Node (`require("../src/logic.js")`) and a global `Logic` in the
browser. Pure: no function reads the clock or changes its arguments.

Money is a positive integer number of agorot. Dates are `YYYY-MM-DD`, months
are `YYYY-MM`.

## Record

```js
{
    id: "string",
    type: "expense" | "income" | "review",
    amount: 1800,               // absent on "review"
    date: "2030-03-19",
    merchant: "string",         // free text; description for manual records
    category: "string",
    method: "credit" | "cash" | "bit",   // absent on "income" and "review"
    installments: 1,            // integer >= 1, expenses only
    sources: [{ kind: "sms" | "applepay" | "unknown", mailId: "string" }],
    deleted: false,
    edited: false,              // true once the user changed it
    text: "string"              // original mail body, "review" only
}
```

## Constants

- `EXPENSE_CATEGORIES`: `["מזון","מסעדות","תחבורה","קניות","חשבונות",
  "בריאות","פנאי","אחר"]`
- `INCOME_CATEGORIES`: `["משכורת","ביט","אחר"]`

## Functions

### `ParseAmount(text) -> agorot | null`

Accepts `18`, `18.5`, `18.00`, `1,234.50`, optionally with `₪` `ILS`, `NIS` or `ש"ח` before
or after, with surrounding spaces or invisible direction marks. Returns null
for zero, negative, more than two decimals, another currency, or anything else.

### `ParseIsracardSms(body, mailDate) -> {amount, merchant, date} | null`

Parses `אושרה עסקה ב-DD/MM בסך X ש"ח ב<merchant>.` anywhere in the body. The
merchant ends at the end of its line, or at a period followed by `למידע`; one
final period is removed. The year is the latest of `mailDate`'s year -1, +0 or
+1 for which the date exists and is not more than 2 days after `mailDate`. Returns null if the pattern is
missing, the date does not exist, or the amount or merchant is invalid.

### `ParseApplePay(body, mailDate) -> {amount, merchant, date} | null`

Body has lines `merchant: <name>` and `amount: <amount>` (label case is
ignored, other lines are ignored). `date` is `mailDate`. Null if either is
missing or invalid.

### `ParseMail({id, subject, body, date}) -> Record | null`

`date` is the mail's local date. The subject must be exactly `[EXP] sms`
or `[EXP] applepay` (case, outer spaces and the
number of spaces between the two words ignored); anything else, forwards and
replies included, gives null.
On success: an expense, `method: "credit"`, `category: "אחר"`,
`installments: 1`, `id: "mail-" + id`, one source. If the body cannot be
parsed: a `review` record with the same id, `text: body`, `date`,
`merchant: ""`, `category: "אחר"`.

### `ImportMails(records, mails, memory) -> Record[]`

Returns only the records that are new or changed. `mails` are `ParseMail`
inputs; `memory` maps `MerchantKey(merchant)` to a category.

- A mail whose id is in the sources of any record (deleted included) is
  ignored. The same mail twice in one call is imported once.
- The same purchase reported by both kinds is one record: an incoming expense
  joins an existing credit expense that has the same amount, a date at most one
  day apart, a source of the other kind and none of its own kind. Each record
  takes one mail of each kind. The closest date wins, then a record that is not deleted. Records created earlier
  in the same call count too.
- Joining adds the source. A joining SMS replaces the date, unless the record
  is `edited` or `deleted`. Merchant, category and `deleted` are kept.
- A new expense takes its category from `memory`, else `אחר`.

### `MerchantKey(merchant) -> string`

Trimmed, lower-cased, inner whitespace collapsed to one space.

### `Shares(record) -> [{month, amount}]`

An expense with `installments` n > 1 is split into n consecutive months from
its date's month. Every part is `floor(amount / n)`; the remainder is added to
the first. Other income and expense records give one share. Deleted and
`review` records give none.

### `MonthSummary(records, month)`

`-> {income, expense, balance, byCategory, items}` where `balance` is
`income - expense`, `byCategory` is `[{category, amount}]` for expenses only,
largest first, and `items` is `[{record, amount, part, parts}]` for every share
in the month, newest record date first (`part` counts from 1).

### `Trend(records, month, count) -> [{month, income, expense}]`

`count` consecutive months ending at `month`, oldest first.

# Contract of `src/mail.js`

Same module style; the browser global is `Mail`.

### `LocalDate(timestamp) -> date`

The device's local calendar date of an ISO timestamp.

### `LoadMails(mcp, knownIds, sinceDate) -> Promise<Mail[]>`

`mcp` is the artifact's connector namespace; only `mcp.callTool("Gmail", tool,
input, options)` is used, reading `payload` of the result. Finds mail the
account sent to itself since `sinceDate` whose subject starts with `[EXP]`,
through `search_threads` (all pages; an empty object means none) and
`get_thread`. Returns `{id, subject, body, date}`, oldest first, leaving out
ids in the `knownIds` Set and mail without the `SENT` label. A thread whose
listed messages are complete and all known is not fetched. `sinceDate`
limits which threads are searched: older unread-by-the-app mail in a matching
thread is returned too. Connector errors reject unchanged.
