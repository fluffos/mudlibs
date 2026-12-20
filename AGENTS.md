# AGENTS.md — fluffos/mudlibs

- Commit on `main` and push to `origin/main` using explicit file paths (never commit `.o` saves or runtime logs; open PRs only on `fluffos/fluffos`).
- `libs/<slug>/meta.json` is the source of truth; regenerate derived JSON with `python3 scripts/assemble_numbering.py` and empty runtime dirs with `python3 scripts/gen_keep_dirs.py`.
- Verify changes with `python3 scripts/lint.py --files <changed>`, `python3 scripts/lint.py --fast`, and `python3 -m unittest scripts/test_lint_rules.py`.
- Kill any driver process you start by exact PID (never `pkill -f`).
- Rename confirmed-unused (verified unreferenced) broken `.lpc` files to `.lpc.unused` instead of deleting or hacking around them.
- Agent templates live under `agents/<name>/`; this repo's preservation agent is `agents/librarian/` (`SOUL.md`) and its SEO watch agent is `agents/seo/` (`SOUL.md`, `template.json`, `daily-watch.md`).
