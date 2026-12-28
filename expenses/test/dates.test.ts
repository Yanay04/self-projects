import test from "node:test";
import assert from "node:assert/strict";

import { Dates } from "../src/dates.ts";

test("a budget month runs from its start day to the day before the next", () =>
{
    assert.equal(Dates.PeriodOf("2030-03-10", 10), "2030-03");
    assert.equal(Dates.PeriodOf("2030-03-09", 10), "2030-02");
    assert.equal(Dates.PeriodOf("2030-01-09", 10), "2029-12");
    assert.equal(Dates.PeriodOf("2030-03-01"), "2030-03");
    assert.deepEqual(Dates.PeriodRange("2029-12", 10),
        { from: "2029-12-10", to: "2030-01-09" });
    assert.deepEqual(Dates.PeriodRange("2028-02"),
        { from: "2028-02-01", to: "2028-02-29" });
});
