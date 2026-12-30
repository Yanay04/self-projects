# Expenses

A personal expense and income tracker for the iPhone home screen. Card charges
come in by themselves; cash, Bit and income are added by hand. The interface is
in Hebrew and amounts are in shekels.

It is a single HTML page, published as a private artifact on claude.ai. There is
no server to run and there are no keys or `.env` files to set up.

## How it works

```text
card SMS   ---> iPhone shortcut --+
                                  +--> mail to yourself --> Gmail --> the app
Apple Pay  ---> iPhone shortcut --+    subject "[EXP] ..."
```

- The app checks Gmail by itself while it is open, through the Gmail connector
  of your own Claude account.
- An SMS and an Apple Pay report with the same amount, up to one day apart, are
  joined into one expense.
- Isracard approval messages are read in full. Messages it cannot read fully,
  including refunds and foreign currency, wait in a review list and are not
  counted until you complete them.
- Order confirmations from shops are not read, only the `[EXP]` mails.

## Features

- Balance, categories and a six-month trend.
- A budget month that starts on any day from 1 to 28.
- Installments, split over the following months.
- Monthly expenses that are listed by themselves on the day of the charge.
- Your own category lists. The app remembers the category you chose for each
  merchant, and keyword rules such as `bar = מסעדות` classify new ones.

## Known limits

- A charge that sends neither an SMS nor an Apple Pay report has to be added by
  hand.
- An expense added by hand is not joined with an SMS that arrives later, so it
  may appear twice.
- New charges arrive only as fast as the phone sends the mail.

## Install

These guides are in Hebrew:

1. [docs/install.md](docs/install.md): create your own private copy.
2. [docs/setup.md](docs/setup.md): connect Gmail and build the two shortcuts.

## Development

Needs `make` and Node.js: 22.18 or newer in version 22, or 24.2 and up. The code
is TypeScript with no runtime libraries.

```sh
make        # check types and build dist/expenses.html
make test   # the same, then run the tests
```

The first run installs the development tools. `dist/expenses.html` is generated,
so change `src/` and build again instead of editing it. The tests cover the
logic, mail, storage and sync, but not the screens.

| Path | Contents |
|---|---|
| `include/` | Shared types and the interface of each module |
| `src/` | The implementation, one responsibility per file |
| `test/` | Tests, with made-up data only |
| `docs/` | [Exact behavior](docs/api.md) and the two guides above |
| `dist/` | The built page that people install |

Read [CLAUDE.md](CLAUDE.md) before changing code: it holds the work process,
the module dependencies and the style rules.

## Privacy

Transactions are kept in the private storage of your artifact, and the
messages also stay in your Gmail. The repository is public, so never commit real
messages, card digits, amounts, merchants or email addresses.
