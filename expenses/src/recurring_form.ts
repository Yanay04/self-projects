// The form that adds, edits and stops a monthly expense.

import type { IStore } from "../include/i_store.ts";
import type {
    Agorot, Method, RecurringExpense
} from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Dates } from "./dates.ts";
import { Find, OnClick, SaveError, SetText } from "./dom.ts";
import { NewId } from "./ids.ts";
import { Money } from "./money.ts";

const MAX_MONTHS_BACK = 12;
const STOP = "הפסק";
const CONFIRM_STOP = "לחץ שוב להפסקה";

export class RecurringForm
{
    private readonly m_store: IStore;
    private readonly m_onSaved: () => void;
    private readonly m_dialog = Find("recurring", HTMLDialogElement);
    private readonly m_amount = Find("recurring-amount", HTMLInputElement);
    private readonly m_merchant =
        Find("recurring-merchant", HTMLInputElement);
    private readonly m_category =
        Find("recurring-category", HTMLSelectElement);
    private readonly m_method = Find("recurring-method", HTMLSelectElement);
    private readonly m_from = Find("recurring-from", HTMLInputElement);
    private readonly m_until = Find("recurring-until", HTMLInputElement);
    private readonly m_save = Find("recurring-save", HTMLButtonElement);
    private readonly m_stop = Find("recurring-stop", HTMLButtonElement);
    private m_editing: RecurringExpense | null = null;
    // Counts openings, so a slow save does not touch a form opened after it.
    private m_opening = 0;

    constructor(store: IStore, onSaved: () => void)
    {
        this.m_store = store;
        this.m_onSaved = onSaved;

        OnClick("recurring-cancel", () => this.m_dialog.close());
        OnClick("recurring-stop", () => void this.Stop());
        Find("recurring-form", HTMLFormElement).addEventListener("submit",
            (event) =>
            {
                event.preventDefault();
                void this.Save();
            });
    }

    // Null opens an empty form.
    Open(expense: RecurringExpense | null): void
    {
        // A cached view may be old, and saving from it could undo changes.
        if (this.m_store.isReady)
        {
            this.Fill(expense);
            this.m_dialog.showModal();
        }
    }

    private Fill(expense: RecurringExpense | null): void
    {
        const listed = Categories.Listed(this.m_store.settings, "expense");
        const own = expense?.category ?? Categories.DEFAULT;
        const names = listed.includes(own) ? listed : [own, ...listed];

        this.m_opening += 1;
        this.m_editing = expense;
        SetText("recurring-title",
            null === expense ? "הוצאה קבועה חדשה" : "עריכת הוצאה קבועה");
        this.m_category.replaceChildren(
            ...names.map((name) => new Option(name, name)));
        this.m_category.value = own;
        this.m_amount.value = null === expense
            ? "" : (expense.amount / 100).toFixed(2);
        this.m_merchant.value = expense?.merchant ?? "";
        this.m_method.value = expense?.method ?? "credit";
        this.m_from.value = expense?.from ?? Dates.Local(Date.now());
        this.m_until.value = expense?.until ?? "";
        this.m_save.disabled = false;
        this.m_stop.hidden = null === expense;
        this.m_stop.textContent = STOP;
        SetText("recurring-error", "");
    }

    private Problem(amount: Agorot | null): string | null
    {
        const oldest = Dates.AddMonths(
            Dates.Local(Date.now()).slice(0, 7), -MAX_MONTHS_BACK);
        const from = this.m_from.value;
        const until = this.m_until.value;
        let problem: string | null = null;

        if (null === amount || "" === this.m_merchant.value.trim())
        {
            problem = "צריך סכום חיובי (עד שתי ספרות אחרי הנקודה) ותיאור.";
        }
        else if (!Dates.IsReal(from) || ("" !== until && !Dates.IsReal(until)))
        {
            problem = "התאריך לא תקין.";
        }
        else if ("" !== until && from > until)
        {
            problem = "תאריך הסיום מוקדם מהחיוב הראשון.";
        }
        else if (from !== this.m_editing?.from && oldest > from)
        {
            problem = "החיוב הראשון יכול להיות עד שנה אחורה.";
        }

        return problem;
    }

    private async Save(): Promise<void>
    {
        const amount = Money.Parse(this.m_amount.value);
        const problem = this.Problem(amount);

        if (null !== problem)
        {
            SetText("recurring-error", problem);
        }
        else
        {
            const until = this.m_until.value;

            await this.Store({
                id: this.m_editing?.id ?? NewId(),
                merchant: this.m_merchant.value.trim(),
                amount: amount!,
                category: this.m_category.value,
                method: this.m_method.value as Method,
                from: this.m_from.value,
                ...("" === until ? {} : { until })
            });
        }
    }

    // The first press only asks; the second one stops the expense.
    private async Stop(): Promise<void>
    {
        if (STOP === this.m_stop.textContent)
        {
            this.m_stop.textContent = CONFIRM_STOP;
        }
        else
        {
            await this.Store(null);
        }
    }

    // Replaces the edited expense; null removes it.
    private async Store(expense: RecurringExpense | null): Promise<void>
    {
        const opening = this.m_opening;
        const id = this.m_editing?.id;
        const { recurring } = this.m_store;
        const others = recurring.filter((other) => id !== other.id);

        this.m_save.disabled = true;

        try
        {
            await this.m_store.SaveRecurring(
                null === expense ? others : [...others, expense]);
            this.m_onSaved();

            if (opening === this.m_opening)
            {
                this.m_dialog.close();
            }
        }
        catch (error)
        {
            if (opening === this.m_opening)
            {
                SetText("recurring-error", SaveError(error));
                this.m_save.disabled = false;
            }
        }
    }
}
