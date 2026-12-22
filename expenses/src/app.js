"use strict";

// UI and storage. Each record is one document in the viewer's private
// collection; the document "memory" holds the category chosen per merchant.
(function ()
{
    const MONTHS_IN_TREND = 6;
    const LOAD_TIMEOUT_MS = 10000;
    const MEMORY_ID = "memory";
    const FIRST_SYNC_DAYS = 365;
    const SYNC_OVERLAP_DAYS = 14;
    const MS_PER_DAY = 24 * 60 * 60 * 1000;
    const SYNC_ERRORS = {
        needs_reauth: "החיבור ל-Gmail פג. חבר אותו מחדש בהגדרות claude.ai.",
        server_not_connected: "Gmail לא מחובר. חבר אותו בהגדרות claude.ai.",
        approval_required: "צריך לאשר גישה ל-Gmail. לחץ על רענון ואשר.",
        consent_required: "צריך לאשר גישה ל-Gmail. לחץ על רענון ואשר.",
        not_in_manifest: "הגישה ל-Gmail לא אושרה לאפליקציה הזאת."
    };
    const METHOD_NAMES = { cash: "מזומן", bit: "ביט", credit: "אשראי" };

    const Element = (id) => document.getElementById(id);
    const shekels = new Intl.NumberFormat("he-IL",
        { style: "currency", currency: "ILS" });
    const monthName = new Intl.DateTimeFormat("he-IL",
        { month: "long", year: "numeric", timeZone: "UTC" });
    const shortMonth = new Intl.DateTimeFormat("he-IL",
        { month: "short", timeZone: "UTC" });

    const state = {
        records: [], memory: {}, collection: null, month: Today().slice(0, 7),
        view: "summary", editing: null,
        isReady: false, isSyncing: false, twinAccepted: false
    };

    function Today()
    {
        const now = new Date();
        const local = new Date(now.getTime() - now.getTimezoneOffset() * 60000);

        return local.toISOString().slice(0, 10);
    }

    function Money(agorot)
    {
        return shekels.format(agorot / 100);
    }

    function Create(tag, text = "", className = "")
    {
        const element = document.createElement(tag);

        element.textContent = text;
        element.className = className;

        return element;
    }

    function Row(record, title, detail, amount)
    {
        const item = Create("li");
        const button = Create("button", "", "row");
        const label = Create("span");

        button.type = "button";
        label.append(Create("span", title), Create("small", detail));
        button.append(label, Create("bdi", amount));
        button.addEventListener("click", () => OpenEditor(record));
        item.append(button);

        return item;
    }

    function ShowDate(date)
    {
        return date.split("-").reverse().join("/");
    }

    function RenderList(summary)
    {
        const rows = summary.items
            .filter((item) => state.view === item.record.type)
            .map(({ record, amount, part, parts }) =>
            {
                const details = [ShowDate(record.date), record.category,
                    METHOD_NAMES[record.method],
                    1 < parts ? `תשלום ${part} מתוך ${parts}` : ""];

                return Row(record, record.merchant,
                    details.filter(Boolean).join(" · "), Money(amount));
            });
        const empty = "income" === state.view
            ? "אין הכנסות בחודש הזה." : "אין הוצאות בחודש הזה.";

        Element("list").replaceChildren(
            ...(0 < rows.length ? rows : [Create("li", empty, "muted")]));
    }

    function RenderCategories(summary)
    {
        const largest = summary.byCategory[0]?.amount ?? 0;
        const bars = summary.byCategory.map(({ category, amount }) =>
        {
            const bar = Create("div", "", "bar");
            const labels = Create("div");
            const line = Create("i");

            labels.append(Create("span", category),
                Create("bdi", Money(amount)));
            line.style.width = `${100 * amount / largest}%`;
            bar.append(labels, line);

            return bar;
        });

        Element("categories").replaceChildren(...(0 < bars.length
            ? bars : [Create("p", "אין הוצאות בחודש הזה.", "muted")]));
    }

    function RenderTrend()
    {
        const trend = Logic.Trend(state.records, state.month,
            MONTHS_IN_TREND);
        const largest = Math.max(1,
            ...trend.flatMap((point) => [point.income, point.expense]));
        const Label = (month) => shortMonth.format(new Date(`${month}-01`));
        const Detail = (point) =>
            `${monthName.format(new Date(`${point.month}-01`))}: ` +
            `הכנסות ${Money(point.income)}, הוצאות ${Money(point.expense)}`;
        const columns = trend.map((point) =>
        {
            const column = Create("button");
            const income = Create("i");
            const expense = Create("i", "", "out");

            column.type = "button";
            column.title = Detail(point);
            column.setAttribute("aria-label", Detail(point));
            column.setAttribute("aria-pressed", point.month === state.month);
            income.style.height = `${100 * point.income / largest}%`;
            expense.style.height = `${100 * point.expense / largest}%`;
            column.append(income, expense);
            column.addEventListener("click", () => ShowMonth(point.month));

            return column;
        });

        Element("trend").replaceChildren(...columns);
        Element("trend-axis").replaceChildren(
            ...trend.map((point) => Create("span", Label(point.month))));
        Element("trend-detail").textContent = Detail(trend.at(-1));
    }

    function RenderReview()
    {
        const pending = state.records.filter(
            (record) => "review" === record.type && !record.deleted);

        Element("review").hidden = 0 === pending.length;
        Element("review-list").replaceChildren(...pending.map(
            (record) => Row(record, record.text,
                ShowDate(record.date), "")));
    }

    function Render()
    {
        const summary = Logic.MonthSummary(state.records, state.month);
        let verdict = "עוד אין תנועות בחודש הזה.";

        if (0 < summary.items.length)
        {
            verdict = 0 > summary.balance
                ? "ההוצאות גדולות מההכנסות." : "ההכנסות מכסות את ההוצאות.";
        }

        Element("month-title").textContent =
            monthName.format(new Date(`${state.month}-01`));
        Element("balance").textContent = Money(summary.balance);
        Element("income").textContent = Money(summary.income);
        Element("expense").textContent = Money(summary.expense);
        Element("verdict").textContent = verdict;
        Element("view-summary").hidden = "summary" !== state.view;
        Element("view-list").hidden = "summary" === state.view;

        for (const tab of document.querySelectorAll("[data-view]"))
        {
            tab.setAttribute("aria-pressed", tab.dataset.view === state.view);
        }

        RenderCategories(summary);
        RenderTrend();
        RenderList(summary);
        RenderReview();
    }

    function ShowMonth(month)
    {
        state.month = month;
        Render();
    }

    function StepMonth(step)
    {
        const [year, month] = state.month.split("-").map(Number);

        ShowMonth(new Date(Date.UTC(year, month - 1 + step, 1))
            .toISOString().slice(0, 7));
    }

    // Shows the fields that fit the chosen type.
    function SyncFields()
    {
        const isIncome = "income" === Element("type").value;
        const categories = isIncome
            ? Logic.INCOME_CATEGORIES : Logic.EXPENSE_CATEGORIES;
        const current = Element("category").value;

        Element("category").replaceChildren(
            ...categories.map((name) => new Option(name, name)));
        Element("category").value =
            categories.includes(current) ? current : "אחר";
        Element("method-field").hidden = isIncome;
        Element("installments-field").hidden = isIncome;
        // A hidden invalid field would block the form without a message.
        Element("installments").disabled = isIncome;
    }

    function OpenEditor(record)
    {
        // A cached view may be old, and saving from it could undo changes.
        if (state.isReady)
        {
            FillEditor(record);
            Element("editor").showModal();
        }
    }

    function FillEditor(record)
    {
        const isReview = "review" === record?.type;
        let type = "income" === state.view ? "income" : "expense";

        if (record)
        {
            type = isReview ? "expense" : record.type;
        }

        state.editing = record;
        state.twinAccepted = false;
        Element("editor-title").textContent =
            record ? "עריכת תנועה" : "תנועה חדשה";
        Element("original").hidden = !isReview;
        Element("original").textContent = isReview ? record.text : "";
        Element("type").value = type;
        SyncFields();
        Element("amount").value = record?.amount
            ? (record.amount / 100).toFixed(2) : "";
        Element("merchant").value = record?.merchant ?? "";
        Element("date").value = record?.date ?? Today();
        Element("category").value = record?.category ?? "אחר";
        Element("method").value = record?.method ??
            (isReview ? "credit" : "cash");
        Element("installments").value = record?.installments ?? 1;
        Element("save").disabled = false;
        Element("delete").hidden = null === record;
        Element("delete").textContent = "מחק";
        Element("form-error").textContent = "";
    }

    function Store(id, data)
    {
        const document_ = state.collection.doc(id);

        return null === data ? document_.delete() : document_.set(data);
    }

    // Closes the editor only once the change is stored.
    async function StoreFromEditor(id, data)
    {
        const editing = state.editing;
        let isStored = false;

        Element("save").disabled = true;
        Element("form-error").textContent = "שומר…";

        try
        {
            await Store(id, data);
            isStored = true;
        }
        catch (error)
        {
            Element("form-error").textContent =
                `השמירה נכשלה (${error.code ?? "שגיאה"}). נסה שוב.`;
        }

        Element("save").disabled = false;

        // The user may have opened another record in the meantime.
        if (isStored && editing === state.editing)
        {
            Element("editor").close();
        }

        return isStored;
    }

    // The record as stored now: an import may have added a source since the
    // editor was opened.
    function CurrentVersion(record)
    {
        return state.records.find((other) => other.id === record?.id) ??
            record;
    }

    function ReadForm()
    {
        const old = CurrentVersion(state.editing);
        const type = Element("type").value;
        const record = {
            id: old?.id ?? `manual-${Date.now()}-` +
                Math.random().toString(36).slice(2, 8),
            type,
            amount: Logic.ParseAmount(Element("amount").value),
            merchant: Element("merchant").value.trim(),
            date: Element("date").value,
            category: Element("category").value,
            sources: old?.sources ?? [],
            deleted: false,
            edited: true
        };

        if ("expense" === type)
        {
            record.method = Element("method").value;
            record.installments = Math.min(60, Math.max(1,
                Math.floor(Number(Element("installments").value)) || 1));
        }

        return record;
    }

    // A message completed by hand may already be listed from the other report.
    function HasTwin(record)
    {
        return "review" === state.editing?.type && state.records.some(
            (other) => other.id !== record.id && "expense" === other.type &&
                !other.deleted && other.amount === record.amount &&
                MS_PER_DAY >= Math.abs(
                    Date.parse(other.date) - Date.parse(record.date)));
    }

    async function Save(event)
    {
        event.preventDefault();

        const record = ReadForm();
        const oldCategory = state.editing?.category ?? "אחר";

        if (null === record.amount || "" === record.merchant)
        {
            Element("form-error").textContent =
                "צריך סכום חיובי (עד שתי ספרות אחרי הנקודה) ותיאור.";
        }
        else if (HasTwin(record) && !state.twinAccepted)
        {
            state.twinAccepted = true;
            Element("form-error").textContent = "כבר יש הוצאה באותו סכום " +
                "ובאותם ימים. אם זו אותה קנייה, מחק את ההודעה. אם לא, " +
                "לחץ שוב על שמור.";
        }
        else if (await StoreFromEditor(record.id, record) &&
            "expense" === record.type && oldCategory !== record.category)
        {
            await RememberCategory(record);
        }
    }

    async function RememberCategory(record)
    {
        const key = Logic.MerchantKey(record.merchant);

        state.memory = { ...state.memory, [key]: record.category };

        try
        {
            await Store(MEMORY_ID, { map: state.memory });
        }
        catch
        {
            Fail("התנועה נשמרה, אבל הקטגוריה לא תיזכר לעסק הזה.");
        }
    }

    // A record that came from mail is only marked, so it is not re-imported.
    async function Remove()
    {
        const record = CurrentVersion(state.editing);
        const button = Element("delete");

        // The first press only asks; the second one deletes.
        if ("מחק" === button.textContent)
        {
            button.textContent = "לחץ שוב למחיקה";
        }
        else
        {
            await StoreFromEditor(record.id, 0 < record.sources.length
                ? { ...record, deleted: true } : null);
        }
    }

    // Reads a little further back than the newest imported mail.
    function SyncStart()
    {
        const dates = state.records
            .filter((record) => 0 < record.sources.length && !record.edited)
            .map((record) => record.date).sort();
        const from = 0 < dates.length
            ? Date.parse(dates.at(-1)) - SYNC_OVERLAP_DAYS * MS_PER_DAY
            : Date.now() - FIRST_SYNC_DAYS * MS_PER_DAY;

        return new Date(from).toISOString().slice(0, 10);
    }

    async function ImportFromMail()
    {
        const mcp = await window.claude?.use("mcp");
        let message = "הקליטה מ-Gmail לא זמינה כאן.";

        if (mcp)
        {
            const knownIds = new Set(state.records.flatMap(
                (record) => record.sources.map((source) => source.mailId)));
            const mails = await Mail.LoadMails(mcp, knownIds, SyncStart());
            const changed = Logic.ImportMails(state.records, mails,
                state.memory);

            for (const record of changed)
            {
                await Store(record.id, record);
            }

            message = 0 < changed.length
                ? `נקלטו ${changed.length} עסקאות מהמייל.`
                : "אין עסקאות חדשות במייל.";
        }

        return message;
    }

    async function Sync()
    {
        if (state.isReady && !state.isSyncing)
        {
            state.isSyncing = true;
            Element("sync").disabled = true;
            Element("sync-status").textContent = "בודק מיילים…";

            try
            {
                Element("sync-status").textContent = await ImportFromMail();
            }
            catch (error)
            {
                Element("sync-status").textContent =
                    SYNC_ERRORS[error.code] ??
                    `הקליטה נכשלה (${error.code ?? "שגיאה"}). נסה שוב.`;
            }

            state.isSyncing = false;
            Element("sync").disabled = false;
        }
    }

    function Fail(message)
    {
        Element("status").hidden = false;
        Element("status").textContent = message;
    }

    async function Connect()
    {
        const db = await window.claude?.use("db");
        const user = await window.claude?.use("user");
        const userId = await user?.id();

        if (!db || !userId)
        {
            Fail("אין גישה לאחסון. פתח את האפליקציה מ-claude.ai כשאתה מחובר.");
        }
        else
        {
            const timer = setTimeout(
                () => Fail("הנתונים עוד לא נטענו. בדוק את החיבור."),
                LOAD_TIMEOUT_MS);

            state.collection = db.collection(`data/users/${userId}`);
            state.collection.onSnapshot((snapshot) =>
            {
                const documents = snapshot.docs.map(
                    (entry) => ({ id: entry.id, data: entry.data() }));

                state.memory = documents.find(
                    (entry) => MEMORY_ID === entry.id)?.data.map ?? {};
                state.records = documents
                    .filter((entry) => MEMORY_ID !== entry.id)
                    .map((entry) => entry.data);

                // A cached view may be partial: allow edits only once the
                // store has answered.
                const isFirst = !state.isReady &&
                    !snapshot.metadata.fromCache;

                if (isFirst)
                {
                    state.isReady = true;
                    clearTimeout(timer);
                    Element("status").hidden = true;
                    Element("add").disabled = false;
                }

                Render();

                if (isFirst)
                {
                    Sync();
                }
            }, (error) =>
            {
                clearTimeout(timer);
                state.isReady = false;
                Element("add").disabled = true;
                Element("sync").disabled = true;
                Fail(`טעינת הנתונים נכשלה (${error.code}).`);
            });
        }
    }

    Element("prev").addEventListener("click", () => StepMonth(-1));
    Element("next").addEventListener("click", () => StepMonth(1));
    Element("add").addEventListener("click", () => OpenEditor(null));
    Element("sync").addEventListener("click", Sync);
    Element("cancel").addEventListener("click",
        () => Element("editor").close());
    Element("delete").addEventListener("click", Remove);
    Element("type").addEventListener("change", SyncFields);
    Element("form").addEventListener("submit", Save);

    for (const tab of document.querySelectorAll("[data-view]"))
    {
        tab.addEventListener("click", () =>
        {
            state.view = tab.dataset.view;
            Render();
        });
    }

    Render();
    Connect();
}());
