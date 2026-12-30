# Expenses App: AI-Assisted Development

A personal expense and income tracker, published as a claude.ai artifact and
used from an iPhone home screen. Every agent working in this folder must follow
this document.

This document authorizes the independent (fresh-context) agents described
below, so it need not be requested again each time.

Communicate with the developer in Hebrew; write code, comments and this file in
English. If anything is unclear, ask before proceeding.

## Ownership

The human developer owns the design and the final result. Agents may propose,
implement, test, and review changes, but they must make assumptions explicit,
preserve existing interfaces unless a change is approved, and report what was
actually verified.

## Required development cycle

For a non-trivial feature or refactor:

1. **Understand the task.** Read the code, tests and instructions. Restate the
   goal, constraints, failure cases and open assumptions. Ask about any
   ambiguity that could change the API, behavior, scope or acceptance criteria.
2. **Propose the API and get approval.** Inputs, outputs, errors, invalid
   input, state changes. Prefer the smallest interface. No implementation or
   contract tests before approval.
3. **Confirm permissions.** State the project, actions, directories, commands
   and external effects. A project permission never covers destructive
   operations, publishing to others, pushing, sending messages, accessing
   secrets, or files outside this folder.
4. **Write TDD tests** for the public contract before implementation.
5. **Prepare held-out tests** with a fresh agent, from the contract only. The
   implementation agent must not see or modify them. If isolation is not
   available, say so.
6. **Implement** only what the contract requires. Never weaken, delete or skip
   a failing test to make it pass.
7. **Add coverage-oriented tests** for branches and error paths.
8. **Verify all test sets.**
9. **Independent code review** by a fresh agent, until no actionable issues
   remain.
10. **Human review and handoff:** API, choices, tests run, results, risks,
    assumptions, and what could not be verified.

Small, low-risk edits may compress the cycle but keep the requirements, API
approval, permission boundary, verification and an honest handoff. A request
that already contains an explicit API or authorization satisfies that gate.

## Approval gates

```text
requirements understood
        |
        v
human approves API
        |
        v
required project permission confirmed
        |
        v
tests and implementation begin
```

Reading files and other non-mutating discovery is allowed before these gates.

## Agent roles

- **Contract/TDD agent:** defines the API and writes the visible tests.
- **Held-out-test agent:** black-box tests from the contract, kept hidden from
  the implementation agent.
- **Implementation agent:** implements against the API and visible tests.
- **Coverage agent:** adds structural and error-path tests afterwards.
- **Review agent:** fresh code review after all tests pass.

Do not claim role separation when one context has seen both sides.

## TypeScript conventions

### Files

- `include/`: public declarations only. `types.ts` holds the shared data,
  `i_<module>.ts` the interface of each module with its client documentation,
  `platform.ts` the claude.ai runtime. No behavior.
- `src/`: one responsibility per file; developer documentation goes here.
- `test/`: one `<module>.test.ts` per module, `samples.ts` for made-up data.
- `docs/`: `api.md` (exact rules), `setup.md` (phone), `install.md` (others).
- `dist/expenses.html`: built by `make`, never edited by hand. It is the file
  people install and the one published to the artifact as `index.html`.
- No frameworks and no runtime libraries. `typescript`, `esbuild` and
  `@types/node` are development tools only.

### Dependencies between modules

```text
main -> view, editor, settings, recurring_form, sync, store, gmail
                                                       (creates and connects)
view -> budget, dates, recurring
recurring_form -> categories, money, dates, ids
editor -> importer, categories, classifier,
                                       money, dates, ids
settings -> categories, classifier
sync -> importer, categories, classifier, recurring, dates
recurring -> dates
classifier -> importer, categories
importer -> messages, dates  messages -> money, dates, categories
budget -> dates              gmail -> dates
```

- Arrows never point back, and the logic modules (`money`, `dates`,
  `categories`, `messages`, `importer`, `classifier`, `recurring`, `budget`)
  know nothing of the screen, storage or mail.
- `sync`, `view`, `editor`, `settings` and `recurring_form` receive the store
  as `IStore`; only `main` knows the concrete `Store` and `Gmail`.
- Only `view`, `editor`, `settings`, `recurring_form` and `main` touch the
  page, through `dom`.

### Naming and style

- `PascalCase` for types and functions, `camelCase` for variables,
  `m_camelCase` for data members, `UPPER_CASE` for constants, `snake_case` for
  file names, `I` prefix for interfaces. No mutable globals.
- Opening braces on a new line.
- Four spaces, no tabs, lines up to 80 characters when practical.
- Constant on the left in comparisons (`null === value`).
- No `continue`. `const` by default, `let` only when reassigned, never `var`.
- `//` comments only, explaining intent, not syntax.
- Money is an integer number of agorot. Dates are `YYYY-MM-DD` strings.
- Text from mail or storage is data: render it with `textContent`, never
  `innerHTML`.

## Privacy

The repository is pushed to GitHub. It must never contain real bank messages,
card digits, merchant history, amounts or email addresses. Test data is made up.

## Verification

```sh
make test
```

Do not report success unless it passed. State every gap in the handoff.

## Completion checklist

- [ ] Requirements restated, material ambiguities answered.
- [ ] API approved before implementation.
- [ ] Actions stayed within the granted permission.
- [ ] TDD tests cover required behavior and edge cases.
- [ ] Coverage-oriented tests exercise error paths.
- [ ] Held-out tests run independently, or the omission is disclosed.
- [ ] `make test` passes.
- [ ] Review findings resolved or recorded.
- [ ] Handoff lists changed files, commands run, results and limitations.
