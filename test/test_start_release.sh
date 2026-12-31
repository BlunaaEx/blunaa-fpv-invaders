#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# tools/start_release.sh with a stand-in for GitHub's program gh: a release starts only when all checks
# have passed and the version is new.
set -eu
M=$(cd "$(dirname "$0")/.." && pwd)
B=$(mktemp -d)
trap 'rm -rf "$B"' EXIT
mkdir "$B/bin"
cat > "$B/bin/gh" <<'GH'
#!/bin/sh
echo "$*" >> "$CALLS"
case "$*" in
    *"workflows/build.yml/runs?head_sha=abc&status=success"*) echo "$BUILD" ;;
    *"workflows/modpack.yml/runs?head_sha=abc&status=success"*) echo "$PACK" ;;
    *git/refs*) [ "$TAGGED" = no ] ;;
    "workflow run"*) ;;
    *) exit 9 ;;
esac
GH
chmod +x "$B/bin/gh"
export PATH="$B/bin:$PATH" CALLS="$B/calls" GITHUB_REPOSITORY=me/mod GITHUB_SHA=abc GITHUB_STEP_SUMMARY="$B/summary"
cd "$M"
v=$(sed -n 's/^  "version": "\(.*\)",$/\1/p' mod.json)
try() { : > "$CALLS"; rc=0; BUILD=$1 PACK=$2 TAGGED=$3 sh tools/start_release.sh > "$B/out" || rc=$?; }
fail() { echo "FAIL start of a release: $*"; cat "$B/out" "$CALLS"; exit 1; }
try 1 1 no
[ $rc = 0 ] && grep -qx "api repos/me/mod/git/refs -f ref=refs/tags/v$v -f sha=abc" "$CALLS" || fail "no tag"
[ "$(tail -n 1 "$CALLS")" = "workflow run release.yml --repo me/mod --ref v$v" ] || fail "release.yml not started"
for missing in "0 1" "1 0"; do
    # shellcheck disable=SC2086  # two words
    try $missing no
    [ $rc = 1 ] && ! grep -q "git/refs\|workflow run" "$CALLS" || fail "started although a check is missing"
done
try 1 1 yes
[ $rc = 1 ] && ! grep -q "workflow run" "$CALLS" || fail "a version is released twice"
echo "start of a release: only with all checks, only once ok"
