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

test("connector errors reach the caller", async () =>
{
    const gmail: Connectors = { callTool: async () =>
    {
        throw { code: "needs_reauth" };
    } };

    await assert.rejects(new Gmail(gmail).Load(new Set(), "2030-03-01"),
        { code: "needs_reauth" });
});
