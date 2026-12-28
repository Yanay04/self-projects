// Reads amounts of money out of text.

import type { IMoney } from "../include/i_money.ts";
import type { Agorot } from "../include/types.ts";

// Mail and SMS text carries invisible direction marks and hard spaces.
const DIRECTION_MARKS = /[\u200e\u200f\u202a-\u202e\u2066-\u2069]/g;
const AMOUNT = /^(\d{1,3}(?:,\d{3})+|\d+)(?:\.(\d{1,2}))?$/;

// Regular expression sources, shared with the message parsers.
export const SHEKEL_WORD =
    "(?:ש(?:[\"״”]|['’׳]{1,2})?ח|שקלים|שקל)(?![א-ת])";
export const SHEKEL = `(?:₪|ILS|NIS|${SHEKEL_WORD})`;

export function CleanText(text: string): string
{
    return text.replace(DIRECTION_MARKS, "")
        .replace(/\u00a0/g, " ").replace(/\r/g, "");
}

function Parse(text: string): Agorot | null
{
    const bare = CleanText(text).trim()
        .replace(new RegExp(`^${SHEKEL}|${SHEKEL}$`, "g"), "").trim();
    const match = AMOUNT.exec(bare);
    let agorot = null;

    if (null !== match)
    {
        const whole = Number(match[1]!.replace(/,/g, ""));
        const part = Number((match[2] ?? "").padEnd(2, "0"));
        const total = whole * 100 + part;

        agorot = (0 < total && Number.isSafeInteger(total)) ? total : null;
    }

    return agorot;
}

export const Money: IMoney = { Parse };
