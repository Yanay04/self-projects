// With a made-up Gmail connector.

import test from "node:test";
import assert from "node:assert/strict";

import type { Connectors } from "../include/platform.ts";
import { Gmail } from "../src/gmail.ts";

function Message(id: string, overrides: object = {})
{
    return { id, subject: "[EXP] sms", date: "2030-03-19T10:00:00Z",
        labelIds: ["SENT", "INBOX"], plaintextBody: `body ${id}`,
        ...overrides };
}

function FakeGmail(pages: object[],
    threads: Record<string, object[]>)
{
    const calls: { server: string; tool: string; input: any }[] = [];

    return {
        calls,
        async callTool(server: string, tool: string, input: any)
        {
            calls.push({ server, tool, input });

            return { payload: "get_thread" === tool
                ? { messages: threads[input.threadId] }
                : pages[Number(input.pageToken ?? 0)] };
        }
    };
}

function Thread(id: string, messages: object[], messageCount = messages.length)
{
    return { id, messages, messageCount };
}

test("an empty search gives no mails", async () =>
{
    const gmail = FakeGmail([{}], {});

    assert.deepEqual(await new Gmail(gmail).Load(new Set(), "2030-03-01"),
        []);
    assert.match(gmail.calls[0]!.input.query, /after:2030\/03\/01/);
});

test("all pages are read and mails come oldest first", async () =>
{
    const late = Message("a", { date: "2030-03-20T10:00:00Z" });
    const early = Message("b");
    const gmail = FakeGmail([
        { threads: [Thread("t1", [late])], nextPageToken: "1" },
        { threads: [Thread("t2", [early])] }
    ], { t1: [late], t2: [early] });
    const mails = await new Gmail(gmail).Load(new Set(), "2030-03-01");

    assert.deepEqual(mails.map((mail) => mail.id), ["b", "a"]);
    assert.deepEqual(mails[0], { id: "b", subject: "[EXP] sms",
        body: "body b", date: "2030-03-19" });
});

test("known threads are not read again", async () =>
{
    const gmail = FakeGmail([{ threads: [Thread("t", [Message("a")])] }], {});

    assert.deepEqual(
        await new Gmail(gmail).Load(new Set(["a"]), "2030-03-01"), []);
    assert.equal(gmail.calls.length, 1);
});

test("a thread longer than its listing is read in full", async () =>
{
    const gmail = FakeGmail(
        [{ threads: [Thread("t", [Message("a")], 2)] }],
        { t: [Message("a"), Message("b")] });
    const mails = await new Gmail(gmail).Load(new Set(["a"]), "2030-03-01");

    assert.deepEqual(mails.map((mail) => mail.id), ["b"]);
});

test("mail that was not sent by this account is ignored", async () =>
{
    const foreign = Message("x", { labelIds: ["INBOX"] });
    const other = Message("y", { subject: "exp report" });
    const gmail = FakeGmail([{ threads: [Thread("t", [foreign, other])] }],
        { t: [foreign, other] });

    assert.deepEqual(await new Gmail(gmail).Load(new Set(), "2030-03-01"),
        []);
});

// Threads whose reads end only when the test says so.
function SlowGmail(count: number)
{
    const ids = Array.from({ length: count }, (_, i) => `t${i}`);
    const threads = ids.map((id) => Thread(id, [Message(id)]));
    const state = { active: 0, most: 0, reads: 0, failOn: "" };

    return {
        state,
        async callTool(_server: string, tool: string, input: any)
        {
            if ("search_threads" === tool)
            {
                return { payload: { threads } };
            }

            state.reads += 1;
            state.active += 1;
            state.most = Math.max(state.most, state.active);
            await new Promise((resolve) => setTimeout(resolve,
                "t0" === input.threadId ? 20 : 2));
            state.active -= 1;

            if (state.failOn === input.threadId)
            {
                throw { code: "rate_limited", retryable: true };
            }

            return { payload: { messages: [Message(input.threadId)] } };
        }
    };
}

test("threads are read a few at a time, all of them, in order", async () =>
{
    const gmail = SlowGmail(23);
    const mails = await new Gmail(gmail).Load(new Set(), "2030-03-01");

    assert.equal(gmail.state.most, 5);
    assert.equal(gmail.state.reads, 23);
    assert.deepEqual(mails.map((mail) => mail.id),
        Array.from({ length: 23 }, (_, i) => `t${i}`));
});

test("a failed read stops the reads that did not start", async () =>
{
    const gmail = SlowGmail(23);

    gmail.state.failOn = "t1";
    await assert.rejects(new Gmail(gmail).Load(new Set(), "2030-03-01"),
        { code: "rate_limited" });
    await new Promise((resolve) => setTimeout(resolve, 50));
    assert.ok(10 > gmail.state.reads);
});

test("a call that is never answered ends as a passing error", async () =>
{
    // The platform rejects with "cancelled" when the signal fires.
    const gmail: Connectors = {
        callTool: (_server, _tool, _input, { signal }) =>
            new Promise((_, reject) =>
            {
                const keepAlive = setTimeout(() => {}, 1000);

                signal?.addEventListener("abort", () =>
                {
                    clearTimeout(keepAlive);
                    reject({ code: "cancelled" });
                });
            })
    };

    await assert.rejects(new Gmail(gmail, 10).Load(new Set(), "2030-03-01"),
        { code: "timeout", retryable: true });
});

test("connector errors reach the caller", async () =>
{
    const gmail: Connectors = { callTool: async () =>
    {
        throw { code: "needs_reauth" };
    } };

    await assert.rejects(new Gmail(gmail).Load(new Set(), "2030-03-01"),
        { code: "needs_reauth" });
});
