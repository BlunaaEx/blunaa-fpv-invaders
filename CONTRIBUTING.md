# Contributing

Pull requests are welcome.

By submitting a contribution you agree that:
1. You wrote it yourself, or you are allowed to submit it under these terms.
2. It is licensed to everyone under AGPL-3.0-or-later with the additional term in `NOTICE`.
3. You also grant Blunaa (https://github.com/BlunaaEx) a perpetual, worldwide, royalty-free,
   non-exclusive right to use your contribution and to license it under other terms. You keep your copyright.

## Before you send it

    TG=<tinkerglass 0.4.0 checkout> ./test/lint.sh --fix     # layout, static analysis, spelling
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh            # all tests, about 10 minutes

Both run again on every push and pull request. Tools for the first: clang-format and clang-tidy 18,
cppcheck, shellcheck, ruff, codespell.

- Every change to code comes with a test that fails without it.
- One change per commit; the first line says what is different afterwards, the text why.
- A change the player notices gets a line in `CHANGELOG.md`.
- A new version changes `mod.json` (name, version, menu label), `README.md`, `CHANGELOG.md`, `docs/RELEASE_NOTES.md` and the status paper in `docs/` together. `test/test_manifest.py` checks it.

## Rules for the code

**Structure**
- Each module has one job, described at the top of its header. What a module must not know is listed in `docs/ARCHITECTURE.md`; keep to it.
- The world (`game.c`) has no clock, no files and no drawing: time is passed in. That is why it can be tested.
- What a caller needs to know stands at the declaration in the header; how it works stands in the source file.
- Functions do one thing. When one needs a comment before each block, split it.
- No copies of a rule: what two modules need is in a shared header or function.

**Layout**
- C11 with GNU extensions, laid out by clang-format (`.clang-format`). One statement per line, 110 columns.
- Tables that are easier to read in columns are kept with `// clang-format off`.
- Names: `module_what_it_does` for functions others call, plain names for `static` ones; constants in capitals; units in the name or the comment (`_us`, px, %).

**Comments**
- English, in plain words. They say why and what is not obvious: units, limits, who owns something, which thread. They do not repeat the code.
- A number without a reason in sight gets a name or a comment.

**Safety**
- Check what a system call returns when something depends on it. After a failure, everything taken so far is given back.
- Data used by two threads is named as such and protected by one lock; do not hold it while reading files or calling the display.
- No allocation per picture. Sizes that come from outside are checked before use.
- Nothing may stay behind on the goggles: no picture, no stopped service, no status file. Switching off has to be done within 3 s, then tinkerglass kills the program.
- Regular log lines do not hold words that tinkerglass marks as errors (`report.h`).

**Not ours to change:** `src/drone.c`, `src/mdc.c`, `src/mdc.h` (from tinkerglass, unchanged) and
`src/pack.h`, `src/pack_data.c` (written by `tools/pack_assets.py`).
