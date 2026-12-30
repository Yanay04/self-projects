import test from "node:test";
import assert from "node:assert/strict";

import type { IMailSource } from "../include/i_mail_source.ts";
import type { IStore } from "../include/i_store.ts";
import type { SyncStatus } from "../include/i_sync.ts";
import type {
    Entry, Mail, RecurringExpense, Settings
} from "../include/types.ts";
import { Dates } from "../src/dates.ts";
import { Sync } from "../src/sync.ts";
import {
    MakeExpense, MakeReview, NO_COLON, PayMail, SMS, SmsMail
} from "./samples.ts";

class FakeStore implements IStore
{
    isReady = true;
    entries: Entry[] = [];
    memory: Record<string, string> = {};
    settings: Settings = {};
    recurring: RecurringExpense[] = [];

    // Runs after a save, like an edit made while the import is saving.
    onSaved: (entry: Entry) => void = () => {};
    readonly saves: Entry[] = [];

    Subscribe(): void {}
    async Remove(): Promise<void> {}
    async SaveRecurring(): Promise<void> {}
    async SaveSettings(): Promise<void> {}
    async Remember(): Promise<void> {}

    async Save(entry: Entry): Promise<void>
    {
        this.saves.push(entry);
        this.Replace(entry);
        this.onSaved(entry);
    }

    Replace(entry: Entry): void
    {
        this.entries = [
            ...this.entries.filter((other) => other.id !== entry.id), entry];
    }
}

class FakeSource implements IMailSource
{
    readonly calls: { knownIds: ReadonlySet<string>; since: string }[] = [];
    mails: Mail[] = [];
    error: object | null = null;

    async Load(knownIds: ReadonlySet<string>, since: string): Promise<Mail[]>
    {
        this.calls.push({ knownIds, since });

        if (null !== this.error)
        {
            throw this.error;
        }

        return this.mails;
    }
}

function Setup()
{
    const store = new FakeStore();
    const source = new FakeSource();
    const statuses: SyncStatus[] = [];
    const sync = new Sync(store, async () => source,
        (status) => statuses.push(status));

    return { store, source, statuses, sync };
}

test("new mails are saved and counted", async () =>
{
    const { store, source, statuses, sync } = Setup();

    source.mails = [PayMail("p")];
    await sync.Run();

    assert.equal(store.entries[0]?.id, "mail-p");
    assert.deepEqual(statuses,
        [{ state: "running" }, { state: "done", changed: 1 }]);
});

test("the search starts two weeks before the newest untouched mail",
    async () =>
{
    const { store, source, sync } = Setup();
    const sources = [{ kind: "sms" as const, mailId: "1" }];

    store.entries = [
        MakeExpense({ date: "2030-03-20", sources }),
        MakeExpense({ date: "2030-05-20", sources, edited: true }),
        MakeExpense({ date: "2030-06-20" })
    ];
    await sync.Run();

    assert.equal(source.calls[0]?.since, "2030-03-06");
    assert.deepEqual([...source.calls[0]!.knownIds], ["1"]);
});

test("a remembered category is used only while it is listed", async () =>
{
    const { store, source, sync } = Setup();

    store.memory = { "test bakery ltd": "מאפים" };
    source.mails = [PayMail("p")];
    await sync.Run();
    assert.equal(store.entries[0]?.category, "אחר");

    store.entries = [];
    store.settings = { expense: ["מאפים", "אחר"] };
    await sync.Run();
    assert.equal(store.entries[0]?.category, "מאפים");
});

test("an error that needs the user stops only the automatic runs",
    async () =>
{
    const { source, statuses, sync } = Setup();

    source.error = { code: "needs_reauth", retryable: false };
    await sync.RunAuto();
    await sync.RunAuto();
    assert.equal(source.calls.length, 1);
    assert.deepEqual(statuses.at(-1),
        { state: "failed", code: "needs_reauth" });

    source.error = null;
    await sync.Run();
    await sync.RunAuto();
    assert.equal(source.calls.length, 3);
});

test("a passing error does not stop the automatic runs", async () =>
{
    const { source, sync } = Setup();

    source.error = { code: "timeout", retryable: true };
    await sync.RunAuto();
    await sync.RunAuto();
    assert.equal(source.calls.length, 2);
});

test("runs do not overlap or start before the store is ready", async () =>
{
    const { store, source, sync } = Setup();

    store.isReady = false;
    await sync.Run();
    assert.equal(source.calls.length, 0);

    store.isReady = true;
    await Promise.all([sync.Run(), sync.Run()]);
    assert.equal(source.calls.length, 1);
});

test("no access to mail is reported", async () =>
{
    const statuses: SyncStatus[] = [];

    await new Sync(new FakeStore(), async () => null,
        (status) => statuses.push(status)).Run();
    assert.deepEqual(statuses.at(-1), { state: "unavailable" });
});

// One new purchase, then an SMS that joins an Apple Pay entry of the user.
function SetupJoin()
{
    const setup = Setup();
    const paid = MakeExpense({ id: "mail-old", amount: 1800,
        date: "2030-03-19", method: "credit",
        sources: [{ kind: "applepay", mailId: "old" }] });

    setup.store.entries = [paid];
    setup.source.mails = [PayMail("new", "₪99.00"), SmsMail("sms")];

    return { ...setup, paid };
}

test("an edit made while an import is saving is kept", async () =>
{
    const { store, statuses, sync, paid } = SetupJoin();

    store.onSaved = (entry) =>
    {
        if ("mail-new" === entry.id)
        {
            store.Replace({ ...paid, category: "פנאי", edited: true });
        }
    };
    await sync.Run();

    const joined = store.entries.find((entry) => "mail-old" === entry.id)!;

    assert.equal(joined.category, "פנאי");
    assert.equal(joined.edited, true);
    assert.deepEqual(joined.sources.map(({ mailId }) => mailId),
        ["old", "sms"]);
    assert.equal(store.entries.length, 2);
    assert.deepEqual(statuses.at(-1), { state: "done", changed: 2 });
});

test("a deletion made while an import is saving is kept", async () =>
{
    const { store, sync, paid } = SetupJoin();

    store.onSaved = (entry) =>
    {
        if ("mail-new" === entry.id)
        {
            store.Replace({ ...paid, deleted: true });
        }
    };
    await sync.Run();

    assert.equal(store.entries.find(
        (entry) => "mail-old" === entry.id)?.deleted, true);
    assert.equal(store.entries.length, 2);
});

test("an edit that breaks the match leaves two purchases", async () =>
{
    const { store, sync, paid } = SetupJoin();

    store.onSaved = (entry) =>
    {
        if ("mail-new" === entry.id)
        {
            store.Replace({ ...paid, amount: 2500, edited: true });
        }
    };
    await sync.Run();

    assert.deepEqual(store.entries.map((entry) => [entry.id, entry.amount])
        .sort(), [["mail-new", 9900], ["mail-old", 2500],
        ["mail-sms", 1800]]);
});

test("without edits every change is saved once", async () =>
{
    const { store, sync } = SetupJoin();

    await sync.Run();
    assert.deepEqual(store.saves.map((entry) => entry.id),
        ["mail-new", "mail-old"]);
});

test("an edit during the save of a resolved review keeps both reports",
    async () =>
{
    for (const amount of [1800, 2500])
    {
        const { store, sync } = Setup();
        const other = MakeReview("other", "applepay", NO_COLON);
        const review = { ...MakeReview("sms", "sms", SMS), amount: 1800 };
        const paid = MakeExpense({ id: "mail-old", amount: 1800,
            date: "2030-03-19", method: "credit",
            sources: [{ kind: "applepay", mailId: "old" }] });

        store.entries = [other, paid, review];
        store.onSaved = (entry) =>
        {
            if ("mail-other" === entry.id)
            {
                store.Replace({ ...paid, amount, edited: true });
            }
        };
        await sync.Run();

        const holders = store.entries.filter((entry) => !entry.deleted &&
            entry.sources.some(({ mailId }) => "sms" === mailId));

        assert.deepEqual(holders.map((entry) => [entry.id, entry.amount]),
            [[1800 === amount ? "mail-old" : "mail-sms", 1800]]);
        assert.equal(store.entries.find(
            (entry) => "mail-old" === entry.id)?.amount, amount);
    }
});

test("an edit between two halves of a join does not list it twice",
    async () =>
{
    const { store, sync } = Setup();
    const between = MakeReview("x", "applepay", NO_COLON);

    store.entries = [{ ...MakeReview("a", "sms", SMS), amount: 1800 },
        between, { ...MakeReview("b", "applepay", PayMail("b").body),
            amount: 1800 }];
    store.onSaved = (entry) =>
    {
        if ("mail-a" === entry.id)
        {
            store.Replace({ ...between, edited: true });
        }
    };
    await sync.Run();

    assert.deepEqual(store.entries
        .filter((entry) => !entry.deleted && 1800 === entry.amount)
        .map((entry) => entry.id), ["mail-a"]);
});

test("rules classify new mails and older untouched charges", async () =>
{
    const { store, source, sync } = Setup();

    store.settings = { rules: [{ word: "bakery", category: "מזון" },
        { word: "test", category: "לא ברשימה" }] };
    store.entries = [MakeExpense({ id: "old", merchant: "Old Bakery",
        sources: [{ kind: "applepay", mailId: "0" }] })];
    source.mails = [PayMail("p")];
    await sync.Run();

    assert.deepEqual(store.entries.map((entry) => entry.category),
        ["מזון", "מזון"]);
    assert.equal(store.saves.length, 2);

    await sync.Run();
    assert.equal(store.saves.length, 2);
});

test("a choice made during a run applies to the rest of the run", async () =>
{
    const { store, sync } = Setup();

    store.settings = { rules: [{ word: "shop", category: "מזון" }] };
    store.entries = ["a", "b", "c"].map((id) => MakeExpense({ id,
        merchant: "Demo Shop", sources: [{ kind: "sms", mailId: id }] }));
    store.onSaved = () => { store.memory = { "demo shop": "קניות" }; };
    await sync.Run();

    assert.deepEqual(store.entries.map((entry) => entry.category).sort(),
        ["מזון", "קניות", "קניות"]);
});

test("stored charges are classified when mail is not available", async () =>
{
    const { store, source, statuses, sync } = Setup();

    store.settings = { rules: [{ word: "shop", category: "מזון" }] };
    store.entries = [MakeExpense({
        sources: [{ kind: "sms", mailId: "1" }] })];
    source.error = { code: "needs_reauth" };
    await sync.Run();

    assert.equal(store.entries[0]?.category, "מזון");
    assert.equal(statuses.at(-1)?.state, "failed");
});

test("a due monthly expense is saved once, also without mail", async () =>
{
    const { store, source, sync } = Setup();
    const today = new Date();
    const from = new Date(Date.UTC(today.getFullYear(), today.getMonth(), 1))
        .toISOString().slice(0, 10);

    store.recurring = [{ id: "r", merchant: "Demo club", amount: 1800,
        category: "פנאי", method: "bit", from }];
    source.error = { code: "needs_reauth" };
    await sync.Run();
    await sync.Run();

    assert.deepEqual(store.saves.map((entry) => entry.date), [from]);
});

test("monthly expenses fall due also after mail stopped working", async () =>
{
    const { store, source, sync, statuses } = Setup();

    source.error = { code: "needs_reauth" };
    await sync.Run();

    const shown = statuses.length;

    store.recurring = [{ id: "r", merchant: "Demo club", amount: 1800,
        category: "פנאי", method: "bit",
        from: Dates.Local(Date.now()) }];
    await sync.RunAuto();
    assert.equal(store.saves.length, 1);
    assert.equal(statuses.length, shown);
});
