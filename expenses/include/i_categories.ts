import type { MoneyType, Settings } from "./types.ts";

export interface ICategories
{
    // Always listed, always last.
    readonly DEFAULT: string;

    // The user's own list, or the built-in one.
    Listed(settings: Settings, type: MoneyType): string[];

    // Trims, drops empty names and repeats, and puts DEFAULT last.
    Clean(names: string[]): string[];
}
