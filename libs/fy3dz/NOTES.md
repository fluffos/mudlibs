# fy3dz — 风云典藏版 (Fengyun "Collector's Edition")

Archive: `archives/风云III典藏版.rar` (archive #98). Byte-identical duplicate
`archives/风云III典藏版 (1).rar` confirmed via `md5sum`
(`fb4d9f21939b6a0c4be33aa37f29f581` for both) — only the primary was
processed, per AGENTS.md's "Duplicate archives" table. Port: **40090**.
Status: **done** (boots clean, full registration flow verified end-to-end
four times with real Chinese names, `look`/`score`/`quit` all confirmed).

## What this is

The archive's own `classic.txt` (a readme, GB18030-encoded) identifies this
as **风云 3.8.0** ("Fengyun 3.8.0"), an unofficial fan compilation built on
top of "风云3.7.4" ("在风云3.7.4版本的基础上添加了新收集的【风云工作室】
原创程序" — "adds newly-collected original Fengyun Workshop code on top of
the 3.7.4 base") — i.e. a "collector's edition" bundle of previously
unreleased/abandoned 风云工作室 (Fengyun Workshop) content, not an official
numbered release. Archive root nested at `fy3dcb/<mudlib>/`; the mudlib
directory itself was stored in the RAR with a **raw GBK-encoded directory
name** (bytes `b7 e7 d4 c6 b5 e4 b2 d8 b0 e6`, decoding to `风云典藏版`
under GB18030) rather than proper UTF-8 — `unrar` (UTF-8-locale-aware for
file *contents*) doesn't transcode filenames themselves, so the directory
landed on disk as mojibake. Renamed it to the correctly-decoded `风云典藏版`
before running `convert_lib.sh` (which only transcodes file *contents*, not
paths) — confirmed via `python3 -c "os.listdir(...).encode(...).decode('gb18030')"`
that this was the only such filename in the whole archive (no other
garbled paths found via a tree-wide scan for surrogate-escaped bytes).
`config.fy3`'s own `name :` field confirms **风云典藏版** as the in-game
mud name, matching both the archive's own filename and the directory name
— no slug rename needed beyond the ASCII-safe `fy3dz`.
~3,948 raw files, 3,765 after the `.c`→`.lpc` rename.

## Lineage: confirmed via diff, not assumption, before doing anything else

Per the task brief, checked this archive's core files against every
previously-shipped "风云" (Fengyun)-themed lib in this repo (`fengyun434`
#14, `fy2005` #16, `fy2` #17, `zzfy` #30, `moniHuafu` #57) **and** against
the concurrently-running sibling agent's own raw extraction for archive #97
(`fy3xd`, "风云III修订版" / Fengyun III Revised Edition) —
comparing raw `.c` files byte-for-byte (CRLF-stripped, since some copies
use CRLF and others don't) rather than trusting shared branding/title
alone:

| file | vs `zzfy` (#30) | vs `moniHuafu` (#57) | vs `fy3xd` (#97, raw, concurrent) |
|---|---|---|---|
| `adm/obj/master.c` | **identical** (0 diff) | — | **identical** (0 diff) |
| `adm/obj/simul_efun.c` | **identical** (0 diff) | 4 lines diff | **identical** (0 diff) |
| `adm/daemons/securityd.c` | 541 lines diff | 76 lines diff | **identical** (0 diff) |
| `adm/daemons/logind.c` | 499 lines diff | 854 lines diff | 389 lines diff |
| `adm/simul_efun/chinese.c` | **identical** (0 diff) | **identical** (0 diff) | **identical** (0 diff) |

This confirms two things:
1. **This is the same 风云3 engine lineage** already processed as
   `zzfy`/`moniHuafu` (archives #30/#57) — `master.c`/`simul_efun.c`/
   `chinese.c` are byte-identical or near-identical across all three, the
   same core-engine-vs-site-skin split already documented in those libs'
   own NOTES.md (each site customizes `logind.c`/`securityd.c`, the rest
   of the engine is shared).
2. **This archive is an unusually close sibling of the concurrently-
   processing #97** (`fy3xd`) specifically — `master.c`,
   `simul_efun.c`, `securityd.c`, AND `chinese.c` are ALL byte-identical
   between the two, with only `logind.c` (site banner/messages) diverging.
   "典藏版" (Collector's Edition) and "修订版" (Revised Edition) are
   evidently two different content/documentation packagings of what is
   functionally the *same* underlying `.7.4`-based 风云3 codebase, not
   independent forks. **Flagging for the cross-check the task brief
   requested**: since #97 was still mid-processing at the time this lib
   was done (its `work/` didn't exist yet, only `raw/`), a later diff
   between `libs/fy3xd/work/` and this lib's `work/` (once #97
   lands) is worth doing — any fix #97's agent found in `master.lpc`/
   `simul_efun.lpc`/`securityd.lpc`/`chinese.lpc` almost certainly applies
   here verbatim too (and vice versa), given the byte-identical raw
   starting point for those four files.

Given the confirmed engine match to `zzfy`/`moniHuafu`, every fix pattern
those two libs' own NOTES.md documented was checked directly against this
archive's actual source (not reapplied blindly) before the first boot
attempt.

## Fixes applied

1. **AGENTS.md §15h (GBK byte-range Chinese detection)** — same shape as
   every other lib in this lineage, confirmed present verbatim:
   - `adm/simul_efun/chinese.lpc`'s `is_chinese()`: GBK lead-byte range
     check (`strlen(str)>=2 && str[0] > 160 && str[0] < 255`) → CJK Unicode
     codepoint range check (`strlen(str)>=1 && str[0] >= 0x4e00 && str[0]
     <= 0x9fff`).
   - `adm/daemons/logind.lpc`'s `check_legal_name()`: byte-count bound
     (`< 2 || > 12`) halved to character count (`< 1 || > 6`) — the
     message ("必须是一到六个中文字", "must be 1 to 6 Chinese characters")
     already stated the correct character bound; removed the `i%2==0`
     even-byte-offset gate so every character position is actually
     checked instead of every other one.
   - Verified via a real interactive registration test: **four** different
     real Chinese names accepted across two driver sessions (秦风, 秋月,
     令狐冲, 任我行 — 1-, 2-, and 3-character names), each reaching the
     actual game world.

2. **AGENTS.md §15p (DNS/intermud daemon preload exclusion)**:
   `adm/etc/preload` listed `/adm/daemons/network/dns_master` — removed it
   (unreachable boot-server handshake in this sandboxed environment).

3. **AGENTS.md §15u (dormant phone-home license-check neutralized)**:
   `adm/daemons/securityd.lpc`'s `checking_status(mapping info)` is a
   circa-2000 anti-piracy check that, if a matching magic string
   (`crypt(content, "jqp5JO9YfN2Dk") == "jqp5JO9YfN2Dk"`) is ever seen in
   an inbound payload, deletes the ENTIRE mudlib (`rmhirdir("")`) and shuts
   down the driver (`shutdown(0)`). Confirmed genuinely *reachable* (unlike
   the moniHuafu instance, which was unreachable) — called from
   `adm/daemons/network/services/gtell.lpc`'s `incoming_request()`, itself
   part of the intermud/DNS subsystem gated behind `dns_master` (excluded
   above, fix #2), so unreachable in this sandbox regardless. Neutralized
   the destructive body as cheap insurance per §15u's standing guidance
   (function kept, in case anything depends on the call succeeding
   harmlessly; body replaced with a no-op).

4. **A `\bstatic\b`→`nosave` blanket-sed counterexample (AGENTS.md §3's
   `moniHuafu` precedent), found independently in THREE files here**:
   the raw archive had one real `log/static/` directory on disk containing
   `CALL_PLAYER`, `CRASHES`, `promotion`, `SUICIDE` — but `convert_lib.sh`'s
   blanket `static`→`nosave` sed rewrote the *string literal* path
   references to these files too, since they contain the bare word
   "static" as a path segment, not the keyword:
   - `adm/obj/master.lpc`: `log_file("static/CRASHES", ...)` → had become
     `"nosave/CRASHES"` (3 call sites).
   - `adm/daemons/securityd.lpc`: `log_file( "static/promotion", ...)` →
     had become `"nosave/promotion"`.
   - `cmds/std/suicide.lpc`: `log_file("static/SUICIDE", ...)` → had
     become `"nosave/SUICIDE"`.
   Confirmed via the raw pre-conversion GBK bytes (`grep -a` needed, since
   `grep` treats the GBK files as binary) that all three originally read
   `"static/..."`. Reverted all three back to `"static/..."` to match the
   real on-disk directory (no `/log/nosave/` directory exists or was
   needed). Cross-checked the whole tree for any other `"static` (opening
   quote immediately before the word) occurrence — these three were the
   only ones.

5. **Two genuine pre-existing typos found via the `lpcc_check.sh` sweep**
   (unrelated to the conversion pipeline, present in the raw archive):
   - `d/fy/npc/gangster2.lpc`'s `init()`: used `for(i=sizeof(ob)-1; ...)`
     with `int i;` never declared (only `object *ob;` was) — added the
     missing declaration. Checked for the same shape (`for(i=sizeof(ob)-1`
     with no preceding `int i` in the surrounding lines) elsewhere in the
     tree; this was the only file affected.
   - `daemon/class/bonze/rainbow-zhi/changhongjingtian.lpc`'s `perform()`:
     a multi-line `if(!target || !target->is_character() ||
     !me->is_fighting(target)` was missing its closing `)` before the
     `return notify_fail(...)` — added it. (The adjacent `"...\n"NOR`
     string-literal-immediately-followed-by-macro idiom elsewhere in the
     same statement is NOT a bug — confirmed this driver supports it via
     several dozen other passing files using the identical `"text"NOR`/
     `"text"HIR` pattern elsewhere in the lib; the *only* real defect here
     was the missing paren.)

6. **AGENTS.md §15s (message() 4th-argument type rejection)**, found via
   the lpcc sweep and confirmed reachable in real gameplay (an NPC horse
   moving into a room and triggering its `init()`): `adm/simul_efun/
   message.lpc`'s `tell_room(mixed ob, string str, object *exclude)`
   unconditionally called `message("tell_room", str, ob, exclude)` — when
   called with only 2 args (the overwhelmingly common case, e.g.
   `d/qianfo/tanghuai.lpc`'s `init()`), `exclude` defaults to `int 0`,
   which this driver's `message()` efun rejects at the VM dispatch level
   ("Bad argument 4 to EFUN message() Expected: object, array, Got:
   int(0)") even though `f_message()`'s own C++ body would tolerate it
   internally (confirmed by reading `efuns_main.cc` — the rejection
   happens in `interpret.cc`'s generic per-efun argument-type check, a
   layer earlier than `f_message()`'s own lenient switch). Fixed with
   `exclude || ({})`. Checked the other functions in the same file
   (`message_vision`, `shout`, `write`, `say`) for the same pattern:
   `shout()`'s `message("shout", str, users(), this_player())` has the
   same theoretical exposure if `this_player()` were 0, but its only
   caller (`cmds/std/shout.lpc`, a player command) guarantees a live
   player context, so left as-is (verified, not just assumed).

7. **AGENTS.md §8e (`tail()` is not a real efun)**: `cmds/adm/tail.lpc`
   (an admin-only, non-preloaded command) called bare `tail(file)`.
   Reimplemented in plain LPC per the catalog's own snippet
   (`read_file`+`explode`+slice-last-N-lines+`write`). First attempt
   forward-referenced the new helper from `main()` before its definition
   (AGENTS.md §8b) — the lpcc sweep caught it as `Undefined function
   do_tail_lpc`; fixed with a forward declaration.

## What was confirmed NOT needed (checked directly, not assumed)

- **§4** (lazy security-daemon `load_object` in `valid_read`/`valid_write`
  recursing to a stack overflow): `master.lpc`'s `valid_write` already
  guards with `find_object(SECURITY_D)` and never calls `load_object`
  there; `valid_read` is unconditionally permissive (`return 1;`). No
  recursion risk present.
- **§7** (missing `get_root_uid()`/`get_bb_uid()`): both already defined
  in `master.lpc`, returning `ROOT_UID`/`BACKBONE_UID`.
- **§8c** (`valid_read`/`valid_write` clobbering the caller with
  `this_player()`): `securityd.lpc`'s `valid_write` uses `geteuid(user)`
  directly, no unconditional `this_player()` override.
- **§8d/§15o** (`get_include_path()` for local per-directory headers):
  all `#include <x.h>` references in this lib resolve to real files under
  the global `/include` tree (`ansi.h`, `dbase.h`, `weapon.h`, `armor.h`,
  `command.h`, `origin.h`, `condition.h`, `move.h`, `name.h` all confirmed
  present there) — no local-directory-header case exists, so no
  `get_include_path()` override was needed.
- **§8f** (`TYPE * a, b;` array-modifier-doesn't-propagate): several
  matches found (`object *inv, me, room;` etc.) but every one checked was
  intentional — the un-starred trailing variables are genuinely assigned
  scalar values (`this_player()`, `find_object()`) a few lines later, only
  the first variable is ever assigned an array. Not the Dead Souls bug.
- **§15** (nitan-family shared-simul_efun-dbase architecture bug): this
  lineage already has a real, local `feature/dbase.lpc` with genuine
  per-object `set`/`query`/`delete` methods (inherited via `F_DBASE`),
  confirmed by reading the file directly — not the bare-simul_efun-call
  storage pattern.
- **§15ae** (`private nomask` command-hook breaking `add_action`
  dispatch): `feature/command.lpc`'s `command_hook` is declared `nomask`
  only, no `private` — confirmed via direct read before the first boot
  attempt, and empirically via four successful post-login `look`/`score`
  tests.
- **§15ag** (`ed_start`/`ed_cmd`/`query_ed_mode` don't exist on this
  driver build): zero occurrences anywhere in the tree.
- **§15ar** (`commandd.lpc`-style dead `sscanf(".c$")` pattern): no
  `commandd.lpc` exists in this lineage; the equivalent `adm/daemons/
  cmd_d.lpc`'s `rehash()` uses `sscanf(cmds[i], "%s.lpc", cmds[i])` —
  already correctly matching post-rename, having been auto-fixed by
  `convert_lib.sh`'s literal-`.c"`-reference sed pass (confirmed the
  original read `"%s.c"`).
- **§15ai** (a second gate calling `shutdown(1)` once `dns_master` is
  excluded): no `DNS_MASTER` reference anywhere in `logind.lpc`, and no
  `shutdown(1)` call anywhere in the login/registration path.
- **§15l** (`master.lpc create()` destructing `SIMUL_EFUN_OB`): `create()`
  here is a single harmless `write()` line, no destruct/reload dance.
- **§15ao** (a `switch` with only `default:`): `master.lpc`'s `connect()`
  takes no arguments and has no `switch` at all.
- **§15x** (hardcoded `MUD_PORT` mismatch): no such constant defined or
  dispatched on anywhere in this lib.
- **§15m** (unguarded `restore()` on stale/corrupted save data crashing a
  daemon's `create()`): `chinesed.lpc`'s and `emoted.lpc`'s `data/*.o` save
  files both parse as valid UTF-8 with the expected leading `#/path` header
  comment (standard `save_object()`/`restore_object()` format); no crash
  observed on any of the four boots run this session.
- **ftpd's `#include <flock.h>` (§15ai's note)**: `ftpd` is not preloaded
  and not referenced anywhere reachable; not excluded since it was never a
  risk to begin with.

## Known remaining issues (not fixed, real archive content gaps or
genuinely dead legacy code — not driver-compat bugs)

- **4 bulletin-board objects reference rooms that don't exist anywhere in
  this archive** (§13-shaped, confirmed via `find` — the directories
  simply aren't present): `obj/board/wizard_b` → `/d/wiz/hall`,
  `obj/board/paiboard` → `/u/residence/xiaoqi`, `obj/board/query_b` →
  `/d/wiz/entrance`, `obj/board/wizard_j` → `/d/wiz/jobroom`. None of
  these boards are preloaded, so this is pure lpcc-sweep noise, not a
  live gameplay defect.
- **9 legacy standalone network-service daemons under `adm/daemons/
  network/`** (`ms`/mail server, `userid`, `pingtcp`, `name_server`,
  `mail_serv`, `netmail`, `telnetd`, `pingd`, `inetd`) fail to compile —
  each needs headers (`config.h`, `mailer.h`, `daemons.h`, `uid.h`, etc.)
  that don't exist anywhere in this archive. None are preloaded; the only
  other references to their paths anywhere in the tree are inert macro
  *definitions* in `include/net/daemons.h`/`telnet.h` (path constants,
  never actually `load_object()`/`call_other()`'d). A genuine pre-existing
  incompleteness in the original archive (this whole intermud-mail/telnet
  subsystem was apparently never fully wired up even in period), not
  something our pipeline broke.
- **`/adm/simul_efun/object` lpcc-sweep failure** ("Invalid simulated
  efunction override" on its `efun::destruct()` line) is a pure §6b/§14
  sweep artifact — this file is `#include`d into `simul_efun.lpc`, not
  loaded standalone, so `main_file_name()` reports the fragment itself
  instead of `SIMUL_EFUN_OB` only when `lpcc` compiles it in isolation.
  Confirmed via `grep` that this exact error string never appears in the
  real driver boot's `debug.log` across any of the four test sessions.

## lpcc_check.sh results

Final sweep: **3750/3765 pass (99.6%)**. The 15 remaining failures are
exactly the "known remaining issues" above (4 missing-room boards + 9
dead network daemons + 1 sweep-only `#include`-fragment artifact + the
`/cmds/adm/tail` reimplementation is now passing, not counted as a
failure — see the fix list above). Started at 18 failures before the
gangster2/changhongjingtian/tail.lpc fixes (§ fixes 5 and 7 above),
reduced to 15 (all content-gap/dead-code, none driver-compat bugs).

## How to run

```
cd libs/fy3dz
~/src/fluffos/build-debug/src/driver config.fluffos
python3 ../../scripts/mudclient.py 127.0.0.1 40090 --timeout 25 \
  --send "yourid" --send "y" --send "你的中文名" --send "m" --send "0" \
  --send "look" --send "score" --send "quit"
```
(`--send` sequence: English id (3-10 lowercase letters) → `y` to confirm
new-character creation → a real Chinese name (1-6 characters) → `m`/`f`
for gender → `0`/`1`/`2`/`3` to pick 汉/苗/满/蒙古 nationality — no
password step exists in this lib's registration flow, confirmed by reading
`logind.lpc`'s full `input_to` callback chain rather than assumed from
prompt text, per the task's standing "read the actual callback" guidance.)

Verified across four full registration + `look` + `score` + `quit`
sessions this pass, with names 秦风 / 秋月 / 令狐冲 / 任我行 — all reached
the correct nationality-specific starting room, all `look`/`score` output
rendered correctly, all `quit` cleanly dropped inventory and disconnected.
Zero real errors in `debug.log` across all four sessions (only benign
compile warnings: "Illegal to declare nosave function" from `nosave`
functions -- §3's own footnote that this warning is harmless -- and
"Unused local variable").

## Re-verification pass: driver rebuild + LPC formatter + WASM build

- **Formatter**: `format-corpus.mjs` over all 3765 `.lpc` files; 3741
  reformatted, 2 unchanged, 22 refused (self-check `errors`, expected).
- **Native retest against rebuilt driver**: clean, zero fixes needed.
  Full registration + `look`/`score`/`quit` re-verified with a fresh
  real Chinese name (任我行/一灯), zero debug.log errors.
- **WASM test — 1 WASM-specific bug found + fixed** (does NOT reproduce
  natively, confirmed by re-testing the unpatched code natively first):
  `adm/daemons/securityd.lpc`'s `create()` called `resolve(
  query_host_name(), "resolve_callback")` — pure decorative intermud
  housekeeping — as its FIRST statement, before allocating the
  `wiz_status` mapping used by `get_status()` (called on every single
  login via `wizhood()`). Under WASM there is no DNS resolver
  (`*resolve: DNS resolver is not available`, one of the documented
  no-sockets-package WASM restrictions), and since that error was
  uncaught inside `create()` itself, it aborted the rest of the
  function — `wiz_status` was left permanently un-allocated (`0`), so
  every subsequent login crashed with `*Value being indexed is zero.`
  in `get_status()`. Fixed by reordering `create()` to build
  `wiz_status` first and wrapping the `resolve()` call in `catch()` as
  a second layer of defense — this is a different, non-blocklisted
  WASM restriction than the documented `query_ip_number()` IP-format
  issue (see AGENTS.md), so it was fixed rather than just documented.
  Re-verified clean both natively (no regression) and under WASM: full
  registration with a real Chinese name (令狐冲), `look`, and `quit` all
  completed with zero errors, boots+plays fully under WASM now.

## WASM-enablement pass (loopback / admin seeding)

- **Loopback ban bypass** (§1.3b): `adm/daemons/band.lpc` `is_banned()`
  (~line 52) — short-circuit for non-string / empty / `127.0.0.1` /
  `localhost` / `127.`-prefix. NOTE: in this snapshot `is_banned()` has
  NO live caller in the login chain (unlike sibling `fy3xd`,
  whose logind calls it) — patched for consistency in case it gets
  re-wired.
- **Uptime gate / anti-flood throttle**: none found.
- **Admin account** (§1.5): `fluffos`, display 浮浮, status `(admin)` via
  `fluffos (admin)` appended to `/adm/etc/wizlist`. **Deviation: this
  lineage snapshot has NO password step at all** (registration asks only
  id/中文名/gender/ethnicity; re-login asks only a y/n confirm) — so the
  standard `Mud@2026` password does not apply. Verified re-login +
  `update /adm/daemons/combatd` → 成功.
- **Retest**: fresh normal registration (秦风) works, `look`/`score` OK,
  test char saves removed. Pre-existing content error (unrelated to this
  pass): `/u/guanwai/shop` create() errors when an NPC wanders into it.
- **Fail-closed retrofit** (2026-07-24 security correction): the loopback
  check(s) above originally also treated an empty/non-string IP as
  loopback (defensive fallback for the then-broken `query_ip_number()`).
  Since the driver's IP-reporting bug is now fixed upstream (WASM
  reports a clean `127.0.0.1` like native), that fallback was removed —
  loopback is now strictly `stringp(ip) && (ip=="127.0.0.1" ||
  ip=="::1" || ip[0..3]=="127.")`; anything unparseable/empty is
  untrusted/remote and goes through the original gate logic. Retested:
  fluffos login + `look`/`quit` still clean over loopback.
- **Save files to force-add** (untracked, NOT gitignored):
  `libs/fy3dz/work/data/user/f/fluffos/fluffos.o`,
  `libs/fy3dz/work/data/login/f/fluffos/fluffos.o`.

## 深度功能测试 / Deep functional test (AGENTS.md §10.7, round two)

One continuous native session (native driver, `scripts/mudclient.py`),
following the lib's own `doc/help/newbie.txt` as the intended test path
(拜师 via `apprentice`, `learn <skill> from <master> with <potential>`,
`fight` for safe sparring, `list`/`buy` for shop purchases). Several real
Chinese-name test characters registered across the session (沈风/曲阳/
林风/北斗), landing correctly in nationality-specific start zones (汉族
→ 凤求凰客栈; 苗族 → 沉香镇/沉香南宫). `look`/`score`/`i`/`hp` all
correct at every state change.

### Bugs found and fixed

1. **`file_owner()` path-depth off-by-one — confirmed live instance of
   AGENTS.md §7.26**, `adm/simul_efun/object.lpc`. The original
   `sscanf(file, "/u/%s/%s/%s", dir, name, rest) == 3; return name;`
   returned the SECOND segment after `/u/` (e.g. `"npc"` for
   `/u/guanwai/npc/petowner.lpc`) instead of the wizard's own directory
   name — correct only for the rare exactly-2-levels-deep case. Every
   compile diagnostic (even a harmless "Unused local variable" warning)
   on nested `/u/` content (the normal case — `npc/`, `obj/` subdirs)
   made `master.lpc`'s `log_error()` write to a bogus path
   (`/u/n/npc/log`), throwing `*Wrong permissions for opening file ...
   for append. "No such file or directory"` — caught by the driver so
   nothing crashed visibly, but spammed `debug.log` with a real error on
   ordinary lazy compiles (reproduced live: any command that triggers a
   fresh compile of `/u/guanwai/npc/*` or `/u/guanwai/obj/*` content,
   e.g. an NPC wandering there, or an admin `update`). Fixed per §7.26's
   own established pattern: capture only the first segment after `/u/`
   (`sscanf(file, "/u/%s/%s", name, rest) == 2; return name;`).

2. **NEW bug class: `user_path()`/`user_cwd()` assume a letter-sharded
   wizard-directory layout that this archive's `/u/` tree never had**,
   `adm/simul_efun/path.lpc`. `user_cwd(name)` returned `"/u/" +
   name[0..0] + "/" + name` (e.g. `/u/g/guanwai/`, the ES II-family
   letter-sharding convention seen elsewhere in this project), but this
   archive's actual `/u/` tree is flat (`/u/guanwai/`, `/u/palace/`,
   etc.) — confirmed present in the RAW, pre-conversion archive too
   (`raw/fy3dcb/风云典藏版/u/` has the same flat layout), so this is a
   pre-existing mismatch in the original code, not something the
   conversion pipeline introduced. Only 3 call sites lib-wide
   (`cmds/adm/cd.lpc`, `adm/obj/master.lpc`'s `log_error()`,
   `path.lpc` itself), both wizard/admin-facing: bare `cd` (no
   argument) resolved to a directory that never exists for EVERY
   wizard (`没有这个目录。`), and — chained with bug #1 above — even
   after fixing `file_owner()`, `log_error()` still failed one level
   further down (`/u/g/guanwai/log` instead of `/u/guanwai/log`) until
   this was also fixed. Fixed by dropping the letter-shard segment:
   `return ("/u/" + name);`. Verified live after a fresh driver
   restart: `update /u/guanwai/npc/petowner` now recompiles cleanly
   with zero `debug.log` errors, and `cd ~guanwai` correctly resolves
   to `/u/guanwai/` (bare `cd` for `fluffos` itself still reports "没
   有这个目录" — expected, since the seeded admin account has no real
   `/u/fluffos/` wizard-content directory of its own, not a bug).
   **Likely affects other ES II-lineage siblings with a flat `/u/`
   archive layout** — worth a quick `ls u/` + grep `user_cwd\(` check
   on `fy3xd` (confirmed byte-identical `master.c`/
   `simul_efun.c`/`securityd.c`/`chinese.c` to this lib per the lineage
   table above) and the other 风云3 siblings.

3. **`cmds/usr/save.lpc`'s unguarded `environment(me)->query(...)` —
   same class as the already-fixed AGENTS.md §7.14 instance in
   `cmds/usr/quit.lpc` (same lib, explicit code comment there credits
   "Same fix as fy2qh/fy2")**. The `save` command's
   `valid_startroom` check dereferenced `environment(me)` without a
   null guard; `quit.lpc`'s sibling call site already carries the
   defensive `if (environment(me))` guard for the identical
   post-registration-race class, but `save.lpc` was missed. Added the
   same guard (`if (environment(me) && environment(me)->query(...))`).
   Not independently reproduced live (the race window is narrow and
   this lib's `enter_world()` has no intervening `input_to` pause that
   would make it easy to hit), but the fix is cheap, safe, and directly
   mirrors an already-established, already-fixed pattern in the exact
   same file tree — applied proactively per AGENTS.md's own "port to
   every sibling immediately" guidance, scoped here to a sibling call
   site within the SAME lib rather than a different lib.

### Confirmed working (no bug)

- **Safe-sparring mechanism**: the `fight` command (documented in its
  own `help fight`: "这种形式的战斗纯粹是点到为止，因此只会消耗体力，
  不会真的受伤" — pulls punches, costs stamina only, no real injury).
  Traced into `adm/daemons/combatd.lpc`: `receive_wound()` (real injury)
  only fires when `me->is_killing(victim) || weapon` is true; a bare
  `fight` never sets `is_killing`, so damage only depletes `kee`
  (stamina) and the match auto-stops at 50% kee on either side. Verified
  live against 寒梅先生 (a "peaceful"-attitude NPC near the start zone,
  reachable from `fqkhotel` via one `west`) — full HP/kee/gin/sen intact
  after a full exchange, "结果没有造成任何伤害" (no damage resulted) on
  the received hits. Note: `accept_fight()` (`std/char/npc.lpc`) always
  refuses for `"friendly"`-attitude NPCs (confirmed against `npc/waiter`
  and the 黄衣卫 guards — "在下怎麽可能是小兄弟的对手？") — pick a
  `"peaceful"`- or unlabeled-attitude NPC for the safe-spar test, not a
  friendly shopkeeper.
- **Organic sect-join + skill-learning path**: `apprentice master jin`
  (荆无命, 金钱帮/Money Gang, reachable from `fqkhotel` via
  west/south/west/west/south/south) worked exactly per `attempt_apprentice()`
  → `recruit` → `recruit_apprentice()`; `score` correctly updated title
  to "金钱帮第三代弟子" with "你的师父是荆无命". `learn move from master
  with 10` (exact syntax required — bare `learn move` just prints the
  format string) correctly deducted 10 潜能/consumed 精力, and `skills`
  showed the new skill at level 1. No sect-join shortcut/admin command
  found elsewhere to cross-check against (per §10.7 item 4) — the
  organic NPC path is confirmed to be the only route in this lib.
- **Net-dead handling, prompt reconnect**: `obj/user.lpc`'s `net_dead()`
  does NOT void-park the player (no `VOID_OB` move at all — structurally
  immune to the AGENTS.md §7.20 bug class) — it just flags `netdead`,
  schedules a `user_dump` force-quit `call_out` at `NET_DEAD_TIMEOUT`
  (900s), and leaves the player body in place. A prompt reconnect
  (disconnect without `quit`, immediately reconnect with the same id)
  correctly hit `reconnect()`, which cancels the pending `user_dump` and
  restores the SAME room/state with zero loss — verified live (character
  `北斗` disconnected then promptly reconnected at `沉香南宫`, `score`
  unchanged).
- **`tell_room()` 2-arg wrapper bug (§7.12)**: `user_dump()`'s
  `DUMP_NET_DEAD` branch calls the 2-arg form
  (`tell_room(environment(), "...")`); confirmed the lib-wide fix
  documented above (fix #6 in the original pass, `exclude || ({})`) is
  in effect, so this specific call site is NOT vulnerable to §7.12's
  crash shape.
- **Quit-time `environment(me)` guard (§7.14)**: `cmds/usr/quit.lpc`
  already carries the defensive guard (see bug #3 above for the sibling
  gap this pass found and fixed in `save.lpc`).
- **Admin account**: re-verified `fluffos`/`(admin)` login and
  `update /adm/daemons/combatd`-equivalent access still work against the
  rebuilt driver (`update /u/guanwai/npc/petowner` used as this pass's
  ACL-exercising check, succeeding cleanly after the fixes above).

### Not independently verified this pass (honest gaps)

- **Long-duration net-dead force-quit (past the 900s `NET_DEAD_TIMEOUT`)
  and a real-wall-clock-gap reconnect-after-clean-quit check** — per
  §10.7 item 8/9. A test character (`北斗`) was deliberately left
  net-dead specifically to run this check, but the only available
  multi-minute wait mechanism in this environment (a genuinely blocking
  `sleep 900+`) is blocked by this session's own tool policy (which
  requires either `Monitor`/`run_in_background`, both of which this
  task's own instructions separately prohibit using passively), and a
  background sleep was armed and then explicitly stopped short per a
  live course-correction mid-task rather than left to complete. The
  short/prompt net-dead reconnect path IS verified live (see above); the
  driver's own `user_dump()`/`DUMP_NET_DEAD` code path past the full
  900s timeout, and whatever a real ≥45-minute gap would do to the
  `cron.lpc` autosave-adjacent state, were reviewed by reading the code
  (see "Confirmed working" above and the `tell_room()`/`environment()`
  guard checks) but not independently exercised live end-to-end this
  pass. `北斗` was left connected-then-disconnected (net-dead) at
  `沉香南宫`/南宫钱庄 mid-pass; its actual disk save reflects only the
  pre-net-dead state (no family/skills — this character never
  apprenticed or learned anything, only walked and looked).
- **Shop purchase / economy**: attempted (`list`/`buy dumpling from
  waiter` at the start-zone waiter vendor) but every fresh character
  starts with 0 money ("你的钱不够" — insufficient funds) and no
  in-session way to earn any was exercised, so a successful purchase was
  never completed live. Code-reviewed only (F_VENDOR's `vendor_goods`
  mapping, `std/room/shop.lpc`'s save-on-purchase) — not exercised.
- **Combat progression to death/respawn**: not reached — time budget
  went to the sect-join/skill-learn/safe-spar/net-dead checks instead,
  per §10.7 item 6's explicit permission to state this honestly rather
  than presenting it as tested.
- **Ambient NPC violence observation (not a bug, noting for context)**:
  partway through this pass, `npc/waiter` (the start-zone shopkeeper)
  was found dead (`店小二的尸体`/Waiter's corpse) with no live
  replacement, most plausibly killed by one of the newbie-doc's own
  documented "see you, kill you" wandering hostiles (强盗/土匪/疯狗) —
  ambient world simulation the newbie doc itself warns new players
  about, not something this pass's testing triggered. `std/room.lpc`'s
  `reset()`/`make_inventory()` correctly re-clones a dead NPC (`die()`
  destructs the original object, so `objectp()` on the tracked reference
  goes false and a fresh clone is made on the room's next `reset()`) —
  confirmed by reading the code, not confirmed live within this pass's
  time budget (the room's `time to reset` is 900s and the corpse was
  still present when last checked, but that observation window was
  itself well under 900s of continuous room-idle time, so it isn't
  conclusive either way). If a future pass finds the shop permanently
  vendor-less across a real reset interval, that would be worth
  revisiting as a genuine reset/repopulation bug — not confirmed as one
  here.

## WASM 修复摘要（迁移自 meta.json 的 group_note）

此前被错误标记为某个不存在于本项目任何档案的原始压缩包文件名的 duplicate_of；这里的内容其实是完全独立、可游玩的游戏（有自己的 -N 变体编号、自己的端口、自己的 README）——duplicate_of 已清除。

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 8 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## Deep functional test round three (2026-08-14)

Independently re-verified against current code rather than trusting the
round-two writeup above. All 3 prior fixes confirmed still present and
live-re-exercised. Found and fixed a fourth bug — the same
`cmds/wiz/update.lpc`-class `present(environment(me))` crash found
repeatedly this session, but at this lib's own alternate path
(`cmds/adm/update.lpc`), which the original 135-file corpus sweep didn't
cover. That discovery led to a small follow-up sweep across the corpus
for the same alternate path — see the separate `corpus sweep:
cmds/adm/update.lpc` commit for the other 5 libs found. Plus the two
now-standard checklist gaps (`file.lpc` hardening, one printf leak).

### New fix: `cmds/adm/update.lpc` — `present(file, environment(me))` crash, alternate path

Byte-identical crash shape to the one found on `xiakexing2017`/
`dtslmud`/`dtxywzxzb` earlier this session, just living at
`cmds/adm/update.lpc` instead of the more common `cmds/wiz/update.lpc` —
this lib doesn't have a `cmds/wiz/` directory equivalent. Fixed with the
same `environment(me) &&` guard. Live-verified: `update
/u/guanwai/npc/petowner` succeeded cleanly.

### New fix: `adm/simul_efun/file.lpc` — same §7.11-class gap as siblings

`log_file()` missing `assure_file()`, `cat()` missing a null-guard.
Fixed both (with the forward declaration this driver requires).

### New fix: one active `printf("%O\n", ob)` debug leak in `logind.lpc`

This lib only has the manual-name-entry branch (`get_resp()` is
forward-declared but never implemented, so there's no separate random-
name-accept path to check) — one leak found and removed.

### Re-verified live: all 3 round-two fixes still hold

- **§7.26 `file_owner()` path-depth fix**: code-confirmed
  `sscanf(file, "/u/%s/%s", name, rest) == 2` present. Live-verified by
  running `update /u/guanwai/npc/petowner` as admin — succeeded cleanly
  ("重新编译 ... 成功！"), the exact command the original bug made throw
  `*Wrong permissions for opening file ... for append`.
- **`user_cwd()`/flat-`/u/`-layout fix**: code-confirmed `return ("/u/"
  + name);` present. Live-verified: `cd ~guanwai` correctly resolved to
  `/u/guanwai/` (not the broken letter-sharded `/u/g/guanwai/`).
- **`cmds/usr/save.lpc`'s `environment(me)` guard (§7.14-class)**:
  code-confirmed `if (environment(me) && environment(me)->query(...))`
  present.

### Verification method

Booted native `build-debug` driver, admin login (`fluffos`, no password
step in this lineage — confirmed flow, not a bug). `update
/u/guanwai/npc/petowner` and `cd ~guanwai` as the real privileged-action
checks that also re-exercise the two path-fix bugs. Two full rapid
reconnects, both clean. `work/log/debug.log` line count checked before/
after (357→363, only harmless compile warnings, zero error-signature
matches for either original bug). Driver killed by exact PID after
testing; incidental `fluffos.o` save-timestamp churn reverted before
commit.

### Files modified this pass

- `work/cmds/adm/update.lpc` — new fix (`environment(me)` null-check,
  §7.106 path variant).
- `work/adm/simul_efun/file.lpc` — `log_file()` `assure_file()` guard
  (with forward declaration), `cat()` null-guard.
- `work/adm/daemons/logind.lpc` — removed one `printf("%O\n", ob)` debug
  leak.

## §7.100 扫描修复（`ROOM` 基类多余 `replace_program()`）

`#define ROOM "/std/room"`：删除 662 处多余的、独立成行的
`replace_program(ROOM);`（保留 `inherit ROOM;`），全部由脚本自动
删除，无任何历史遗留的 `//`-注释实例、无异常格式。本库没有任何在
游戏内建造房间的工具（`roommaker`/`rmmaker` 等名称均未找到），因
此没有"工厂"侧需要修复。已用 `build-debug` 驱动干净启动验证（0 个
新增编译错误，端口 40090 正常监听，`debug.log` 无新增 "cannot
replace"/"cannot bind" 行）；未做完整 §10.7 深度游玩测试。

## §7.30 uninitialized-mapping accessor sweep (2026-08-20)

Corpus-wide mechanical sweep of the `feature/skill.lpc` shared-lineage
bug (confirmed independently on `xiakexing2017`/`jqxz2015`/`haiyang2`
via round-four testing): 3 accessor(s) in this file returned a raw
never-initialized `mapping` instance variable (defaults to `int 0`,
not `([])`, until first assigned), crashing any unguarded
`keys()`/`sizeof()`/indexing caller for a fresh/untrained character.
Fixed at the accessor level (`mapp(x) ? x : ([])`) per the documented
remedy. Verified via `lpcc --batch` static compile check only (not a
live boot) as part of a large mechanical sweep; not individually
functionally re-tested live on this lib.

## Round-four (§10.7), shop purchase gap — investigated, NOT resolved (2026-08-21)

Narrowly-scoped follow-up dispatch, targeting only the round-three
honest gap "Shop purchase / economy" above. Goal: use the project's
sanctioned admin `clone`+`give` pattern (documented working on sibling
libs, e.g. `xjcq2000`'s NOTES.md: `clone /clone/money/silver 60` as
the `fluffos` admin, then `buy` at a real vendor) to fund a real
purchase and verify price deduction + item receipt.

**Blocked at the tooling level, not the game-logic level: this
specific archive has NO admin object-manipulation command of any kind
— no `clone`, `goto`, `eval`, `summon`, or `transfer`.** Confirmed via:
- `include/command.h`'s `ADM_PATH` references six directories
  (`/cmds/adm/`, `/cmds/arch/`, `/cmds/wiz/`, `/cmds/imm/`,
  `/cmds/usr/`, `/cmds/std/`), but only `adm/`, `usr/`, `std/` (plus an
  unrelated `debug/`) actually exist on disk — `cmds/arch/`,
  `cmds/wiz/`, `cmds/imm/` are entirely absent.
- `cmds/adm/`'s full 30-file contents (`cd`, `checkdup`, `checkleak`,
  `chinese`, `cost`, `cpall`, `cp`, `dump`, `edemote`, `edit`, `ilist`,
  `info`, `ls`, `mem`, `mkdir`, `mv`, `profile`, `qload`, `reboot`,
  `reclaim`, `rehash`, `rmchinese`, `rmdir`, `rmhir`, `rm`, `sbfind`,
  `shutdown`, `tail`, `uncon`, `update`) are all file/introspection
  tools — none clone, move, or spawn objects. `cp.lpc` is a filesystem
  copy (`cp(src, dst)`), not an object clone.
- A tree-wide grep for `clone_object(`/`clone(`/`"clone"`/`"goto"`/
  `"summon"`/`"transfer"` found zero command implementations anywhere
  (the 3 `"clone"` string hits are all in bulletin-board comments —
  `// To "load" the board, don't ever "clone" a bulletin board.` —
  unrelated).
- **Contrast with same-lineage siblings**: `zzfy` (#30) has
  `cmds/arch/clone.lpc` AND `cmds/wiz/clone.lpc` plus
  `cmds/imm/goto.lpc`; `fy2005` (#16) has `cmds/arch/clone.lpc` and
  `cmds/wiz/goto.lpc`. Both share this lib's core engine
  (`master.c`/`simul_efun.c`/`chinese.c`, per the lineage table at the
  top of this file) but ship a wizard/arch command tier this specific
  "collector's edition" archive never included — a genuine
  content-completeness gap in the raw archive itself (same class as
  the already-documented "9 legacy network daemons" and "4
  missing-room boards" gaps above), not a driver-compat bug and not
  something the conversion pipeline stripped.
- No alternative admin code-execution path exists either: no
  `compile_string`/`evaluate()`-based eval command, no `"!"`-prefixed
  debug-eval hook in `obj/user.lpc`/`feature/command.lpc`, and the
  driver itself (`fluffos/build-debug`) has no built-in eval-command
  feature independent of the mudlib.

Per this dispatch's own explicit scope guidance ("if you find yourself
building elaborate test scaffolding... STOP and reconsider... report
back and let the orchestrator decide"), did **not** add any new
`.lpc` command file to work around this (would be new scaffolding, out
of scope) and did **not** hand-edit a player save file to inject money
(not the sanctioned pattern, and not attempted). The gap remains open;
resolving it would require either accepting a save-file-edit
workaround or an organic in-game earn path (e.g. `beg`, gated behind
丐帮/Beggar-sect membership and a skill check — itself a multi-step
setup beyond this dispatch's bound) as a future dispatch's explicit
scope, not a `clone`+`give` shortcut, since that shortcut's
prerequisite commands simply don't exist in this archive.

### Fast standard-checklist pass (static, no live boot needed — no code changes resulted)

All confirmed already clean/fixed on this lib's current code:
- **§7.90** (eval-cost): `config.fluffos`'s `maximum evaluation cost`
  already at the standard remedy value `5000000`.
- **§7.100** (`ROOM` `replace_program()`): already fully swept per
  AGENTS.md's own corpus table (662/662, 0 remaining — no
  room-building tool exists on this lib to need a factory-side fix).
- **§7.111** (`standard_trace()` null-object crash): `adm/obj/
  master.lpc` already guards with `objectp(error["object"]) ?
  file_name(error["object"]) : "(driver)"`.
- **§7.79** (bare 2-arg `addn()`/`addn_temp()`): zero occurrences of
  either call anywhere in the tree — not applicable to this lib.
- **§7.108** (kick-out-duplicate-login leaves character command-dead):
  `obj/user.lpc`'s `reconnect()` already calls `enable_commands()` as
  its first statement.
- **§7.30** (uninitialized-mapping accessor): already swept and fixed
  this session (see the dated section immediately above).
- **New "second shape" check** (`ldtx`-style `ob->query("family")
  ["family_name"]` indexed without a `mapp()` guard): grepped every
  `query("family")`-referencing file in the tree. `std/char/
  master.lpc` and `feature/apprentice.lpc` (the two files owning the
  actual sect-join logic) both guard with `mapp()` before indexing.
  `cmds/std/recruit.lpc` line 71 (`family = ob->query("family");`
  immediately followed by `family["family_name"]`) looked superficially
  similar but is safe: it runs immediately after `me->
  recruit_apprentice(ob)` on the same code path, which unconditionally
  populates `ob`'s `"family"` mapping before this line executes — not
  the same "never-initialized, no assignment guaranteed" shape as the
  `ldtx` crash. No fix needed.

No code was modified this pass; no new debug.log errors to check
since no driver boot was performed (the checklist items above were all
resolvable via static reads, and the shop-purchase task itself never
reached a boot because the blocking discovery was made first).

## Round-four (§10.7), combat progression to death/respawn — REACHED (2026-08-21)

Narrowly-scoped follow-up dispatch, targeting only the round-three
honest gap "Combat progression to death/respawn — not reached." No
admin `clone`/`goto`/stat-grant exists on this lib (see the shop-gap
entry above), so this pass reached a real lethal fight entirely
through organic travel and the real `kill` command, using a raw
Python telnet script (not `tmux_mud.sh`).

- A fresh character (蒙古族/Mongol nationality, chosen at creation to
  land at `start_loc[2]` = `/u/guanwai/inn`, one of `logind.lpc`'s 4
  nation-keyed start rooms — this is a shorter route to the `guanwai`
  outdoor zone than the default 汉族 start at `/d/fy/fqkhotel`) walked
  the `octo1`→`octo14` street chain (`west, south, west, west, west,
  west` reaches `octo6`, not `octo14` — the two rooms share near-
  identical `long` text, which caused one misnavigation this pass; the
  real chain is `octo1`→`octo2`→`octo3`→`octo4`→`octo5`→`octo6`→
  `octo7`→`octo8`→`octo9`→`octo10`→`octo11`→`octo12`→`octo13`→`octo14`,
  alternating `west`/`south`/`north`/`east` per each room's own
  `exits` mapping — there is no shortcut).
- First target, `疯狗`/crazy dog (`u/guanwai/npc/crazy_dog.lpc`,
  `octo14`, `attitude: aggressive`, `str 26`, `apply/attack 15`): real
  `kill dog` beat both room spawns cleanly with no visible damage taken
  — this character's chargen combat stats (蒙古族: 攻击力/防御力 41/41)
  were simply too strong for a low-tier street mob. Confirms
  `kill.lpc`'s documented behavior (no PK-style gate for NPC targets —
  only `no_fight`/`no_pk` room flags and a same-target self-suicide
  check) matches this session's 10+-library precedent.
- Needed a tougher target: `塔僧`/tower guard
  (`u/guanwai/npc/towerguard1.lpc`/`towerguard2.lpc`, `topoftower`, one
  `up` from `citygate`, itself reachable via `octostreet` off `octo1`).
  Attitude is `"heroism"` (would refuse a `fight`-style spar and
  wouldn't auto-initiate), but **`kill.lpc`'s NPC branch
  unconditionally calls `obj->kill_ob(me)` regardless of the target's
  `attitude`** — confirms this session's standing note that `attitude`
  only gates auto-aggression/spar-acceptance, never a real `kill`
  command's fight-back. `str 30`, `force 300`,
  `unarmed`/`bloodystrike`/`parry` skill 50, `iron-cloth` 150 — real
  named attacks (地狱似有门/苦海端无涯/佛云以杀止杀) landed hard, and
  this character's default `env/wimpy` 50 correctly triggered
  `GO_CMD->do_flee()` mid-fight (fled `topoftower`→`citygate`, took a
  further hit from an aggressive `城卫`/city guard on the way,
  fled again to `octostreet` — all still alive, 0 deaths).
- Used the `wimpy` command (`cmds/usr/wimpy.lpc`, `wimpy 0`) to disable
  the auto-flee threshold, then re-engaged the same tower guards.
  Without the flee escape valve, sustained real wounds
  (`receive_wound()`, not just `receive_damage()`, since `is_killing`
  was set) correctly cascaded through `feature/damage.lpc`'s
  `unconcious()` (the "你的眼前一黑，接著什麽也不知道了...." message,
  `disable_player()`, `set_temp("block_msg/all", 1)`) straight through
  to real `die()` while still unconscious — confirmed live: a follow-up
  reconnect (the unconscious character couldn't take any further
  commands, `disable_player()` correctly rejected `score`/`look` with
  "什么？") found the character moved to **`/d/death/gate`
  (鬼门关/"Ghost Gate", `DEATH_ROOM`)**, `score` showing "被杀了一次"
  (killed once) and 攻击力/防御力 reduced 41/41 → 40/39 (matches
  `COMBAT_D->victim_penalty()`), standing among `牛头`/`马面`
  (ox-head/horse-face underworld guards) — the exact `die()` →
  `DEATH_ROOM`/`start_death()` flow in `feature/damage.lpc` firing
  correctly end-to-end for the first time on this lib.
- `work/log/debug.log` never came into existence at all across the
  entire pass (checked after killing the driver) — zero error-signature
  lines through chargen, two full combat sequences, an unconscious
  transition, and a real death/respawn move.

### Fast standard-checklist pass

- **§7.112-class death reentrancy**: this lib does **not** use the
  `death_stage`-int-flag reentry-guard shape that pattern targets
  (grepped `death_stage` tree-wide — the only 2 hits are an unrelated
  dialogue-state variable in `d/death/npc/panguan.lpc`/`panguan2.lpc`,
  a judge NPC's own local state, nothing to do with player death).
  This lib's actual `die()` (`feature/damage.lpc`) achieves the same
  no-reentry safety by a different, simpler mechanism: on death it
  unconditionally resets `gin`/`eff_gin`/`kee`/`eff_kee`/`sen`/`eff_sen`
  to `1` (positive) before moving the player to `DEATH_ROOM` — so the
  `heart_beat()` guard clause that calls `die()` (triggered only when
  `eff_kee`/`eff_sen`/`eff_gin` are negative) cannot re-fire on the
  next tick. Confirmed live: no double-death message, no repeated
  `DEATH_ROOM` moves, no debug.log error, across the observed
  unconscious→die() transition. Not a bug — a structurally different
  but equally sound reentrancy shape.

No code was modified this pass (nothing needed fixing — combat, wimpy,
unconscious, and death/respawn all worked exactly as coded). Test
character `beidouxia`/北冥霜 was left at `DEATH_ROOM`
(`/d/death/gate`) with 1 recorded death; its plaintext password is not
recorded here per this project's standing convention. Driver killed by
exact PID (1093280, confirmed via `readlink -f /proc/1093280/cwd` ==
this lib's `work/` before killing) after testing.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 5 line(s) in 2 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— 任务表里的 `.c` 路径与任务守护进程的防护

`scripts/lpc_dynamic_rows.py`：`quest/dynamic_location` 里 1130 行写的是原档案的 `.c` 路径。转档时文件已改名 `.lpc`，而显式后缀按原样解析，`load_object("/d/x.c")`、`new("/d/obj/quest/x.c")` 返回 0 且不报错（KB 03 §4.2，KB 06 §7.220），所以 `adm/daemons/questd.lpc` 读到的每一行都加载不出来：随机任务和任务物品从未生成，在 `create()` 里直接对结果调用 `tar->set()` 的版本还会崩溃，连带加载它的 cron 守护进程和 `give` 的任务钩子。这些行已改为 `.lpc`。
`scripts/lpc_dynamic_quest_guard.py`：1 处 `spread_quest()` 调用（`init_dynamic_quest()` 的循环里）包进 `catch()`，缺失的任务物品或编译不过的房间只跳过那一个任务，守护进程照常加载、其余任务照常生成。
验证：`adm/daemons/questd.lpc`和 cron 守护进程在新进程里加载（HEAD 一次，工作树三次，选房是随机的）：HEAD 通过 2 个，工作树三次分别通过 2、2、2 个（共 2 个），无回退。

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `std/room.lpc`：`make_inventory()` 用 `catch()` 包住 `new(file)`，做不出来就返回 0；`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 崩溃，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-07）— 编译警告整理

`scripts/lpc_warnings.py fy3dz --fix` 加 `scripts/lpc_fix_no_effect.py --apply`，共改动 290 个 `.lpc`（多为删去未用的局部变量）。HEAD 与工作树分别加载（新进程）：285 -> 285 通过，无回退。启动时警告 62 -> 0；新进程登录（新人物确认）与 HEAD 相同。

## 技能名拼错（2026-10-15，KB 06 §7.249）

`query_skill()` 里的技能名拼错了，或用的是本库改名前的旧名；本库没有这个技能，调用永远得 0：门槛（`< N` 就拒绝）永远过不去，相关功夫或绝招学不了、用不了；内功互斥（`> N` 就拒绝）从不生效；公式里这一项一直是 0。经汉字名（提示文字或中文名词典）或纯拼写差异（`_`/`-`、少一个连字符、相邻字母颠倒）核对后，改为本库的技能名（`scripts/lpc_fix_skill_typo.py`）：`huashanforce`→`huashan-force`（`zhaixin-claw`）；`putfiforce`→`putiforce`（`qiankunwuxing`）。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 1 个对象设了本库没有文件的武功（1 个名字，最多的是 `jiayiqoforce`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：1 个里 1 个通过。（`scripts/lpc_guard_set_skill.py`）

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## `x != "a" || x != "b"` 和 `x == "a" && x == "b"`：同一个值的比较链永远成立/永远不成立（2026-10-20，KB 06 §7.282）

`if (arg != "wan" || arg != "丸") return notify_fail(...)` 对任何 `arg` 都为真，`dir == "south" && dir == "north"` 永远为假：条件下面的守卫要么永远拦、要么永远不拦。作者要的是“既不是 A 也不是 B”（`&&`）或“是 A 或 B”（`||`）。`!=` 链的 `||` 改成 `&&`（仅当条件下面是 `return` 的拒绝/守卫），`==` 链的 `&&` 改成 `||`（`scripts/lpc_fix_cmp_chain.py`）。改动：`/d/xinjiang/obj/lotus.lpc`（2 处）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 翻页器 `start_more(read_file(...))`：文件缺失时 `explode(0)`（2026-10-20，KB 06 §7.300）

东方故事系的翻页器 `void start_more(string msg) { ... explode(msg, "\n") ... }` 被这样调用：`start_more(read_file(HELP_DIR + "help/topics"))`、`start_more(read_file(NEWS))`。压缩包没带的文件使 `read_file()` 回 0，`explode(0, ...)` 在本驱动里报 `Bad argument 1 to explode()`（不带参数的 `help` 指令就是这样出错的），老驱动把 0 当空文本。在 `start_more` 开头加了 `if (!stringp(msg)) return;`（`scripts/lpc_fix_start_more.py`）。改动：`/feature/more.lpc`。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库现有的 NPC 文件里没有字面写成空 `chat_msg` 的（扫描只认 `set("chat_msg", ({ }))`）；守卫挡的是运行时才为空的列表和以后新增的 NPC。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/std/char/npc.lpc`（共 1 个文件）。

## `refresh`（`retask`）：动词函数不返回 1，搬动或销毁带动作的物件时报错（2026-10-21，KB 06 §7.339）

管理员扫描里 `refresh` 在重新分布使命之后报 `Illegal to move or destruct an object (/questobj/...) defining actions from a verb function(refresh) in object(/obj/user#...) which returns zero.`：`main()` 以第二条 `message()` 结尾、没有 `return`，答 0，而 `TASK_D->init_dynamic_quest(1)` 销毁了给玩家定义过动作（`init()` 里的 `add_action`）的使命物件：驱动只在动词答非 0 时才允许这样搬动或销毁，否则它接着遍历的动作表会悬空；答 0 还会让解析器在指令做完之后再补一句“什么？”。`main()` 末尾加 `return 1;`（同系已经返回 1 的 11 个同名文件没有动）。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 2 条注册（2 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/d/huangshan/npc/xiangke.lpc`（`do_vendor_list`）、`/d/songshan/npc/xiangke.lpc`（`do_vendor_list`）。最多的函数名：`do_vendor_list` 2 处。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 1 个函数没有补（chat_msg 1）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/d/fy/npc/gangster2.lpc`:`goaway`。

## `(: 函数名 :)` 指针指向本库没有的函数：只含这个指针的行加了注释（2026-10-22，KB 06 §7.355 补充）

`inquiry` / `item_desc` / `chat_msg*` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：用到时（`ask`、`look`、NPC 闲聊）驱动抛 `*Undefined lfun pointer called: 函数名`，这一拍心跳的后半段被跳过。这些函数没有可以补回的来源（别的库同一路径的文件里没有，或者它还要用本库没有的东西），所以 1 个文件里 1 行只含这个指针的行（`(: goaway :),`）加了注释，原文保留并写明原因，这一项当作没有这个话题 / 物品 / 闲聊条目（`scripts/lpc_fix_dangling_lfun.py`；`#include` 的文件在库里缺失的对象、指针不在整行上的写法没动）。 前提（`function_exists()`）和加载检查（HEAD 与工作区对比，本库改动的 `.lpc` 文件）的结果见 KB 06 §7.355：没有一个回归。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 2 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）；各派掌门的辈分判断（`name[0..1] == "澄"`）永远不成立。

本库 2 处（2 个文件）：拼名字的赋值 1 处、与汉字常量比较 1 处。例：`name[0..1]` → `name[0..0]`（`/d/qianfo/npc/master2.lpc:101`）；`things[0..13] == "天南地北双飞客"` → `things[0..6] == "天南地北双飞客"`（`/d/tieflag/magroom.lpc:46`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：6 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 6 处（3 个文件）：`if ((strlen(name) < 2) || (strlen(name) > 40)) {`（`/cmds/std/buildroom.lpc:68`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 8 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 无参数时命令对 0 的调用（2026-10-27，KB 06 §7.336 Also）

巫师/管理员命令在通过权限门之后仍会把 0 交给 `sscanf` / `read_file` / `find_living` 等。`lpc_fix_bare_arg.py` 在首次使用参数前加上 `if (!arg)`（或 `help(me)` / `GetHelp()`）。本库本批改动见该提交。

## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（2026-11-03，§7.19 enable_player 重入）

`feature/command.lpc` 的 `enable_player()` 加 `in_enable_player_now` 守卫（`scripts/lpc_fix_enable_player_guard.py`，KB 05 7.19）：门派 NPC `init()`→`setup()`→`enable_player()`→`enable_commands()` 再跑 `init()` 时直接返回，避免 Too deep recursion。


## 深度功能测试（2026-11-09，DAEMON→cmd_m 残余语料扫 §6.16/§6.15）

`adm/daemons/network/pingd|pingtcp`（或同族路径）继承 `DAEMON`：补 `#define DAEMON "/std/cmd_m"`（若缺），收养精简 `std/cmd_m.lpc`，并在需要时补 `include/uid.h`。本轮为 2026-11-04 二十三库扫的残余。

## 深度功能测试（§10.7，2026-11-11，沉香镇中心）

pristine + build-debug，port 40090。`scripts/play_login.py` 注册。

- **流程**：字母 id → 中文名/性别 → 民族 `1`（苗族）→ 沉香镇中心（典藏版注册不强制密码/email）；`look`/`score`/`i`；`quit`「欢迎下次再来！」。
- 驱动 stdout 无 `*Error`/`Wrong permissions`/`Could not open`/`执行时段错误`。本轮无新编程缺陷。

## `pingd`/`pingtcp` `nosave` 函数修饰符修复（2026-11-19，KB 04 §6.10）

- `/adm/daemons/network/pingd.lpc`、`/adm/daemons/network/pingtcp.lpc` 中 `strip_callout(int num)` 原由 `static` 批量替换为 `nosave`，触发 FluffOS `Illegal to declare nosave function.` 编译告警并使内部函数公开暴露；核实全语料无跨对象调用后统一改回 `protected`。
- 验证：`lpcc_eval.py` 编译加载与 `strip_callout(0)` 返回 `0` 且无 `Illegal to declare nosave` 告警；`scripts/lint.py --rule ping-strip-callout-nosave` 零告警。
## `daemon/class/` 兵器外功 `perform` 徒手崩溃修复（2026-11-19，KB 06 §7.246）

- 扩展 `scripts/lpc_fix_perform_weapon.py` 扫描 `daemon/class/`（同步修补 `! (ob = me->query_temp("weapon"))` 已检判定以消除误报），为本馆 `21` 个未判空直接解引用 `me->query_temp("weapon")` 的绝招补全 `if (!objectp(...)) return notify_fail(...)` 保护。
- 验证：全 `21` 文件 `HEAD` 与工作树差分 `lpcc` 载入零回归（全批 52 馆 1,368 文件 `PASS=1367 FAIL=1` 与 `HEAD` 一致，`regressions=0`），代表馆 `dtxywzxzb` `huohun` 与 `xbtxiii` `lastattack` 徒手实测由 `--head` `*Bad argument 1 to EFUN call_other()` 转为 `err=0`，`lpc_format_changed.py` 与 `scripts/lint.py --files` 均零错误零告警。
## 深度功能测试（2026-11-29 Readiness Pass Wave 4）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=2`、`relogin=in:0`）。
- **实机漫游**：`play_walk_probe.py --moves 30` 从沉香镇中心遍历 9 间房、0 异常。
- **可达地图与指令集**：`lpc_reach_census.py --load --dead` 353/353 房间、268/268 对象、0 死出口；`lpc_load_census.py --cmds` 32/32 全部通过（0 警告）。本轮未发现新增代码缺陷。

## 跨馆巡检联动修复（2026-11-30 Readiness Pass Wave 22）

- 修复垃圾桶 NPC `init()` 移动崩溃：`obj/npc/trash*.lpc` 在 `init()` 中同步调用 `command("get ...")` 触发 `*An object was moved at call of init()`，改为 `remove_call_out("do_clean_trash"); call_out("do_clean_trash", 0);` 延迟清理。

### 2026-11-30 深度功能测试（Readiness Pass 2 Wave 4：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick`：`96` 条玩家指令实机扫测，`0` 控制台/屏幕运行错误。
- `play_sweep_many.py --probe combat`：`2` 个目标实机战斗探针，`0` 错误。

### 2026-11-30 跨库同源修复（Readiness Pass 2 Wave 5）

- 同步修复：`adm/daemons/{questd,taskd}.lpc` `dyn_quest_list()` `load_object()` 空对象保护（规则 `#240` / KB 06 §7.458）。

## 跨馆同源修复（2026-12-01，Readiness Pass 3 Wave 1）

- 同步 Pass 3 巫师指令总清扫：`cmds/*/cp.lpc` 补 `file_size(src) < 0` 守护（KB 06 §7.465 / Rule #247）。

### 深度功能测试（2026-12-01，Readiness Pass 3 Wave 2 跨馆巫师/拍卖指令总清扫）

- 同步修复 `cmds/adm/mv.lpc` 缺失 `file_size(src) == -1` 检查导致 `rename(src, dst)` 抛出 `lstat failed` 的问题（KB 06 §7.466 / Rule #248 `mv-missing-src-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 6 跨馆 `dbxframe`/`aband` 总清扫）

- 同步修复 `cmds/debug/dbxframe.lpc` 将 `int main(string str)` 改为 `int main(object me, string str)` 并保护 `mapp(frame)`（KB 06 §7.468 / Rule #250 `dbxframe-missing-me-param`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 9 跨馆 `cpall`/`jinggao`/`auth` 总清扫）

- 同步修复 `cmds/*/cpall.lpc` 在 `read_file(arg)` 返回 `0` 时调用 `explode()` 报错的问题（KB 06 §7.473 / Rule #255 `cpall-read-file-null-guard`）。

## Readiness C2 Wave 6 深度复测（2026-12-19）

- 实测：`play_survey.py --relogin` `in`（`8` 步、启动 `0` 错、游玩 `0` 错、`saved=2`、`relogin=in:0`）；`play_walk_probe.py` `9` 房 / `36` 步 / `0` findings；`play_combat_probe.py` `0` findings；`play_sweep_lib.py --shapes one` `92` 条指令，`0` 控制台错误（`1` 条 `needed-escape`）。
- 告警与可达性：`lpc_warnings.py` `3,754` 编译 / `12` 失败，**`0` warnings**；`lpc_reach_census.py` `rooms=336`、`objects=264`、`dead_exits=0`（起点 `/d/fy/church`）。本轮无源码修改。
