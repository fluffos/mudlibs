# `agents/` — Agent Templates

Each subdirectory `agents/<name>/` defines a self-contained agent. For a dynamic agent like the Librarian, all you need is `SOUL.md` plus an uncommitted global journal — everything else is decided dynamically from live repository state, issues, and CI.

## Included Agents
- `agents/librarian/` — **Librarian**, the preservation and readiness agent for `fluffos/mudlibs` (`SOUL.md`; global journal in `scratchpad/librarian-next.txt`).
- `agents/seo/` — **SEO watch agent** (`SOUL.md`, `template.json`, `daily-watch.md`).
