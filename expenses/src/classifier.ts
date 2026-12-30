// Fills in the category of card charges that arrived without one.

import type { IClassifier, ParsedRules } from "../include/i_classifier.ts";
import type {
    CategoryMemory, CategoryRule, Entry
} from "../include/types.ts";
import { Categories } from "./categories.ts";
import { Importer } from "./importer.ts";

// Lower-case words between single spaces, so that " bar " is found in
// "Test Bar" and not in "Barber".
function Words(text: string): string
{
    return ` ${text.toLowerCase().replace(/[^\p{L}\p{M}\p{N}]+/gu, " ")
        .trim()} `;
}

function ParseLine(line: string, categories: string[]): CategoryRule[]
{
    const split = line.lastIndexOf("=");
    const category = line.slice(split + 1).trim();
    const words = line.slice(0, Math.max(0, split)).split(",")
        .map((word) => word.trim()).filter((word) => "" !== Words(word).trim());

    return categories.includes(category)
        ? words.map((word) => ({ word, category })) : [];
}

function ParseRules(text: string, categories: string[]): ParsedRules
{
    const lines = text.split("\n").map((line) => line.trim())
        .filter((line) => "" !== line);
    const parsed = lines.map((line) => ParseLine(line, categories));
    const bad = parsed.findIndex((rules) => 0 === rules.length);

    return { rules: parsed.flat(), badLine: lines[bad] ?? null };
}

function FormatRules(rules: CategoryRule[]): string
{
    return rules.map(({ word, category }) => `${word} = ${category}`)
        .join("\n");
}

function MemoryKey(entry: Entry): string
{
    return Importer.MerchantKey(entry.mailMerchant ?? entry.merchant);
}

// The longest matching word wins, then the rule that was written first.
function FindRule(merchant: string,
    rules: CategoryRule[]): string | undefined
{
    const words = Words(merchant);

    return rules.filter(({ word }) => words.includes(Words(word)))
        .sort((a, b) => Words(b.word).length - Words(a.word).length)[0]
        ?.category;
}

function CategoryOf(entry: Entry, memory: CategoryMemory,
    rules: CategoryRule[]): string
{
    const key = MemoryKey(entry);
    const known = Object.hasOwn(memory, key)
        ? memory[key] : FindRule(entry.merchant, rules);

    return known ?? entry.category;
}

function Classify(entries: Entry[], memory: CategoryMemory,
    rules: CategoryRule[]): Entry[]
{
    return entries
        .filter((entry) => "expense" === entry.type && !entry.edited &&
            !entry.deleted && 0 < entry.sources.length &&
            Categories.DEFAULT === entry.category)
        .map((entry) => ({ ...entry,
            category: CategoryOf(entry, memory, rules) }))
        .filter((entry) => Categories.DEFAULT !== entry.category);
}

export const Classifier: IClassifier = {
    ParseRules, FormatRules, MemoryKey, Classify
};
