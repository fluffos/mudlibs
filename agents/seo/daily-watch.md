# Daily SEO & Analytics Watch Runbook

Load `agents/seo/SOUL.md` and `agents/seo/template.json` at the start of every wake. Use the installed SEO skills under `$HOME/.gemini/config/skills/` (`seo-audit`, `seo-technical`, `seo-geo`, `seo-agentic`, `seo-schema`, `seo-hreflang`, `seo-sitemap`, `seo-page`) when diagnosing new issues or auditing changed templates.

## 1. Collect Live Evidence
Run in parallel:
1. `python3 scripts/seo_telemetry.py` — live HTTP, canonical, hreflang, IndexNow, CJK title/description, `robots.txt`, `llms.txt`, sitemap cleanliness, legacy redirects, `Googlebot`/`GPTBot` HTTP 200 checks, and 24 random sitemap samples.
2. `uvx --from mcp-search-console python scripts/seo_metrics_snapshot.py` — GA4 (`properties/567412681`, `G-DZL36HE5PY`) realtime/24h/7d breakdown, Search Console (`sc-domain:fluffos.info`) sitemaps, 28d vs prior 28d clicks/impressions/CTR/position, low-CTR opportunities, and the 6 canary URL inspections. Logs deltas into `scratchpad/seo-metrics.jsonl`.
3. Supplementary GA4 + GSC check:
   - GA4 `7daysAgo..today` `'Not Found'` / `404` page-title filter across both hosts.
   - GA4 top 15 `mudlibs.fluffos.info` paths and top 10 `www.fluffos.info` paths (spot-check any newly appearing extensionless or unfamiliar path with an explicit `User-Agent`).
   - GA4 top 25 `sessionSourceMedium` (track organic engines + AI assistant referrals).
   - GSC URL inspection on `spot_check_urls` from `agents/seo/template.json`.

## 2. Inspect & Decide (Anti-Thrash Rule)
- **Fix immediately:** Any `hard_fail` in `seo_telemetry.py`, HTTP 4xx/5xx on canary or top GA4 paths, broken relative/canonical/trailing-slash links, missing `G-DZL36HE5PY` tag, sitemap errors, bot UA blocks, or non-zero GA4 404 spikes.
- **Opportunistic optimization (at most ONE focused batch per wake):**
  - Low-CTR ranking queries (`impr >= 5`, `ctr < 5%`, `pos <= 25`): inspect actual query-to-page mapping and live `<title>`/`<meta name="description">`.
  - Unindexed flagship hubs after recrawl: check content depth, internal links, canonical alignment, and `llms.txt` / sitemap coverage.
  - Periodic `claude-seo` deep checks (`transport_check.py`, `sitemap_discovery.py`, `agentic_check.py`, `page_checks.py`, `preload_check.py`) after major template or doc changes.
- **Otherwise do not thrash:** If all canaries are green and metrics show no new actionable bottleneck while awaiting Googlebot recrawl or open PR merge, keep the snapshot logged, report a concise delta summary, and stop cleanly without churn commits. Downshift to weekly once indexing stabilizes.

## 3. Shipping & Verification Rules
### For `fluffos/mudlibs` (`mudlibs.fluffos.info`)
1. Test locally with `python3 scripts/gen_site_index.py --out <tmp>/staging`, mirror + `write_play_page.sh`, copy `<slug>/index.html` → `<slug>.html`, and pass `python3 scripts/verify_site_publish.py <tmp>/staging <tmp>/site`.
2. Restore `scripts/wasm_status.json` if touched incidentally; never commit `scripts/lib_numbering.json`, `scratchpad/`, `.o`, or runtime logs.
3. Pass:
   - `python3 scripts/lint.py --files <changed>`
   - `python3 scripts/lint.py --fast`
   - `python3 -m unittest scripts/test_lint_rules.py`
4. Commit on `main` using explicit file paths and push to `origin/main`.
5. Watch both `Lint` and `Deploy mudlib site to Pages` CI runs (`gh run watch <id> --exit-status`) until green.
6. Re-run `python3 scripts/seo_telemetry.py` and confirm `hard_fail=0 soft_fail=0`.

### For `fluffos/fluffos` (`www.fluffos.info`)
- Fetch `origin/master`, create a dedicated branch, build docs (`npm run build`), verify affected pages, and open a PR (never push directly to `master`).

## 4. Reporting Format
- State timestamp and delta vs. previous snapshot in `scratchpad/seo-metrics.jsonl`.
- Summarize live telemetry health, GA4 404 check, traffic/source highlights (highlighting organic search and AI assistant referrals), GSC 28d deltas & recrawl changes, and any fix shipped (or why no commit was made).
- Never print raw internal task IDs, credentials, or credential file paths.
