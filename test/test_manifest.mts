// SPDX-License-Identifier: AGPL-3.0-or-later
// mod.json against tinkerglass's own validator. Run from a tinkerglass checkout with its
// packages installed: node --import tsx <this file> <tinkerglass> <this repo>
import { readFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { pathToFileURL } from "node:url";

const [tg, mod] = process.argv.slice(2).map((p) => resolve(p));
const { validateManifest } = await import(pathToFileURL(join(tg, "host/core/src/mod/manifest.ts")).href);
for (const file of ["mod.json", "lab/mod.json"]) validateManifest(JSON.parse(readFileSync(join(mod, file), "utf8")));
console.log("manifest: mod and Lab accepted by tinkerglass");
