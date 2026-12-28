import test from "node:test";
import assert from "node:assert/strict";

import type { IMailSource } from "../include/i_mail_source.ts";
import type { IStore } from "../include/i_store.ts";
import type { SyncStatus } from "../include/i_sync.ts";
import type { Entry, Mail, Settings } from "../include/types.ts";
import { Sync } from "../src/sync.ts";
import { MakeExpense, PayMail } from "./samples.ts";

class FakeStore implements IStore
{
    isReady = true;
    entries: Entry[] = [];
    memory: Record<string, string> = {};
    settings: Settings = {};

    Subscribe(): void {}
    async Remove(): Promise<void> {}
    async SaveSettings(): Promise<void> {}
    async Remember(): Promise<void> {}

    async Save(entry: Entry): Promise<void>
    {
        this.entries = [...this.entries, entry];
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
