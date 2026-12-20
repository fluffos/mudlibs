# Librarian Wave Coordinator Template

Use this checklist to run one full readiness wave (`wave_size: 8` playable, non-duplicate libraries selected dynamically at wakeup based on current need — do not hardcode the next wave ahead of time).

## 1. Preflight
- `git fetch -q origin` and confirm `HEAD == origin/main`.
- Check `df -i /` (inode headroom) and `pgrep -a -x driver || echo ZERO_DRIVERS`.
- Clean any aborted wave leftovers (kill orphaned drivers by exact PID after checking `/proc/<pid>/cwd`, revert unverified partial edits, delete stray `.o` files).
- Check open GitHub issues and recent CI status for urgent regressions or broken libraries.
- Never start a second overlapping wave if a wakeup fires mid-wave.

## 2. Select & Dispatch Wave (1 lib per worker)
- Pick 8 libraries dynamically based on current need (do not pre-commit a fixed future list in `scratchpad/librarian-next.txt`):
  1. Open GitHub issues, recent regressions, or CI failures affecting a specific library.
  2. Recently rebased upstream libraries that need re-verification.
  3. Playable, non-duplicate libraries not yet listed in `scratchpad/readiness-47-ledger.tsv` or `scratchpad/readiness-c2-ledger.tsv`, prioritized by need (e.g. unresolved warnings/runtime errors, high-profile/landmark libraries, or `scripts/lib_numbering.json` order as tiebreaker).
- Allocate 20 distinct ports per worker (e.g. `49200-49219`, `49220-49239`, ...).
- Instantiate `agents/librarian/readiness-worker.md` for each lib and run all 8 in parallel via `run_workflow`.
- Wrap each worker in `try/except` so one failure does not cancel the other 7.

## 3. Review & Gate
- Confirm `ZERO_DRIVERS`.
- Inspect `git status --porcelain` for all 8 libs and `scripts/wasm_keep_dirs.txt`.
- Read every source `git diff` (check encoding/CRLF preservation and minimality).
- Append the 8 `LEDGER:` rows to `scratchpad/readiness-c2-ledger.tsv` (never commit `scratchpad/`).
- Check `NOTES.md` files are valid UTF-8 and free of local machine paths.
- Run all 4 required repo gates:
  1. `python3 scripts/lint.py --files <changed>`
  2. `python3 scripts/lint.py --fast`
  3. `python3 -m unittest scripts/test_lint_rules.py`
  4. `python3 scripts/check_ntfs_paths.py`

## 4. Commit, Push & Verify CI
- Stage explicit paths only (one clean commit per wave on `main`).
- Push to `origin/main` (retry on transient dropped SSH connections).
- Watch CI with `PATH="$HOME/.local/bin:$PATH" bash ~/.cache/lpc-scratch/ci_wait.sh` until both `Lint` and `Deploy mudlib site to Pages` succeed.
- Confirm `git show origin/pages-state:last-published-sha` matches `HEAD`.
  - Note: if Pages deploy hits GitHub's `syncing_files` timeout on the ~2.8 GB artifact, do not endlessly rerun the same commit; the next wave push self-heals it.
- Prepend a wave summary to `scratchpad/librarian-next.txt`.
