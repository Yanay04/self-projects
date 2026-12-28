import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

import { Build, OUTPUT } from "../build.ts";

test("the single file is up to date and stands alone", () =>
{
    const page = Build();

    assert.equal(readFileSync(OUTPUT, "utf8"), page, "run `make`");
    assert.doesNotMatch(page, /<script [^>]*src=|href="style\.css"/);
    assert.equal(page.match(/<script>/g)?.length, 1);
});
