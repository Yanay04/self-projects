import test from "node:test";
import assert from "node:assert/strict";

import type {
    Collection, PlatformError, Snapshot
} from "../include/platform.ts";
import { Store } from "../src/store.ts";
import { MakeExpense } from "./samples.ts";

class FakeCollection implements Collection
{
    readonly documents = new Map<string, unknown>();
    onData: (snapshot: Snapshot) => void = () => {};
    onError: (error: PlatformError) => void = () => {};

    doc(id: string)
    {
        return {
            set: async (data: object) => { this.documents.set(id, data); },
            delete: async () => { this.documents.delete(id); }
        };
    }

    onSnapshot(onData: (snapshot: Snapshot) => void,
        onError: (error: PlatformError) => void): void
    {
        this.onData = onData;
        this.onError = onError;
    }

    Send(fromCache = false): void
    {
        this.onData({
            docs: [...this.documents].map(([id, data]) =>
                ({ id, data: () => data })),
            metadata: { fromCache }
        });
    }
}

function Connected()
{
    const collection = new FakeCollection();
    const store = new Store();
    const errors: PlatformError[] = [];

    store.Connect(collection, (error) => errors.push(error));

    return { collection, store, errors };
}

test("a snapshot is split into entries, memory and settings", () =>
{
    const { collection, store } = Connected();
    let changes = 0;

    store.Subscribe(() => { ++changes; });
    collection.documents.set("e1", MakeExpense());
    collection.documents.set("memory", { map: { shop: "מזון" } });
    collection.documents.set("settings", { startDay: 10 });
    collection.Send();

    assert.equal(changes, 1);
    assert.deepEqual(store.entries, [MakeExpense()]);
    assert.deepEqual(store.memory, { shop: "מזון" });
    assert.equal(store.settings.startDay, 10);
});

test("cached data is shown but is not ready, and an error ends ready", () =>
{
    const { collection, store, errors } = Connected();

    collection.Send(true);
    assert.equal(store.isReady, false);
    collection.Send();
    assert.equal(store.isReady, true);
    collection.onError({ code: "gone" });
    assert.equal(store.isReady, false);
    assert.deepEqual(errors, [{ code: "gone" }]);
});

test("Remove marks an entry from mail and erases a manual one", async () =>
{
    const { collection, store } = Connected();
    const mailed = MakeExpense({ id: "m",
        sources: [{ kind: "sms", mailId: "1" }] });

    await store.Save(MakeExpense());
    await store.Save(mailed);
    await store.Remove(MakeExpense());
    await store.Remove(mailed);

    assert.deepEqual([...collection.documents],
        [["m", { ...mailed, deleted: true }]]);
});

test("Remember adds to what is already remembered", async () =>
{
    const { collection, store } = Connected();

    collection.documents.set("memory", { map: { a: "מזון" } });
    collection.Send();
    await store.Remember("b", "פנאי");

    assert.deepEqual(collection.documents.get("memory"),
        { map: { a: "מזון", b: "פנאי" } });
});

test("writing before connecting is an error", async () =>
{
    await assert.rejects(new Store().Save(MakeExpense()));
});

test("monthly expenses are kept apart, and their entries are only marked",
    async () =>
{
    const { collection, store } = Connected();
    const monthly = { id: "r", merchant: "Demo", amount: 100,
        category: "אחר", method: "bit" as const, from: "2030-01-19" };
    const entry = MakeExpense({ recurring: "r/2030-01" });

    await store.SaveRecurring([monthly]);
    await store.Save(entry);
    collection.Send();
    assert.deepEqual(store.recurring, [monthly]);
    assert.deepEqual(store.entries, [entry]);

    await store.Remove(entry);
    assert.deepEqual(collection.documents.get("e1"),
        { ...entry, deleted: true });
});
