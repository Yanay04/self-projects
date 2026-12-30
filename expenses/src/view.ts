// Draws the main screen from the store. Text from mail or storage is only
// ever set as text, never as markup.

import type { Summary, TrendPoint } from "../include/i_budget.ts";
import type { IStore } from "../include/i_store.ts";
import type { SyncStatus } from "../include/i_sync.ts";
import type {
    Agorot, DateText, Entry, Method, MonthText, RecurringExpense
} from "../include/types.ts";
import { Budget } from "./budget.ts";
import { Dates } from "./dates.ts";
import { Recurring } from "./recurring.ts";
import { Create, Find, OnClick, SetHidden, SetText } from "./dom.ts";

type Tab = "summary" | "expense" | "income";

const MONTHS_IN_TREND = 6;
const METHOD_NAMES: Record<Method, string> = {
    cash: "מזומן", bit: "ביט", credit: "אשראי", transfer: "העברה בנקאית"
};
const SYNC_ERRORS: Readonly<Record<string, string>> = {
    needs_reauth: "החיבור ל-Gmail פג. חבר אותו מחדש בהגדרות claude.ai.",
    server_not_connected: "Gmail לא מחובר. חבר אותו בהגדרות claude.ai.",
    approval_required: "צריך לאשר גישה ל-Gmail. לחץ על רענון ואשר.",
    consent_required: "צריך לאשר גישה ל-Gmail. לחץ על רענון ואשר.",
    timeout: "Gmail לא ענה בזמן. הבדיקה הבאה תנסה שוב.",
    not_in_manifest: "הגישה ל-Gmail לא אושרה לאפליקציה הזאת."
};

const shekels = new Intl.NumberFormat("he-IL",
    { style: "currency", currency: "ILS" });
const monthName = DateFormat({ month: "long", year: "numeric" });
const shortMonth = DateFormat({ month: "short" });
const dayAndMonth = DateFormat({ day: "numeric", month: "long" });
const weekday = DateFormat(
    { weekday: "long", day: "numeric", month: "long" });

function DateFormat(
    options: Intl.DateTimeFormatOptions): (date: string) => string
{
    const format = new Intl.DateTimeFormat("he-IL",
        { ...options, timeZone: "UTC" });

    return (date) => format.format(new Date(date));
}

function Money(agorot: number): string
{
    return shekels.format(agorot / 100);
}

function Verdict({ income, expense, balance }: Summary): string
{
    let verdict = "עוד אין תנועות בתקופה הזאת.";

    if (0 > balance)
    {
        verdict = 0 === income ? "עוד לא נרשמו הכנסות בתקופה הזאת."
            : "ההוצאות גדולות מההכנסות.";
    }
    else if (0 < income)
    {
        verdict = `הוצאת ${Math.round(100 * expense / income)}% מההכנסות.`;
    }

    return verdict;
}

function CategoryBar(category: string, amount: Agorot, total: Agorot,
    largest: Agorot): HTMLElement
{
    const bar = Create("div", "", "bar");
    const labels = Create("div");
    const line = Create("i");

    labels.append(Create("span", category),
        Create("small", `${Math.round(100 * amount / total)}%`),
        Create("bdi", Money(amount)));
    line.style.width = `${100 * amount / largest}%`;
    bar.append(labels, line);

    return bar;
}

export class View
{
    private readonly m_store: IStore;
    private readonly m_onOpen: (entry: Entry) => void;
    private readonly m_onOpenRecurring: (expense: RecurringExpense) => void;
    private m_tab: Tab = "summary";
    // The month shown; null follows today.
    private m_month: MonthText | null = null;

    // The callbacks run when the user taps an entry or a monthly expense.
    constructor(store: IStore, onOpen: (entry: Entry) => void,
        onOpenRecurring: (expense: RecurringExpense) => void)
    {
        this.m_store = store;
        this.m_onOpen = onOpen;
        this.m_onOpenRecurring = onOpenRecurring;

        OnClick("prev", () => this.StepMonth(-1));
        OnClick("next", () => this.StepMonth(1));

        for (const button of this.TabButtons())
        {
            button.addEventListener("click", () =>
            {
                this.m_tab = button.dataset["view"] as Tab;
                this.Render();
            });
        }

        store.Subscribe(() => this.Render());
        this.Render();
    }

    get tab(): Tab
    {
        return this.m_tab;
    }

    ShowMonth(month: MonthText | null): void
    {
        this.m_month = month;
        this.Render();
    }

    // Null hides the message.
    ShowProblem(message: string | null): void
    {
        SetHidden("status", null === message);
        SetText("status", message ?? "");
    }

    ShowSync(status: SyncStatus): void
    {
        const time = new Date().toLocaleTimeString("he-IL",
            { hour: "2-digit", minute: "2-digit" });

        Find("sync", HTMLButtonElement).disabled = "running" === status.state;

        switch (status.state)
        {
            case "done":
                SetText("sync-status", 0 < status.changed
                    ? `${time}: עודכנו ${status.changed} עסקאות.`
                    : `נבדק ב-${time}. אין חדש.`);
                break;

            case "unavailable":
                SetText("sync-status", "הקליטה מ-Gmail לא זמינה כאן.");
                break;

            case "failed":
                SetText("sync-status", SYNC_ERRORS[status.code ?? ""] ??
                    `הקליטה נכשלה (${status.code ?? "שגיאה"}). נסה שוב.`);
                break;

            case "running":
                break;
        }
    }

    private get startDay(): number
    {
        return this.m_store.settings.startDay ?? 1;
    }

    private get month(): MonthText
    {
        return this.m_month ??
            Dates.PeriodOf(Dates.Local(Date.now()), this.startDay);
    }

    private TabButtons(): NodeListOf<HTMLButtonElement>
    {
        return document.querySelectorAll<HTMLButtonElement>("[data-view]");
    }

    private StepMonth(step: number): void
    {
        this.ShowMonth(Dates.AddMonths(this.month, step));
    }

    private Render(): void
    {
        const summary = Budget.MonthSummary(this.m_store.entries, this.month,
            this.startDay);

        this.RenderBalance(summary);
        this.RenderTabs();
        this.RenderCategories(summary);
        this.RenderTrend();
        this.RenderList(summary);
        this.RenderRecurring();
        this.RenderReviews();
    }

    private RenderBalance(summary: Summary): void
    {
        const { income, expense, balance } = summary;
        const used = 0 === income ? 0 : 100 * expense / income;

        SetText("month-title", this.PeriodName(this.month));
        SetText("balance", Money(balance));
        SetText("income", Money(income));
        SetText("expense", Money(expense));
        SetText("verdict", Verdict(summary));
        SetHidden("meter", 0 === income);
        Find("meter-fill", HTMLElement).style.width =
            `${Math.min(100, used)}%`;
    }

    private RenderTabs(): void
    {
        SetHidden("view-summary", "summary" !== this.m_tab);
        SetHidden("view-list", "summary" === this.m_tab);
        Find("view-list", HTMLElement).className = this.m_tab;

        for (const button of this.TabButtons())
        {
            button.setAttribute("aria-pressed",
                String(button.dataset["view"] === this.m_tab));
        }
    }

    private RenderCategories({ byCategory, expense }: Summary): void
    {
        const largest = byCategory[0]?.amount ?? 0;
        const bars = byCategory.map(({ category, amount }) =>
            CategoryBar(category, amount, expense, largest));

        Find("categories", HTMLElement).replaceChildren(...(0 < bars.length
            ? bars
            : [Create("p", "עוד לא נרשמו הוצאות בתקופה הזאת.", "empty")]));
    }

    private RenderTrend(): void
    {
        const trend = Budget.Trend(this.m_store.entries, this.month,
            MONTHS_IN_TREND, this.startDay);
        const largest = Math.max(1,
            ...trend.flatMap((point) => [point.income, point.expense]));

        Find("trend", HTMLElement).replaceChildren(
            ...trend.map((point) => this.TrendColumn(point, largest)));
        Find("trend-axis", HTMLElement).replaceChildren(...trend.map(
            (point) => Create("span", this.ShortName(point.month))));
        SetText("trend-detail", this.TrendDetail(trend.at(-1)!));
    }

    private TrendColumn(point: TrendPoint, largest: Agorot): HTMLElement
    {
        const column = Create("button");
        const income = Create("i");
        const expense = Create("i", "", "out");

        column.type = "button";
        column.title = this.TrendDetail(point);
        column.setAttribute("aria-label", column.title);
        column.setAttribute("aria-pressed",
            String(point.month === this.month));
        income.style.height = `${100 * point.income / largest}%`;
        expense.style.height = `${100 * point.expense / largest}%`;
        column.append(income, expense);
        column.addEventListener("click", () => this.ShowMonth(point.month));

        return column;
    }

    private TrendDetail({ month, income, expense }: TrendPoint): string
    {
        return `${this.PeriodName(month)}: ` +
            `הכנסות ${Money(income)}, הוצאות ${Money(expense)}`;
    }

    private RenderList(summary: Summary): void
    {
        const rows: HTMLElement[] = [];
        let lastDay = "";

        for (const { entry, amount, part, parts } of summary.items
            .filter((item) => this.m_tab === item.entry.type))
        {
            const day = this.DayName(entry.date);
            const details = [entry.category,
                "expense" === entry.type ? METHOD_NAMES[entry.method] : "",
                undefined === entry.recurring ? "" : "קבועה",
                1 < parts ? `תשלום ${part} מתוך ${parts}` : ""];

            if (lastDay !== day)
            {
                rows.push(Create("li", day, "day"));
                lastDay = day;
            }

            rows.push(this.Row(entry.merchant,
                details.filter(Boolean).join(" · "), Money(amount),
                () => this.m_onOpen(entry)));
        }

        const empty = "income" === this.m_tab
            ? "עוד לא נרשמו הכנסות בתקופה הזאת."
            : "עוד לא נרשמו הוצאות בתקופה הזאת.";

        Find("list", HTMLElement).replaceChildren(
            ...(0 < rows.length ? rows : [Create("li", empty, "empty")]));
    }

    private RenderRecurring(): void
    {
        const today = Dates.Local(Date.now());
        const rows = this.m_store.recurring.map((expense) =>
        {
            const next = Recurring.Next(expense, today);
            const detail = null === next
                ? "הסתיימה" : `החיוב הבא: ${dayAndMonth(next)}`;

            return this.Row(expense.merchant, detail, Money(expense.amount),
                () => this.m_onOpenRecurring(expense));
        });

        SetHidden("view-recurring", "expense" !== this.m_tab);
        Find("recurring-list", HTMLElement).replaceChildren(...rows);
    }

    private RenderReviews(): void
    {
        const rows = this.m_store.entries
            .filter((entry) => "review" === entry.type)
            .filter((entry) => !entry.deleted)
            .map((entry) => this.Row(entry.text,
                entry.date.split("-").reverse().join("/"),
                undefined === entry.amount ? "" : Money(entry.amount),
                () => this.m_onOpen(entry)));

        SetHidden("review", 0 === rows.length);
        Find("review-list", HTMLElement).replaceChildren(...rows);
    }

    private Row(title: string, detail: string, amount: string,
        onOpen: () => void): HTMLElement
    {
        const item = Create("li");
        const button = Create("button", "", "row");
        const badge = Create("i", [...title.trim()][0] ?? "", "badge");
        const label = Create("span");

        button.type = "button";
        badge.setAttribute("aria-hidden", "true");
        label.append(Create("span", title), Create("small", detail));
        button.append(badge, label, Create("bdi", amount));
        button.addEventListener("click", onOpen);
        item.append(button);

        return item;
    }

    private PeriodName(month: MonthText): string
    {
        const { from, to } = Dates.PeriodRange(month, this.startDay);

        return 1 === this.startDay
            ? monthName(from) : `${dayAndMonth(from)} – ${dayAndMonth(to)}`;
    }

    private ShortName(month: MonthText): string
    {
        return 1 === this.startDay ? shortMonth(`${month}-01`)
            : `${this.startDay}/${Number(month.slice(5))}`;
    }

    private DayName(date: DateText): string
    {
        const { from } = Dates.PeriodRange(this.month, this.startDay);
        const age = Dates.DaysBetween(date, Dates.Local(Date.now()));
        let name = weekday(date);

        if (from > date)
        {
            name = "תשלומים מקניות קודמות";
        }
        else if (0 === age)
        {
            name = "היום";
        }
        else if (1 === age)
        {
            name = "אתמול";
        }

        return name;
    }
}
