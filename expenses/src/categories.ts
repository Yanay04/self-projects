// The built-in category lists and the rules for the user's own lists.

import type { ICategories } from "../include/i_categories.ts";
import type { MoneyType, Settings } from "../include/types.ts";

const DEFAULT = "אחר";
const EXPENSE = ["מזון", "מסעדות", "תחבורה", "קניות", "חשבונות", "בריאות",
    "פנאי", DEFAULT];
const INCOME = ["משכורת", "ביט", DEFAULT];

function Listed(settings: Settings, type: MoneyType): string[]
{
    return "income" === type
        ? settings.income ?? INCOME : settings.expense ?? EXPENSE;
}

function Clean(names: string[]): string[]
{
    const clean = names.map((name) => name.trim())
        .filter((name) => "" !== name && DEFAULT !== name);

    return [...new Set(clean), DEFAULT];
}

export const Categories: ICategories = { DEFAULT, Listed, Clean };
