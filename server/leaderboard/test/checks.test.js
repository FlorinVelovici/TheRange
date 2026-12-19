// The checks, without a server: node --test test/
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { checkScore, LEVELS, validBoard } from "../src/index.js";

const today = "2026-12-09";
const ok = { board: "daily:2026-12-09", name: "FLO", score: 4200, seconds: 95 };

test("boards", () => {
  assert.ok(validBoard("daily:2026-12-09", today));
  assert.ok(validBoard("daily:2026-12-08", today));     // a day either side
  assert.ok(!validBoard("daily:2026-12-01", today));    // not an old day
  assert.ok(validBoard("level:30:hard", today));
  assert.ok(!validBoard("level:31:hard", today));
  assert.ok(!validBoard("level:0:hard", today));
  assert.ok(!validBoard("level:3:insane", today));
  assert.ok(validBoard("run:easy", today));
  assert.ok(!validBoard("run:easy:x", today));
  assert.ok(!validBoard("anything", today));
  assert.ok(validBoard("endless:hard", today));
  assert.ok(validBoard("week:2026-12-07", today));      // this week (2026-12-09 is a Wednesday)
  assert.ok(validBoard("week:2026-11-30", today));      // last week
  assert.ok(!validBoard("week:2026-11-23", today));
  assert.ok(!validBoard("week:2026-12-08", today));     // not a Monday
  assert.ok(!validBoard("week:2026-12-14", today));     // the future
});

test("scores", () => {
  assert.equal(checkScore(ok, today), null);
  assert.match(checkScore({ ...ok, name: "fl" }, today), /three letters/);
  assert.match(checkScore({ ...ok, name: "flo" }, today), /three letters/);
  assert.match(checkScore({ ...ok, score: 0 }, today), /no score/);
  assert.match(checkScore({ ...ok, score: 1.5 }, today), /no score/);
  assert.match(checkScore({ ...ok, seconds: 0 }, today), /bad time/);
  assert.match(checkScore({ ...ok, score: 10000000, seconds: 10 }, today), /too high/);
  assert.equal(checkScore({ ...ok, score: 150000, seconds: 100 }, today), null);   // a great run is fine
  assert.match(checkScore({ ...ok, name: "ASS" }, today), /another name/);
  assert.match(checkScore({ ...ok, name: "PUL" }, today), /another name/);
});

test("the server knows every level of the game", () => {
  // A new world in the game must open its boards here too.
  const h = readFileSync(new URL("../../../src/core/Level.h", import.meta.url), "utf8");
  const worlds = +h.match(/kWorldCount = (\d+)/)[1];
  const perWorld = +h.match(/kLevelsPerWorld = (\d+)/)[1];
  assert.equal(LEVELS, worlds * perWorld);
});
