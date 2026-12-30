import type { CategoryMemory, CategoryRule, Entry } from "./types.ts";

export interface ParsedRules
{
    rules: CategoryRule[];
    // The first line that is not "word = listed category"; null if none.
    badLine: string | null;
}

// Chooses categories by what the user decided before and by their own rules.
export interface IClassifier
{
    // Reads one "word, word = category" per line. Empty lines are skipped.
    ParseRules(text: string, categories: string[]): ParsedRules;

    // The text that ParseRules reads back into the same rules.
    FormatRules(rules: CategoryRule[]): string;

    // The key an entry's category is remembered under. It follows the name in
    // the mail, also after the user renamed the entry.
    MemoryKey(entry: Entry): string;

    // Returns only the changed entries: expenses from mail that the user never
    // edited and that are still in the default category. What is remembered
    // for the merchant comes before the rules.
    Classify(entries: Entry[], memory: CategoryMemory,
        rules: CategoryRule[]): Entry[];
}
