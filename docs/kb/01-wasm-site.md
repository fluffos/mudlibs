# KB 01 — WASM, site pipeline, admin seeding (§1)

## 1. WASM — the primary target

### 1.1 What WASM mode is

The driver compiles to WebAssembly (`build-wasm/src/fluffos.{js,wasm}`).
The mudlib lives in an in-memory filesystem, and connections are
in-process (`wasm_console_connect()`/`fluffos_input()`). The Pages site
(`.github/workflows/pages.yml`, `scripts/build_site.sh`,
`pack_lib_zip.sh`, `write_play_page.sh`, `gen_site_index.py`) packs every
lib for click-to-play. After any push that touches this pipeline, watch
the Actions run and fix failures until it's green.

Build steps (once per machine). The emsdk version is pinned in
`~/src/fluffos/.github/actions/build-wasm/action.yml`:
```
cd ~/.local/opt/emsdk && ./emsdk install <pinned> && ./emsdk activate <pinned>
source ~/.local/opt/emsdk/emsdk_env.sh   # per shell; don't pipe it (a subshell drops PATH)
cd ~/src/fluffos && tools/wasm/build-deps.sh PREFIX=/opt/wasm-deps
cmake --preset native-tools && cmake --build --preset native-tools -- -j8
emcmake cmake --preset wasm && cmake --build --preset wasm -- -j8
```
Gotcha: `build-deps.sh`'s ICU data step needs
`LD_LIBRARY_PATH=$WORK/icu/source/build-host/lib`. Check that all three
ICU `.a` files exist before building the driver.

### 1.2 Testing a lib under WASM

```
node scripts/wasm_client.js ~/src/fluffos/build-wasm/src libs/<slug> \
    --timeout 20 --idle 1.0 --send "" --send "look" --send "quit"
node scripts/wasm_boot_check.js <site/slug> <site/_driver>   # packed bundle
```
- The second argument is the lib **root** (the dir containing
  `config.fluffos`), not `work/`.
- `fluffos_tick()` needs a monotonic clock that starts near 0. Passing
  `Date.now()` replays 100 catch-up ticks at once.
- The harness must recreate the full nested shape of `log/` and other
  runtime dirs. Many old "WASM-only" failures were missing dirs.
- A filename with invalid UTF-8 bytes crashes the harness's `copyDir()`
  (`ENOENT … scandir` with `�` in the path). Find such names with a
  Python walk (`name.encode('utf-8')` raises). Rename them to ASCII
  placeholders; they are never real source. Check redundant backup trees
  inside `work/` too.
- Some libs deliberately disconnect and tell you to reconnect (staggered
  preload gates). Pass `--reconnect-on-disconnect` for those. Leave it
  off by default.

### 1.3 Known WASM gaps and policy

Mudlib-side guards are encouraged. WASM playability outranks
byte-preserving the original behavior.

- **(a) `query_ip_number()` / `resolve()`: fixed in the driver.** WASM
  returns `"127.0.0.1"` / `"localhost"`, and `resolve()` succeeds on the
  next tick. Don't add mudlib workarounds for IP-format or `resolve()`
  crashes. A lib marked `limited` for an IP reason should be re-tested.
- **(b) Loopback-allow patch (standard, fail-closed).** Short-circuit the
  top of each ban, site, and per-IP throttle gate that `logind` actually
  calls:
  ```lpc
  string ip = query_ip_number(ob);
  if (ip == "127.0.0.1" || ip == "::1" || strsrch(ip, "127.") == 0) return 0;
  ```
  **Never** treat a malformed, empty, or non-string IP as loopback; that
  is fail-open. If you find `!stringp(ip) ||` or `sscanf(...) != 4` in an
  "is local" test, tighten it. Record the patch in `NOTES.md`.
- **(c) No `sockets`/`db`/`ffi`/`pcre`/`crypto`/`async`/`compress` in
  WASM.** Guard these shapes on sight:
  - `DNS_MASTER->query_muds()` or a mirror-site check in `logind`: wrap
    in `if (find_object(DNS_MASTER))`; absent means skip.
  - The ES2 `Mud_name()` macro (`include/net/macros.h`, 70 libs) calls
    `DNS_MASTER->query_mud_name()` unguarded, so the first emote or
    channel line that prints `name(id@MUD)` loads `dns_master` natively
    and raises under WASM. If `logind` gates on `query_doing_end()`, a
    `dns_master` with a bad port (a decompiled MudOS `get_config(14)`,
    §7.89) loads but never finishes, and every later connection is told
    the site is syncing (`longyunmeng_binary`). Guard the macro, and any
    copy expanded in `channeld`: `find_object(DNS_MASTER) ?
    DNS_MASTER->query_mud_name() : "<the mud's name>"`.
  - A `VERSION_D->is_version_ok()` gate (中华英雄/终极地狱 lineage): guard
    with `find_object(VERSION_D) &&`; absent means allow. The `closed` daemon's `heart_beat()` of fyzfqyy, shenmo, tybxjh, wlhd, xo_final and yxjh
    calls it with no version daemon in the lib at all: one `couldn't find object '/adm/daemons/versiond'` a second while anyone is in closed-door cultivation (2026-10-20).
  - `MESSAGE_D->find_chatter()` in `check_ok()`. MESSAGE_D can't compile
    under WASM, so the unguarded call drops every login. Guard it with
    `find_object`.
  - `resolve()` inside a security daemon's `create()`: initialize state
    before any network call.
  - ident/port-113 lookups: wrap them in `catch()`.
  - Raw `socket_*` calls in **simul_efun** are boot-fatal (`ds386`).
    Check simul_efun first in any new WASM pass.
  - zlib is absent, and GBK/BIG5 `string_encode` raises.
- **(d) No pcre.** If simul_efun uses regex efuns, rewrite them in plain
  LPC, `#ifdef` a fallback, or pass ANSI through unchanged (`zsdsj`).
- **(e) Bypass legacy connection-time gates.**
  - `uptime() < N` startup-grace gates: the harness connects instantly,
    so the gate always fires.
  - Per-IP registration throttles.
  - Wizard-only-loopback gates that block the literal `"new"` keyword:
    exempt the keyword narrowly. If `logind` calls the gate again with the chosen id (a new name, every
    later visit), the keyword exemption is not enough: every ordinary id is refused from loopback and
    the site's visitor never registers (sjshv150, 2026-10-20: `sited.lpc` `is_valid()` now returns 1
    for loopback, as sje / sjshv2578bb / sanjieshenhua do; the survey row was `closed`).
  - Keep in-game timers: quit-retention windows, save gates, cooldowns.
  ```lpc
  if (query_ip_number(ob) != "127.0.0.1" && uptime() < 30) { ...original... }
  ```
- **(f) A bare `call_other()` on a compilable but non-resident object can
  silently kill the calling function under WASM.** Natively it
  auto-loads. Fix the reproducing site only:
  `if (!find_object(X)) catch(load_object(X));` (`nt7`'s `TIME_D`).
- **(g) WASM ICU has no GBK converter.** A `set_encoding("gbk")` call
  while drawing a login menu kills the connection before the name prompt
  (`fy2005`). Wrap it as `catch(set_encoding("gbk"))` and stay on utf-8.
  See §8.7.

### 1.4 WASM triage playbook

`libs/<slug>/meta.json` `wasm_status` is the only per-lib status.
`gen_site_index.py` re-runs `assemble_numbering.py` and derives the
badges from it. `scripts/wasm_status.json` is an output artifact. It can
lag the live site, so refresh it rather than trusting it.

For each lib that isn't `playable`:
1. Reproduce with the lib's documented login. Read the full transcript
   and the driver output.
2. Classify against §1.3. If nothing matches, check whether it reproduces
   natively.
3. Fix, then re-run the full flow: Chinese name → `look` → `score` →
   `quit`.
4. Update `meta.json`, `NOTES.md`, and the README table.

Known one-offs: `xo` hangs at world entry under WASM only;
`xajhxo`'s finalization is timing-flaky under the harness.

**Site/SEO facts (updated 2026-12-04):**
- English is the default (`/`, `x-default`). Chinese is at `/zh/`.
  `/en/` and `/cn/` are aliases.
- Analytics: GA4 property `fluffos.info` (`properties/567412681`, Measurement ID `G-DZL36HE5PY`) is injected async (`gtag.js`) across `mudlibs.fluffos.info` (`/`, `/zh/`, per-lib hubs, `play.html`) and `www.fluffos.info` (via `@docusaurus/preset-classic` `gtag` in `fluffos/fluffos`); `scripts/seo_metrics_snapshot.py` segments GA4 metrics by `hostName`.
- Lib pages:
  - `/<slug>/` is the canonical hub; `/<slug>.html` is an HTTP 200 SEO alias that canonicalizes back to `/<slug>/`, while `/<slug>/info.html` is a lightweight meta-refresh redirect stub to `/<slug>/` (replacing the earlier 26 KB duplicate page that cannibalized `/discworld/`, `/ds386/`, and `/lima/` in Google's index).
  - `RENAMED_SLUG_REDIRECTS` in `scripts/gen_site_index.py` emits lightweight redirect stubs at `/<old_slug>/{index.html,info.html,play.html}` for the 40 slugs shortened in `026b367e4d0` (so external links and pre-rename search results like `/xiyangzaixian3/` redirect cleanly to `/xyzx3/`).
  - `/<slug>/play.html` carries its own canonical, leaves `#errorModalTitle` empty at rest (so crawlers never index a hidden `Driver crashed` heading as a Soft 404), and pre-populates `#bootDesc` + `#infoDocs` with static game description prose and links back to `/<slug>/`.
  - `/<slug>/llms.txt` exists for every bootable lib.
  - Hub/alias root-relative links: `build_site.sh` copies `/<slug>/index.html` to `/<slug>.html`, and GitHub Pages serves `<slug>.html` at both `/<slug>.html` and extensionless `/<slug>` (HTTP 200 without redirect). Per-lib hub HTML MUST use root-relative links (`/<slug>/play.html`, `/<slug>/llms.txt`, `/<slug>/<slug>.zip`)—never bare relative filenames, which 404/misresolve at root depth (enforced by `verify_site_publish.py` and `seo_telemetry.py`).
  - Per-lib `NOTES.md` lazy-loads on `<details>` toggle (keeping inline HTML focused on game content instead of 60–165 KB compiler logs); `sitemap.xml` lists canonical HTML pages only (`/`, `/zh/`, `/<slug>/`, `/<slug>/play.html`).
- **Index & curated pages:** `/english/` (Classic English Mudlibs: LPmud 2.4.5, Dead Souls, Discworld, Lima, TMI-2, Nightmare, Skylib) and `/wuxia/` (Chinese Wuxia / Xianxia Classics: 东方故事, 侠客行, 泥潭, 风云, 书剑, 笑傲江湖) provide direct `▶ Play Now` + hub links and sit in `sitemap.xml`; homepage cards (`build_catalog()` + `.meta a.play-now`) also include a direct `▶ Play` link above the card overlay.
- **Root files:** `llms.txt`, `llm.txt`, `games.json`, `robots.txt` (with `llms.txt` pointer), sitemap with `lastmod` (`/`, `/zh/`, `/english/`, `/wuxia/`, `/<slug>/`, `/<slug>/play.html`).
- Index pages are prerendered by Astro (`web/`) from `museum.json`, with supplemental search tokens only in `data-search` (combined client-side with visible card text).
- `display_name()` strips a trailing `(slug)`. The English name goes in
  an `.aka` line, not the H1.
- **Publish invariant:** `build_site.sh` overlays **every** staging file
  onto `site/`. `scripts/verify_site_publish.py` must pass; it blocks
  deploy. When you add a published URL, extend the verifier. Never
  delete it.
- **Live SEO telemetry & 4-hour optimization loop (two layers — do not merge them):**
  1. CI publish invariant above = the *artifact* is coherent.
  2. `scripts/seo_telemetry.py` = the *live origin* still serves
     `mudlibs.fluffos.info` robots/llms/llm/sitemap/canonicals/gtag.js/hubs
     (`/`, `/zh/`, `/english/`, `/wuxia/`, `/lima`, `/lima.html`, `/lima/info.html`, `/lima/play.html`, `/xiyangzaixian3/`, `/tmi2/`, …),
     a sitemap sample, `www.fluffos.info` health (`/`, `/zh-CN/`, `robots.txt`,
     `llms.txt`, `sitemap.xml`, `zh-CN/sitemap.xml`, plus soft warnings for
     `/llm.txt`, sitemap hygiene, and legacy redirects), and search/AI crawler
     bot UAs (`Googlebot`, `GPTBot`). `scripts/seo_metrics_snapshot.py` (run via
     `uvx --from mcp-search-console python scripts/seo_metrics_snapshot.py`)
     uses the non-expiring service account
     `~/.config/gsc/service_account_credentials.json` to capture GA4
     (`properties/567412681`, `G-DZL36HE5PY`: realtime/24h/7d traffic,
     top pages, host-filtered `play.html` share, sources) plus Search Console
     (`sc-domain:fluffos.info`: 28d vs prior 28d clicks/impressions/CTR/pos,
     low-CTR query opportunities, sitemaps, and 6 canary URL inspections
     including `discworld`, `ds386`, `lpmud245`) and appends deltas to
     gitignored `scratchpad/seo-metrics.jsonl`. A 4-hour daemon schedule
     (`0 */4 * * *`) runs both checks to catch regressions and ship at most
     one evidence-backed traffic improvement per wake (without churn commits
     while waiting on Googlebot recrawls; downshift to daily/weekly once
     indexing stabilizes). A green CI build does not prove Google can
     fetch or rank the site.

### 1.5 Admin account seeding

Every lib gets an admin account `fluffos` / `Mud@2026`:
1. Register it through the normal flow.
2. Grant it admin through the lineage's own mechanism. Prefer editing
   data (wizlist file, `securityd` save, `(admin)` status) over code.
3. Verify with a real `update <path>`. A `(admin)` banner is not proof.
4. Commit the seed and document it in the lib's README ("管理员账号 /
   Admin account").

Traps:
- **Rank granted but the write ACL is empty.** Century/`adm/single`
  libs keep a separate `trusted_write` table. Seed that too
  (`sanjieshenhua`).
- **The hardcoded bootstrap id is already taken by a real archived
  player.** Add a parallel `set("wiz_status/fluffos","(admin)")` line next
  to it, and never touch the original player (`hy2002`).
- **`wiz_status` is declared `nosave`.** Assign it in `create()` after
  any `restore()` (`nt1`).
- **Dead Souls lineage.** Creator status comes from the save-file
  directory. Add `fluffos` to every `secure/cfg/groups.cfg` line,
  register normally, then with the driver stopped move
  `secure/save/players/f/fluffos.o` to `secure/save/creators/f/`
  (`riftsds`).

### 1.6 Site packing and deploy (zip-based, 2026-09-02)

- **One zip per lib.** Each lib's playable zip is also its download zip
  (`/<slug>/<slug>.zip`, built by `make_source_zips.sh` via
  `pack_lib_zip.sh`). A zip depends only on its lib tree and those two
  scripts, so an edit to the shell or the driver never forces a
  corpus-wide repack.
- **Loading.** `web_shell_override/zip-loader.js` parses the zip and
  calls `Module.FS.writeFile` in `preRun`. Decompression runs in a pool
  of `zip-worker.js` Web Workers sized to `hardwareConcurrency`. The
  corpus median is about 9.9k files and the max about 72k, so main-thread
  decompression took over a minute. Test loader changes against a large
  real lib.
- **Compressed saves (`*.o.gz`) never work on the site.** The WASM driver is
  built without zlib, so `restore_object()` only looks for `<name>.o`, and
  `make_source_zips.sh` drops `*.gz` anyway. A seed stored compressed
  (Discworld's admin `save/players/f/fluffos.o.gz`, `secure/bastards.o.gz`)
  is missing for every visitor: the documented admin password fails or the
  account does not exist, and `Failed to restore bastards.` prints at login.
  Store seeds as plain `.o` (`gzip -d`, byte-identical): the native driver
  reads `.o` when no `.o.gz` exists, and its own later compressed save just
  replaces it. Do not un-exclude `*.o.gz` in the packer (that made the login
  ask for a password it could not check). Detection: `git ls-files
  'libs/*/work/*.o.gz'`; check the inner encoding (a GBK lib's `.o.gz`
  escaped `convert_lib.sh`).
  Natively a `.o.gz` also shadows the plain `.o` the object writes with
  `save_object(file)`: the xkx-family wizard boards reverted to the 1996
  snapshot on every reboot (12 libs, `data/board/{wiz,towiz}_b`), while the
  archive's `.o` beside it was an unreadable binary blob.
- **Runtime directories.** The zip carries no `log/` and no empty directory.
  `zip-loader.js` creates `work/log` plus every directory
  `scripts/wasm_keep_dirs.txt` lists for the slug (`keepDirs` in the live
  `<slug>/fluffos-boot.js`). A `log/` subdirectory a lib writes into can only
  arrive that way; elsewhere a tracked `.gitkeep` also works. A lib with no
  entry looks fine to a local WASM check and still dies for every visitor
  (Foundation I: the new-character prompt logs to `/log/secure`). Add entries
  with `python3 scripts/gen_keep_dirs.py --merge <slug>...` (seconds). Never
  run it bare to "refresh" the file: a full replace forgets every directory
  the local tree no longer has (it dropped 9.5k lines at once on 2026-10-03),
  and the committed file is not slug-sorted because onboarding commits
  appended their own blocks, so the tool edits blocks in place.
  A per-letter bucket (`save/players/<a-z>`) of a lib that does not make its
  directories on demand needs all 26 letters, and the scan only knows the ones
  the local tree had: `python3 scripts/lpc_keep_letters.py --apply SLUG BUCKET...`
  completes them (the Discworld libs; KB 06 section 7.315).
- **Persistence.** `persist.js` is an IndexedDB overlay of
  `/mudlib/work/data` only. `save-export.js` handles export, import, and
  reset; `safeRel()` blocks path traversal on both import and restore.
  `tab-lock.js` uses Web Locks to allow one tab per lib.

### 1.7 Per-lib client protocol adapters (ZJ / 指间MUD)

`zjdyzj`, `zjmudhell`, and `shujian3` use the `work/include/zjmud.h` crypt
handshake. `scripts/web_shell_override/zj-protocol.js` drives it:
- The lib's `logind` `create()` exports
  `js_export("zj_crypt", (: crypt(ZJKEY, $1[0]) :))` under
  `#ifdef __PACKAGE_JSBRIDGE__`.
- `index.html` exposes `window.installSessionAdapter(s)` and
  `s.lineFilter(line)`.
- `write_play_page.sh` autodetects `zjmud.h`.

State-machine rules for any future adapter:
- On a validation retry, restart the whole composite line, not just the
  failed field.
- Set state before `await`.
- Before delivering an async response, check that it's still wanted.
