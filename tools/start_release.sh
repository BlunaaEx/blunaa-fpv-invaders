#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Run by .github/workflows/start_release.yml, not by hand. Tags the commit GITHUB_SHA with the version of
# mod.json if all its checks have passed, and starts release.yml for the tag.
set -eu
here="repos/$GITHUB_REPOSITORY"
tag="v$(python3 -c 'import json; print(json.load(open("mod.json"))["version"])')"
for check in build.yml modpack.yml; do
    passed=$(gh api "$here/actions/workflows/$check/runs?head_sha=$GITHUB_SHA&status=success" --jq .total_count)
    if [ "$passed" = 0 ]; then
        echo "::error::$check has not passed for this commit (yet): wait for it, or correct what is wrong"
        exit 1
    fi
done
if ! gh api "$here/git/refs" -f ref="refs/tags/$tag" -f sha="$GITHUB_SHA" > /dev/null; then
    echo "::error::the tag $tag cannot be made. If there is one already, a new version is needed"
    exit 1
fi
# a tag made by a workflow starts no other one, so release.yml is started by name
gh workflow run release.yml --repo "$GITHUB_REPOSITORY" --ref "$tag"
echo "Release $tag started: see Actions, Mod release" >> "$GITHUB_STEP_SUMMARY"
