"use strict";

// Reads the "[EXP]" mails through the viewer's Gmail connector.
// The contract is in API.md. Exposes a single browser global, `Mail`.
(function ()
{
    const SERVER = "Gmail";
    const PAGE_SIZE = 50;
    const SUBJECT = /^\s*\[exp\]/i;

    // Bank texts are private: do not leave copies in the call cache.
    const OPTIONS = { cache: false };

    function LocalDate(timestamp)
    {
        const date = new Date(timestamp);
        const Pad = (value) => String(value).padStart(2, "0");

        return `${date.getFullYear()}-${Pad(date.getMonth() + 1)}-` +
            Pad(date.getDate());
    }

    async function FindThreads(mcp, sinceDate)
    {
        const query = "from:me to:me subject:exp after:" +
            sinceDate.replaceAll("-", "/");
        const threads = [];
        let pageToken = "";

        do
        {
            const input = { query, pageSize: PAGE_SIZE };

            if ("" !== pageToken)
            {
                input.pageToken = pageToken;
            }

            const { payload } = await mcp.callTool(SERVER, "search_threads",
                input, OPTIONS);

            threads.push(...(payload?.threads ?? []));
            pageToken = payload?.nextPageToken ?? "";
        }
        while ("" !== pageToken);

        return threads;
    }

    // A search result lists only some of a long thread's messages.
    function NeedsReading(thread, knownIds)
    {
        const messages = thread.messages ?? [];
        const isPartial = messages.length !== thread.messageCount;

        return isPartial || messages.some((message) =>
            SUBJECT.test(message.subject ?? "") && !knownIds.has(message.id));
    }

    async function LoadMails(mcp, knownIds, sinceDate)
    {
        const threads = await FindThreads(mcp, sinceDate);
        const mails = [];

        for (const thread of threads)
        {
            if (NeedsReading(thread, knownIds))
            {
                const { payload } = await mcp.callTool(SERVER, "get_thread",
                    { threadId: thread.id, messageFormat: "PLAIN_TEXT" },
                    OPTIONS);

                // Only mail that this account really sent is trusted.
                mails.push(...(payload?.messages ?? []).filter((message) =>
                    SUBJECT.test(message.subject ?? "") &&
                    !knownIds.has(message.id) &&
                    (message.labelIds ?? []).includes("SENT")));
            }
        }

        return mails
            .sort((a, b) => Date.parse(a.date) - Date.parse(b.date))
            .map((message) => ({
                id: message.id,
                subject: message.subject,
                body: message.plaintextBody ?? "",
                date: LocalDate(message.date)
            }));
    }

    const api = { LocalDate, LoadMails };

    if ("undefined" === typeof module)
    {
        globalThis.Mail = api;
    }
    else
    {
        module.exports = api;
    }
}());
