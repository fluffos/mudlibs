# `agents/` — Reusable Agent Templates

Each subdirectory `agents/<name>/` defines one self-contained, portable agent template:

- `SOUL.md` — Identity, core values, and non-negotiables for that agent.
- `template.json` — Machine-readable settings (batch/wave size, port allocation, required checks, ledger schema).
- `wave-coordinator.md` — End-to-end orchestration checklist for the agent.
- `readiness-worker.md` — Parameterized prompt template for a single-library worker (keep **one library per worker**).

## Included Agents
- `agents/librarian/` — **Librarian**, the preservation and readiness agent for `fluffos/mudlibs`.
- `agents/seo/` — **SEO & Analytics Watch**, daily telemetry, GA4/GSC monitoring, and GEO/technical SEO agent for `mudlibs.fluffos.info` and `www.fluffos.info`.

## Adding or Adapting an Agent
1. Copy `agents/librarian/` to `agents/<new-name>/`.
2. Rewrite `SOUL.md` with the new agent's name, role, and invariants.
3. Update `template.json`, `wave-coordinator.md`, and `readiness-worker.md` for the target workflow.
4. Add a single pointer line in `AGENTS.md`.
