// The form that adds, edits, completes and deletes an entry.

import type { IStore } from "../include/i_store.ts";
import type {
    Agorot, Entry, Expense, Income, Method, MoneyType
} from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Classifier } from "./classifier.ts";
import { Dates } from "./dates.ts";
import { Find, OnClick, SaveError, SetHidden, SetText } from "./dom.ts";
import { NewId } from "./ids.ts";
import { Importer } from "./importer.ts";
import { Money } from "./money.ts";

const MAX_INSTALLMENTS = 60;
const DELETE = "מחק";
const CONFIRM_DELETE = "לחץ שוב למחיקה";

// The name in the mail, kept so that the next charge is still recognized.
function MailMerchant(old: Entry | null): { mailMerchant?: string }
{
    const isFromMail = null !== old && "review" !== old.type &&
        0 < old.sources.length && !old.edited && undefined === old.recurring;
    const name = old?.mailMerchant ?? (isFromMail ? old.merchant : undefined);

    return undefined === name ? {} : { mailMerchant: name };
}

export class Editor
{
    private readonly m_store: IStore;
    private readonly m_onWarning: (message: string) => void;
    private readonly m_dialog = Find("editor", HTMLDialogElement);
    private readonly m_type = Find("type", HTMLSelectElement);
    private readonly m_amount = Find("amount", HTMLInputElement);
    private readonly m_merchant = Find("merchant", HTMLInputElement);
    private readonly m_date = Find("date", HTMLInputElement);
    private readonly m_category = Find("category", HTMLSelectElement);
    private readonly m_method = Find("method", HTMLSelectElement);
    private readonly m_installments = Find("installments", HTMLInputElement);
    private readonly m_save = Find("save", HTMLButtonElement);
    private readonly m_delete = Find("delete", HTMLButtonElement);
    private m_editing: Entry | null = null;
    private m_isTwinAccepted = false;

    // onWarning gets problems that appear after the form was closed.
    constructor(store: IStore, onWarning: (message: string) => void)
    {
        this.m_store = store;
        this.m_onWarning = onWarning;

        this.m_type.addEventListener("change", () => this.FitFields());
        OnClick("cancel", () => this.m_dialog.close());
        OnClick("delete", () => void this.Delete());
        Find("form", HTMLFormElement).addEventListener("submit", (event) =>
        {
            event.preventDefault();
            void this.Save();
        });
    }

    // Null opens an empty form of the given type.
    Open(entry: Entry | null, newType: MoneyType = "expense"): void
    {
        // A cached view may be old, and saving from it could undo changes.
        if (this.m_store.isReady)
        {
            this.Fill(entry, newType);
            this.m_dialog.showModal();
        }
    }

    private Fill(entry: Entry | null, newType: MoneyType): void
    {
        const isReview = "review" === entry?.type;
        const expense = "expense" === entry?.type ? entry : null;

        this.m_editing = entry;
        this.m_isTwinAccepted = false;
        SetText("editor-title", null === entry ? "תנועה חדשה" : "עריכת תנועה");
        SetHidden("original", !isReview);
        SetText("original", isReview ? entry.text : "");

        this.m_type.value = isReview ? "expense" : entry?.type ?? newType;
        this.FitFields();
        this.m_amount.value = undefined === entry?.amount
            ? "" : (entry.amount / 100).toFixed(2);
        this.m_merchant.value = entry?.merchant ?? "";
        this.m_date.value = entry?.date ?? Dates.Local(Date.now());
        this.m_category.value = entry?.category ?? Categories.DEFAULT;
        this.m_method.value = expense?.method ?? (isReview ? "credit" : "cash");
        this.m_installments.value = String(expense?.installments ?? 1);

        this.m_save.disabled = false;
        this.m_delete.hidden = null === entry;
        this.m_delete.textContent = DELETE;
        SetText("form-error", "");
    }

    // Shows the fields that fit the chosen type.
    private FitFields(): void
    {
        const type = this.m_type.value as MoneyType;
        const isIncome = "income" === type;
        const listed = Categories.Listed(this.m_store.settings, type);
        const current = this.m_category.value;
        const own = type === this.m_editing?.type
            ? this.m_editing.category : Categories.DEFAULT;
        // An entry keeps its category after it was removed from the list.
        const names = listed.includes(own) ? listed : [own, ...listed];

        this.m_category.replaceChildren(
            ...names.map((name) => new Option(name, name)));
        this.m_category.value =
            names.includes(current) ? current : Categories.DEFAULT;
        SetHidden("expense-fields", isIncome);
        // A hidden invalid field would block the form without a message.
        this.m_installments.disabled = isIncome;
    }

    // The entry as stored now: an import may have added a source since the
    // form was opened.
    private Current(): Entry | null
    {
        return this.m_store.entries.find(
            (entry) => entry.id === this.m_editing?.id) ?? this.m_editing;
    }

    private Read(amount: Agorot): Expense | Income
    {
        const old = this.Current();
        const base = {
            id: old?.id ?? `manual-${NewId()}`,
            amount,
            merchant: this.m_merchant.value.trim(),
            date: this.m_date.value,
            category: this.m_category.value,
            ...MailMerchant(old),
            ...(undefined === old?.recurring
                ? {} : { recurring: old.recurring }),
            sources: old?.sources ?? [],
            deleted: false,
            edited: true
        };
        const installments =
            Math.floor(Number(this.m_installments.value)) || 1;

        return "income" === this.m_type.value
            ? { ...base, type: "income" }
            : { ...base, type: "expense",
                method: this.m_method.value as Method,
                installments: Math.min(MAX_INSTALLMENTS,
                    Math.max(1, installments)) };
    }

    private async Save(): Promise<void>
    {
        const amount = Money.Parse(this.m_amount.value);

        if (null === amount || "" === this.m_merchant.value.trim())
        {
            SetText("form-error",
                "צריך סכום חיובי (עד שתי ספרות אחרי הנקודה) ותיאור.");
        }
        else
        {
            const entry = this.Read(amount);

            if (this.NeedsTwinWarning(entry))
            {
                this.m_isTwinAccepted = true;
                SetText("form-error", "כבר יש הוצאה באותו סכום ובאותם " +
                    "ימים. אם זו אותה קנייה, מחק את ההודעה. אם לא, לחץ " +
                    "שוב על שמור.");
            }
            else
            {
                await this.SaveEntry(entry);
            }
        }
    }

    // A message completed by hand may already be listed from the other report.
    private NeedsTwinWarning(entry: Entry): boolean
    {
        return "review" === this.m_editing?.type && !this.m_isTwinAccepted &&
            Importer.HasTwin(this.m_store.entries, entry);
    }

    private async SaveEntry(entry: Expense | Income): Promise<void>
    {
        const oldCategory = this.m_editing?.category ?? Categories.DEFAULT;
        const isStored = await this.Store(() => this.m_store.Save(entry));

        if (isStored && "expense" === entry.type &&
            oldCategory !== entry.category)
        {
            try
            {
                await this.m_store.Remember(
                    Classifier.MemoryKey(entry), entry.category);
            }
            catch
            {
                this.m_onWarning(
                    "התנועה נשמרה, אבל הקטגוריה לא תיזכר לעסק הזה.");
            }
        }
    }

    // The first press only asks; the second one deletes.
    private async Delete(): Promise<void>
    {
        const entry = this.Current();

        if (DELETE === this.m_delete.textContent)
        {
            this.m_delete.textContent = CONFIRM_DELETE;
        }
        else if (null !== entry)
        {
            await this.Store(() => this.m_store.Remove(entry));
        }
    }

    // Closes the form only once the change is stored.
    private async Store(write: () => Promise<void>): Promise<boolean>
    {
        const editing = this.m_editing;
        let isStored = false;

        this.m_save.disabled = true;
        SetText("form-error", "שומר…");

        try
        {
            await write();
            isStored = true;
        }
        catch (error)
        {
            SetText("form-error", SaveError(error));
        }

        this.m_save.disabled = false;

        // The user may have opened another entry in the meantime.
        if (isStored && editing === this.m_editing)
        {
            this.m_dialog.close();
        }

        return isStored;
    }
}
