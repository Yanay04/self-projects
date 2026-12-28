import test from "node:test";
import assert from "node:assert/strict";

import { Money } from "../src/money.ts";

test("ParseAmount accepts shekel formats", () =>
{
    assert.equal(Money.Parse("18"), 1800);
    assert.equal(Money.Parse("18.5"), 1850);
    assert.equal(Money.Parse("1,234.50 ₪"), 123450);
    assert.equal(Money.Parse("\u200f₪\u00a018.00"), 1800);
    assert.equal(Money.Parse("0.29 ש\"ח"), 29);
});

test("ParseAmount rejects invalid amounts", () =>
{
    for (const text of ["", "0", "-5", "1.234", "$18.00", "abc", "1,2,3"])
    {
        assert.equal(Money.Parse(text), null, text);
    }
});
