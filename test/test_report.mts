// SPDX-License-Identifier: AGPL-3.0-or-later
// The patched support report carries the game's log. argv: <patched report.ts>
// Reports of format 1 (tinkerglass 0.4.0) ask the goggles' shell, those of format 2 read the file.
import assert from "node:assert/strict";
import { pathToFileURL } from "node:url";

const { collectReport } = await import(pathToFileURL(process.argv[2]!).href);
const files: Record<string, string> = { ".log": "Frames 1\n", ".prev.log": "Frames 0\n", ".prev5.log": "Frames 5\n" };
const moved = "motion 1, x\n1 2\n";
const find = (text: string, has: boolean) =>
  has && text.includes("/run/blunaa_fpv_invaders/motion.log") ? moved
  : has ? Object.entries(files).find(([end]) => text.includes(`/run/blunaa_fpv_invaders/game${end}`))?.[1] : undefined;
const goggles = (has: boolean) => ({
  sh: async (cmd: string) => ({ code: find(cmd, has) ? 0 : 1, out: find(cmd, has) ?? "" }),
  log: async () => "",
  readFile: async (path: string) => {
    const text = find(path, has);
    return text ? new TextEncoder().encode(text) : null;
  },
});
const o = { client: "test", firmware: null, status: null };
const lines = (log: string | string[] | undefined) => (typeof log === "string" ? log.replace(/\n$/, "").split("\n") : log);
const r = await collectReport(goggles(true), o);
const of = (report: { logs: Record<string, string | string[]> }, back: string) => lines(report.logs[`blunaa_fpv_invaders/game${back}.log`]);
assert.deepEqual(of(r, ""), ["Frames 1"]);
assert.deepEqual(of(r, ".prev"), ["Frames 0"]);
assert.deepEqual(of(r, ".prev5"), ["Frames 5"]);
assert.equal(of(r, ".prev2"), undefined);
assert.deepEqual(lines(r.logs["blunaa_fpv_invaders/motion.log"]), ["motion 1, x", "1 2"]);
assert.equal(r.logs["blunaa_fpv_invaders/motion.prev.log"], undefined);
const none = await collectReport(goggles(false), o);
assert.equal(of(none, ""), undefined);
assert.equal(of(none, ".prev"), undefined);
console.log(`report: the game logs of this run and the five before, and how the picture moved, are included (format ${r.report ?? 1})`);
