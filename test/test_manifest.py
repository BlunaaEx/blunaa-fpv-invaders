#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""mod.json agrees with itself, the sources and the README."""
import json, pathlib, re

root = pathlib.Path(__file__).resolve().parent.parent
m = json.loads((root / "mod.json").read_text(encoding="utf-8"))
main_c = (root / "src/main.c").read_text(encoding="utf-8")
menu = m["menu"][0]

assert re.fullmatch(r"[a-z][a-z0-9_]*", m["id"])
built = sorted(x for b in m["build"]["bins"].values() for x in b["src"])
assert built == sorted(f"src/{f.name}" for f in (root / "src").glob("*.c")), "mod.json builds other sources than src/"
assert menu["run"] in m["build"]["bins"], "menu runs a binary that is not built"
assert menu["state"] == m["id"] + "/status", "menu toggle watches another file"
assert "%s/status" in main_c
for log in m["home"]["logs"]:
    assert f'%s/{log["file"]}' in main_c, "declared log is not written"
assert m["license"] == "AGPL-3.0-or-later"
assert m["version"] in (root / "README.md").read_text(encoding="utf-8"), "README names another version"
assert (root / "LICENSE").read_text(encoding="utf-8").lstrip().startswith("GNU AFFERO GENERAL PUBLIC LICENSE")
notice = (root / "NOTICE").read_text(encoding="utf-8")
assert "section 7(b)" in notice and "https://github.com/BlunaaEx" in notice, "attribution term missing"
assert "`NOTICE`" in (root / "README.md").read_text(encoding="utf-8"), "README does not point to NOTICE"
assert "NOTICE" in (root / "CONTRIBUTING.md").read_text(encoding="utf-8")
for f in (root / "src").glob("*.[ch]"):
    assert "SPDX-License-Identifier" in f.read_text(encoding="utf-8"), f"{f.name}: no SPDX line"
flow = (root / ".github/workflows/build.yml").read_text(encoding="utf-8")
# an official build offers no "Just try it" over an installed tinkerglass, only a permanent install
assert "VITE_TG_SOURCE: preview" in flow, "published app must be built as preview"
# the version has to be readable in tinkerglass: install list (name) and goggles menu (label)
for shown in (m["name"], menu["label"]):
    assert shown.endswith(" v" + m["version"]), f"{shown!r} does not show version {m['version']}"
# public release: only on a version tag, same pinned tinkerglass commit as the build check
rel = (root / ".github/workflows/release.yml").read_text(encoding="utf-8")
pin = lambda t: re.findall(r"tinkerglass/\.github/workflows/mod-[a-z]+\.ya?ml@([0-9a-f]{40})", t)
assert 'tags: ["v*"]' in rel and "branches" not in rel and "pull_request" not in rel, "release must be tag-only"
assert pin(rel) and pin(rel) == pin((root / ".github/workflows/modpack.yml").read_text(encoding="utf-8"))
assert re.fullmatch(r"\d+\.\d+\.\d+", m["version"]), "release workflow needs a plain version"
# mod and documents carry the same version
papers = [tuple(map(int, x[1].split("."))) for f in (root / "docs").glob("STATUS_*.md")
          if (x := re.search(r"_v([0-9.]+)\.md$", f.name))]
assert ".".join(map(str, max(papers))) == m["version"], "newest status paper and mod differ in version"
print("manifest: consistent")
