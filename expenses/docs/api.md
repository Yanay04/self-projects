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
  the source joins that expense and the review is returned as deleted, after
  the expense. A review whose mail another entry already holds is only returned
  as deleted.

- A monthly expense's entry counts as the other report while it has no source
  and is not deleted, so its card charge joins it instead of adding a second
  expense.

### `MerchantKey(merchant)`

Trimmed, lower-cased, inner whitespace collapsed to one space.

## Categories

### `Clean(names)`

Trimmed, without empty names and repeats, order kept, with `אחר` always last.

## Recurring

### `Due(entries, expenses, today)`

A monthly expense is charged on the day of `from`, or on the last day of a
shorter month, from `from` to `until` (included). Every charge up to `today`
that has no entry yet gets one: an expense with `recurring: "<id>/<YYYY-MM>"`,
no sources, and an id made of the same two parts, so two devices create the
same entry. An entry that was edited or marked as deleted still counts as that
month's. Nothing is created ahead of time, and a change to the monthly expense
does not touch entries that exist.

When the method is `credit` and mail already reported an unclaimed card expense
with the same amount at most one day from the charge, that expense is marked
with `recurring` instead, and takes the name and category unless it was edited.
The closest charge wins. An undeleted review with that amount counts as well: it
becomes the month's expense, with its own id, date and source.
A card charge more than one day away is listed separately.

### `Next(expense, today)`

The first charge after `today`, or null past `until`.

## Classifier

### `ParseRules(text, categories)`

One rule per line: `word = category`, or `word, word = category`. The last `=`
splits the line. `badLine` is the first line without a word, without `=` or
with a category that is not in `categories`.

### `Classify(entries, memory, rules)`

Only an expense from mail that is not `edited`, not `deleted` and still in
`אחר` can change. It gets the category in `memory` under `MemoryKey`, else that
of a rule whose word appears in the merchant as whole words. Case and
punctuation are ignored, so `bar` matches `Test Bar` and not `Barber`. The
longest word wins, then the first rule.

### `MemoryKey(entry)`

`MerchantKey` of `mailMerchant`, else of `merchant`. The editor sets
`mailMerchant` when it first saves an entry from mail, so a renamed entry still
teaches the category of the name that the next mail will carry. `Recurring.Due`
sets it too when it renames a charge. Entries first
edited before this field existed do not have it.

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

Up to 5 threads are read at the same time. The first failed read rejects the
load and no other read is started. A call that is not answered within 60 seconds
is cancelled and rejects with `{code: "timeout", retryable: true}`.

## Sync

- A run starts 14 days before the newest entry that came from mail and was not
  edited, or a year back when there is none.
- Changes are saved one at a time. If an entry that is about to be saved was
  changed in the store since the import read it, the import is computed again
  from the store, so an edit or a deletion made meanwhile is kept. Two devices
  that write the same entry at the same moment are not covered: the storage has
  no transactions and the last write wins.
- A remembered category or a rule is applied only while its category is in the
  user's list. Every run first lists the monthly expenses that are due and
  classifies the stored entries, also when mail is not available. Rules, memory
  or monthly expenses that change during a run apply to its next saves.
- After an error that is not `retryable`, automatic runs do only that first part,
  without a status, until a manual run succeeds.
