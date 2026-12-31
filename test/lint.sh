#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Checks the sources against the rules in CONTRIBUTING.md. TG = a tinkerglass checkout (headers).
# test/lint.sh --fix applies the C layout first. Tools: clang-format and clang-tidy 18, cppcheck,
# ruff, codespell and shellcheck. A missing tool is an error, so that nothing is skipped unnoticed.
set -eu
TG=$(cd "${TG:?set TG to a tinkerglass checkout}" && pwd)
cd "$(dirname "$0")/.."
for tool in clang-format clang-tidy cppcheck shellcheck ruff codespell; do
    command -v "$tool" >/dev/null || { echo "lint: $tool is missing" >&2; exit 1; }
done

# our own C files: not what is generated or taken unchanged from tinkerglass (.clang-format-ignore)
own() { for f in "$@"; do grep -qxF "$f" .clang-format-ignore || echo "$f"; done; }

echo "== layout"
if [ "${1:-}" = --fix ]; then own src/*.[ch] src/ui/*.[ch] test/*.[ch] tools/*.c | xargs clang-format -i; fi
own src/*.[ch] src/ui/*.[ch] test/*.[ch] tools/*.c | xargs clang-format --dry-run -Werror

echo "== clang-tidy"
for f in $(own src/*.c src/ui/*.c); do
    clang-tidy --quiet "$f" -- -std=gnu11 -D_GNU_SOURCE -Isrc -isystem "$TG/device/sdk" 2>/dev/null
done

echo "== cppcheck"
own src/*.c src/ui/*.c | xargs cppcheck --quiet --std=c11 --enable=warning,performance,portability --error-exitcode=1 \
    --suppress=missingIncludeSystem --suppress='*:*/device/sdk/*' -D__linux__ -Isrc -I"$TG/device/sdk"

echo "== compiler warnings"
for f in $(own src/*.c src/ui/*.c); do
    ${CC:-cc} -std=gnu11 -O2 -Wall -Wextra -Wshadow -Wmissing-prototypes -Wstrict-prototypes -Wdouble-promotion \
        -Wnull-dereference -Wvla -Werror -D_GNU_SOURCE -Isrc -isystem "$TG/device/sdk" -c "$f" -o /dev/null
done

echo "== shell, python, spelling"
shellcheck --severity=warning test/*.sh tools/*.sh
ruff check --quiet tools test
ruff format --quiet --check tools test
codespell src/ui src/*.h src/[a-o]*.c src/plane.c src/[q-z]*.c test tools .github README.md CHANGELOG.md \
    CONTRIBUTING.md SECURITY.md docs/ARCHITECTURE.md docs/RELEASE_NOTES.md
echo "LINT PASSED"
