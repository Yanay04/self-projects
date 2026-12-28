import test from "node:test";
import assert from "node:assert/strict";

import { Categories } from "../src/categories.ts";

test("CleanCategories tidies the list and keeps the default last", () =>
{
    assert.deepEqual(
        Categories.Clean([" חתול ", "", "אחר", "חתול", "דלק"]),
        ["חתול", "דלק", "אחר"]);
    assert.deepEqual(Categories.Clean([]), ["אחר"]);
});
