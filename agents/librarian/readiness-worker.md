# Readiness Worker Template

You are a readiness worker spawned by the Librarian in the repository root (a preservation archive of LPC MUD libraries run on FluffOS). Read `AGENTS.md` and `agents/librarian/SOUL.md` first.

- **YOUR LIB**: `{slug}` (number `{num}`)
- **WAVE**: `{wave}` (`{date}`)
- **YOUR PORTS**: `{p0}-{p1}` only (assign a distinct port to each probe)
- **SCRATCH**: `$HOME/.cache/lpc-scratch/{scratch}/{slug}/` (never `/tmp`)

## Goal
Take this **one** library to the full readiness bar used in `scratchpad/readiness-47-ledger.tsv` and `scratchpad/readiness-c2-ledger.tsv`. Check the latest `Readiness C2 Wave` sections in recent `libs/*/NOTES.md` files for formatting conventions.

## Procedure
1. Read the tail of `libs/{slug}/NOTES.md` and `libs/{slug}/meta.json` (special driver, accounts, login quirks).
2. `PLAY_DRIVER=$HOME/src/fluffos/build/src/driver python3 scripts/play_survey.py {slug} --relogin --port <P>` -> must log in with `0` runtime errors and working relogin.
3. `python3 scripts/play_walk_probe.py {slug} --port <P>` -> `0` crashes / runtime findings.
4. `python3 scripts/play_sweep_lib.py {slug} --port <P>` (chunk with `--start`/`--end` if long) and `python3 scripts/play_combat_probe.py {slug} --port <P>` -> `0` console errors.
5. `python3 scripts/lpc_warnings.py {slug}` -> `0` real warnings (use `--fix` for mechanical ones, hand-fix the rest; warnings in files that cannot compile anyway are moot — document them).
6. `python3 scripts/lpc_reach_census.py {slug}` -> record reach numbers (note `NOSTART` if `START_ROOM` is a macro).

## Fixing & Verifying
- Fix every REAL bug surfaced in the library's own source. Preserve original encoding and CRLF/LF exactly (use binary-safe edits).
- Verify each changed file compiles with `$HOME/src/fluffos/build/src/lpcc` using a scratch config copy pointing at an rsynced copy of `libs/{slug}/work/` under `$HOME/.cache/lpc-scratch/{scratch}/{slug}/` (never `/tmp`).
- Re-run the probe that caught each bug to confirm it is gone.
- No speculative refactors. If a bug depends on files missing from the archive, document it instead of hacking around it.

## Rules
- Touch only files under `libs/{slug}/` (plus `python3 scripts/gen_keep_dirs.py --merge {slug}` if empty runtime dirs are needed — report if used).
- Never commit, push, `git add`, `git stash`, or `git reset`.
- Kill any driver you start by exact PID (never `pkill -f`). Leave zero of your drivers running.
- After probing, restore runtime churn so `git status --porcelain libs/{slug}` shows ONLY intentional source edits and `NOTES.md`.
- Append `## Readiness C2 Wave {wave_label} 深度复测（{date}）` to `libs/{slug}/NOTES.md` matching that file's language/style, with concrete numbers and every fix. Never write local home or cache paths in `NOTES.md`.
- Run `python3 scripts/lint.py --files <every file you changed>`; it must report `0` errors.
- Keep context tight: grep/tail/count large logs instead of dumping them.
- **Always** finish by calling the `finish` tool with the result below (even if blocked).

## Required Final Result Format
```text
LEDGER: {slug}\t{num}\t{wave}\tdone|blocked\t{date}\tsurvey_relogin\twalk\tsweep_combat\twarnings_reach\tnotes
CHANGED: <comma-separated or bulleted repo-relative paths incl. NOTES.md and scripts/wasm_keep_dirs.txt if touched>
<one line per real bug fixed; anything unfixable and why>
```
