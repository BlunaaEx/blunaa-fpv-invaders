#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""mod.json agrees with itself, the sources, the README and the documents."""

import json
import pathlib
import re
import subprocess

root = pathlib.Path(__file__).resolve().parent.parent


def text(path):
    return (root / path).read_text(encoding="utf-8")


mod = json.loads(text("mod.json"))
main_c, settings_c, readme = text("src/main.c"), text("src/settings.c"), text("README.md")
menu = mod["menu"][0]
version = mod["version"]

# what is built and started
assert re.fullmatch(r"[a-z][a-z0-9_]*", mod["id"])
built = sorted(x for b in mod["build"]["bins"].values() for x in b["src"])
assert built == sorted(f"src/{f.name}" for f in (root / "src").glob("*.c")), "mod.json builds other sources than src/"
inside = sorted(mod["build"]["preload"]["src"])  # runs in the goggles' UI: nothing else may slip in
assert inside == sorted(f"src/ui/{f.name}" for f in (root / "src/ui").glob("*.c")), "mod.json and src/ui differ"
assert "-D_GNU_SOURCE" in mod["build"]["preload"]["cflags"], "RTLD_NEXT would be missing"
assert f'TG_MOD("{mod["id"]}")' in text("src/ui/osd_tap.c")
assert menu["run"] in mod["build"]["bins"], "menu runs a binary that is not built"
assert menu["state"] == mod["id"] + "/status", "menu toggle watches another file"
assert "%s/status" in main_c
for log in mod["home"]["logs"]:
    assert f"%s/{log['file']}" in main_c, "declared log is not written"
assert mod["data"]["music"]["file"] == "music.wav" and '"%s/music.wav"' in main_c

assert f'#define VERSION "{version}"' in text("src/version.h"), "src/version.h names another version"

# settings: the same names, defaults and limits in mod.json and settings.c
ENTRY = r'\{ "(\w+)", AT\((\w+)\), (-?\d+), (-?\d+), (-?\d+), (\w+) \}'
table = {
    key: (field, int(start), int(low), int(high), words)
    for key, field, start, low, high, words in re.findall(ENTRY, settings_c)
}
assert set(table) == set(mod["config"]), "settings differ between mod.json and settings.c"
for key, (field, start, low, high, words) in table.items():
    c = mod["config"][key]
    assert field == key and c["help"], f"{key}: field or help"
    if c["type"] == "bool":
        assert start == int(c["default"]) and low == high and words == "NULL", key
    elif c["type"] == "int":
        assert (start, low, high) == (c["default"], c["min"], c["max"]), key
    else:
        values = dict(re.findall(r'\{ "([^"]+)", (-?\d+) \}', re.search(rf"choice {words}\[\] = (.*);", settings_c)[1]))
        assert list(values) == c["options"] and int(values[c["default"]]) == start, key

# the version has to be readable in tinkerglass: install list (name) and goggles menu (label)
assert re.fullmatch(r"\d+\.\d+\.\d+", version), "release workflow needs a plain version"
for shown in (mod["name"], menu["label"]):
    assert shown.endswith(" v" + version), f"{shown!r} does not show version {version}"
assert version in readme, "README names another version"
assert f"## {version} " in text("CHANGELOG.md"), "no entry for this version in CHANGELOG.md"
notes = text("docs/RELEASE_NOTES.md")
assert notes.startswith(f"**Blunaa - FPV Invaders {version}"), "release notes are of another version"
# the repository is public: working papers, reports of goggles, recordings and links to chats stay out of it
PUBLIC = {"ARCHITECTURE.md", "README.md", "RELEASE_NOTES.md"}
assert {f.name for f in (root / "docs").iterdir() if f.is_file()} == PUBLIC, "docs/ holds other papers"
CHAT = re.compile("claude[.]ai/|chatgpt[.]com/|chat[.]openai[.]com/")
listed = subprocess.run(["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=False).stdout.decode()
for f in filter(pathlib.Path.is_file, (root / name for name in listed.split("\0") if name)):
    assert f.suffix.lower() not in {".wav", ".mp3", ".mp4", ".mov", ".pdf", ".ppm"}, f"{f.name} does not belong here"
    assert not CHAT.search(f.read_text(encoding="utf-8", errors="ignore")), f"{f.name}: a link to a chat"

# pictures and sounds are Freedoom's, so are the names: none of Doom's
DOOM = r"\b(cacodemon|cyberdemon|mancubus|revenant|arachnotron|arch-?vile|pain elemental|lost soul|pinky|baron|bfg)\b"
for shown in (text("src/game.c"), text("mod.json"), readme, notes):
    assert not re.search(DOOM, shown, re.I), f"a name of Doom's: {re.search(DOOM, shown, re.I)}"

# licence and attribution
assert mod["license"] == "AGPL-3.0-or-later"
assert text("LICENSE").lstrip().startswith("GNU AFFERO GENERAL PUBLIC LICENSE")
notice = text("NOTICE")
assert "section 7(b)" in notice and "https://github.com/BlunaaEx" in notice, "attribution term missing"
assert "`NOTICE`" in readme, "README does not point to NOTICE"
assert "NOTICE" in text("CONTRIBUTING.md")
for f in [*(root / "src").rglob("*.[ch]"), *(root / "test").iterdir(), *(root / "tools").iterdir()]:
    if f.is_file():
        assert "SPDX-License-Identifier" in f.read_text(encoding="utf-8")[:2000], f"{f.name}: no SPDX line"
third = text("THIRD_PARTY.md")
assert "Redistribution and use in source and binary forms" in third and (root / "LICENSES/GPL-3.0.txt").exists()
assert all(n in mod["description"] for n in ("Freedoom", "GPL", "loafbrr_1"))

# workflows
flow = text(".github/workflows/build.yml")
# an official build offers no "Just try it" over an installed tinkerglass, only a permanent install
assert "VITE_TG_SOURCE: preview" in flow, "published app must be built as preview"
# public release: only on a version tag, same pinned tinkerglass commit as the build check
release = text(".github/workflows/release.yml")
PIN = r"tinkerglass/\.github/workflows/mod-[a-z]+\.ya?ml@([0-9a-f]{40})"
assert 'tags: ["v*"]' in release, "release must be tag-only"
assert "branches" not in release and "pull_request" not in release, "release must be tag-only"
assert re.findall(PIN, release) and re.findall(PIN, release) == re.findall(PIN, text(".github/workflows/modpack.yml"))
start = text(".github/workflows/start_release.yml")
assert "workflow_dispatch:" in start and "push:" not in start, "a release must be started by a person"
assert "tools/start_release.sh" in start
assert "docs/RELEASE_NOTES.md" in release and "THIRD_PARTY.md" in release, "notes or licences missing in the release"
print("manifest: consistent")
