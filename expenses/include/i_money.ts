import type { Agorot } from "./types.ts";

export interface IMoney
{
    // Reads "18", "1,234.50" and the like, with or without a shekel sign.
    // Null for zero, negative, other currencies and anything else.
    Parse(text: string): Agorot | null;
}
