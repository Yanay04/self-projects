// The form for the budget month's start day and the category lists.

import type { IStore } from "../include/i_store.ts";
import type { MoneyType } from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Find, OnClick, SaveError, SetText } from "./dom.ts";

export class SettingsForm
{
    private readonly m_store: IStore;
    private readonly m_onSaved: () => void;
    private readonly m_dialog = Find("settings", HTMLDialogElement);
    private readonly m_startDay = Find("start-day", HTMLInputElement);
    private readonly m_lists = {
        expense: Find("expense-categories", HTMLTextAreaElement),
        income: Find("income-categories", HTMLTextAreaElement)
    };

    constructor(store: IStore, onSaved: () => void)
    {
        this.m_store = store;
        this.m_onSaved = onSaved;

        OnClick("settings-cancel", () => this.m_dialog.close());
        Find("settings-form", HTMLFormElement).addEventListener("submit",
            (event) =>
            {
                event.preventDefault();
                void this.Save();
            });
    }

    Open(): void
    {
        const { settings } = this.m_store;

        this.m_startDay.value = String(settings.startDay ?? 1);
        this.m_lists.expense.value =
            Categories.Listed(settings, "expense").join("\n");
        this.m_lists.income.value =
            Categories.Listed(settings, "income").join("\n");
        SetText("settings-error", "");
        this.m_dialog.showModal();
    }

    private Names(type: MoneyType): string[]
    {
        return Categories.Clean(this.m_lists[type].value.split("\n"));
    }

    private async Save(): Promise<void>
    {
        try
        {
            await this.m_store.SaveSettings({
                startDay: Number(this.m_startDay.value),
                expense: this.Names("expense"),
                income: this.Names("income")
            });
            this.m_onSaved();
            this.m_dialog.close();
        }
        catch (error)
        {
            SetText("settings-error", SaveError(error));
        }
    }
}
