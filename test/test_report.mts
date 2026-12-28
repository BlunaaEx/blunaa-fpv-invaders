// SPDX-License-Identifier: AGPL-3.0-or-later
// The patched support report carries the game's log. argv: <patched report.ts>
import assert from "node:assert/strict";
import { pathToFileURL } from "node:url";

const { collectReport } = await import(pathToFileURL(process.argv[2]!).href);
const goggles = (has: boolean) => ({
  sh: async (cmd: string) =>
    !has ? { code: 1, out: "" }
    : cmd.includes("blunaa_fpv_invaders_lab/game.log") ? { code: 0, out: "Lab 1\n" }
    : cmd.includes("blunaa_fpv_invaders/game.log") ? { code: 0, out: "Frames 1\n" }
    : cmd.includes("blunaa_fpv_invaders/game.prev.log") ? { code: 0, out: "Frames 0\n" } : { code: 1, out: "" },
});
const o = { client: "test", firmware: null, status: null };
const r = await collectReport(goggles(true), o);
assert.equal(r.logs["blunaa_fpv_invaders/game.log"], "Frames 1\n");
assert.equal(r.logs["blunaa_fpv_invaders/game.prev.log"], "Frames 0\n");
assert.equal(r.logs["blunaa_fpv_invaders_lab/game.log"], "Lab 1\n");
const none = await collectReport(goggles(false), o);
assert.equal(none.logs["blunaa_fpv_invaders/game.log"], undefined);
assert.equal(none.logs["blunaa_fpv_invaders/game.prev.log"], undefined);
console.log("report: this run's and the previous run's game logs of mod and Lab are included");
