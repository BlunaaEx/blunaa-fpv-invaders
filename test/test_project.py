#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Host test: the workflows, the pictures and the links between the documents. Needs only python3."""

import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORKFLOWS = sorted((ROOT / ".github/workflows").glob("*.yml"))
assert len(WORKFLOWS) >= 5

# every action is pinned to a commit; only the weekly check takes tinkerglass as it is at the moment
for path in WORKFLOWS:
    text = path.read_text(encoding="utf-8")
    uses = re.findall(r"^\s*(?:- )?uses: (\S+)", text, re.MULTILINE)
    for what in uses:
        if path.name == "tinkerglass_main.yml" and what.startswith("tinkerglass-org/"):
            assert what.endswith("@main"), what
        else:
            assert re.search(r"@[0-9a-f]{40}$", what) or what.startswith("./"), f"{path.name}: {what} is not pinned"
    # nothing may write unless a job asks for it
    assert re.search(r"^permissions:\n  contents: read$", text, re.MULTILINE), f"{path.name}: no permissions"
    # what runs for a pull request or a schedule never writes
    if path.name in ("tinkerglass_main.yml", "modpack.yml"):
        assert ": write" not in text, path.name
build = (ROOT / ".github/workflows/build.yml").read_text(encoding="utf-8")
assert "github.ref == 'refs/heads/main'" in build[build.index("  publish:") :]  # other branches are not published

# the issue form: each field has its own name
form = (ROOT / ".github/ISSUE_TEMPLATE/problem.yml").read_text(encoding="utf-8")
ids = re.findall(r"^    id: (\w+)$", form, re.MULTILINE)
assert len(ids) == len(set(ids)) == len(re.findall(r"^  - type: (?!markdown)", form, re.MULTILINE))

# pictures: there, JPEG, small, and the ones the manifest names are the ones the README shows
images = json.loads((ROOT / "mod.json").read_text(encoding="utf-8"))["images"]
readme = (ROOT / "README.md").read_text(encoding="utf-8")
assert images and sorted(ROOT / i for i in images) == sorted((ROOT / "docs/images").iterdir())
for image in images:
    data = (ROOT / image).read_bytes()
    assert data[:3] == b"\xff\xd8\xff" and len(data) < 200_000, image
    assert f"({image})" in readme, image

# links from one file of the repository to another
for doc in ("README.md", "CONTRIBUTING.md", "SECURITY.md", "THIRD_PARTY.md", "docs/README.md", "docs/ARCHITECTURE.md"):
    path = ROOT / doc
    text = path.read_text(encoding="utf-8")
    for target in re.findall(r"\]\((?!https?:|#|mailto:)([^)#\s]+)", text):
        assert (path.parent / target).exists(), f"{doc}: {target} is missing"
    for name in re.findall(r"`((?:docs|test|tools|src|\.github)/[\w./-]+\.\w+)`", text):
        assert (ROOT / name).exists(), f"{doc}: {name} is missing"
print(f"project: {len(WORKFLOWS)} workflows, issue form, {len(images)} pictures and links ok")
