# Behavior

The signatures and types are in `include/`. This file holds the exact rules
behind them. The logic modules are pure: they do not read the clock, except
`Dates.Local`'s time zone, and never change their arguments.

## Money

### `Parse(text)`

Accepts `18`, `18.5`, `18.00`, `1,234.50`, optionally with `₪`, `ILS`, `NIS`,
`ש"ח`, `שח` or `שקלים` before or after, with surrounding spaces or invisible
direction marks. Returns null for zero, negative, more than two decimals,
another currency, or anything else.

## Messages

### `ParseIsracardSms(body, mailDate)`

Parses `אושרה עסקה ב-DD/MM בסך X ש"ח ב<merchant>.` anywhere in the body. The
merchant ends at the end of its line, or at a period followed by `למידע`; one
final period is removed. The year is the latest of `mailDate`'s year -1, +0 or
+1 for which the date exists and is not more than 2 days after `mailDate`.
Returns null if the pattern is missing, the date does not exist, or the amount
or merchant is invalid.

### `ParseApplePay(body, mailDate)`

Body has lines `merchant: <name>` and `amount: <amount>` (label case is
ignored, the colon is optional, other lines are ignored). `date` is
`mailDate`. Null if either is missing or invalid.

### `ParseMail({id, subject, body, date})`

`date` is the mail's local date. The subject must be exactly `[EXP] sms`
or `[EXP] applepay` (case, outer spaces and the
number of spaces between the two words ignored); anything else, forwards and
replies included, gives null.
On success: an expense, `method: "credit"`, `category: "אחר"`,
`installments: 1`, `id: "mail-" + id`, one source. If the body cannot be
parsed: a `review` entry with the same id, `text: body`, `amount` (left out
when null) and `date` from `GuessDetails`,
`merchant: ""`, `category: "אחר"`.

### `GuessDetails(body, mailDate)`

For messages of unknown companies. It prefers giving nothing over guessing.

`amount` is the one amount written next to a shekel sign or word. It is null
when:
- there is none, or there are several different ones;
- a sign stands between two numbers and neither is clearly its own;
- the text mentions a refund, a cancellation, a decline or another currency,
  so such a message always stays a `review` that joins nothing.

Amounts described as a balance or a credit limit are skipped. Parts of dates
and times are not amounts.

`date` is the first real `DD/MM`, `DD/MM/YY`, `DD/MM/YYYY` or `DD.MM.YY(YY)`
date from 7 days before `mailDate` to 2 days after it, else `mailDate`.

## Importer

### `ImportMails(entries, mails, memory)`

Returns only the entries that are new or changed. `mails` are `ParseMail`
inputs; `memory` maps `MerchantKey(merchant)` to a category.

- A mail whose id is in the sources of any entry (deleted included) is
  ignored. The same mail twice in one call is imported once.
- The same purchase reported by both kinds is one entry: an incoming expense
  joins an existing credit expense that has the same amount, a date at most
  one day apart, a source of the other kind and none of its own kind. Each
  entry takes one mail of each kind. The closest date wins, then an entry that
  is not deleted. Entries created earlier in the same call count too.
- Joining adds the source. A joining SMS replaces the date, unless the entry
  is `edited` or `deleted`. Merchant, category and `deleted` are kept.
- A new expense takes its category from `memory`, else `אחר`.

- A `review` SMS that has an amount follows the same joining rule, so an
  unknown company's message completes an Apple Pay entry. The other way
  round, an Apple Pay expense that finds no expense to join takes over a
  matching `review` SMS that is not deleted: the result is an expense with the
  review's id and date, both sources, and no `text`.

- Undeleted reviews among `entries` are parsed again first. One that can now be
  read becomes an expense with the same id. If its purchase is already listed,
  the source joins that expense and the review is returned as deleted.

### `MerchantKey(merchant)`

Trimmed, lower-cased, inner whitespace collapsed to one space.

## Categories

### `Clean(names)`

Trimmed, without empty names and repeats, order kept, with `אחר` always last.

## Dates

### Budget months

A budget month starts on `startDay` (1 to 28, default 1) and ends the day before
the next one. It is named by the month it starts in: with 10, `2030-03` is
2030-03-10 to 2030-04-09. "Month" below means a budget month.

## Budget

### `Shares(entry, startDay)`

An expense with `installments` n > 1 is split into n consecutive months from
its date's month. Every part is `floor(amount / n)`; the remainder is added to
the first. Other income and expense entries give one share. Deleted and
`review` entries give none.

### `MonthSummary(entries, month, startDay)`

`balance` is `income - expense`, `byCategory` is `[{category, amount}]` for
expenses only, largest first, and `items` is `[{entry, amount, part, parts}]`
for every share in the month, newest entry date first (`part` counts from 1).

## Gmail

### `Load(knownIds, since)`

Uses only `callTool("Gmail", ...)` with `search_threads` (all pages; an empty
answer means none) and `get_thread`. Finds mail the account sent to itself
since that date whose subject starts with `[EXP]`. Mail without the `SENT`
label is ignored. A thread whose listed messages are complete and all known is
not read. `since` limits which threads are searched, so an older unknown mail
in a matching thread is returned too.

## Sync

- A run starts 14 days before the newest entry that came from mail and was not
  edited, or a year back when there is none.
- A remembered category is applied only while it is in the user's list.
- After an error that is not `retryable`, automatic runs stop until a manual
  run succeeds.
