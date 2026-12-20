# 梦幻西游2002版.rar → `mhxyqd`

- Archive: `archives/梦幻西游2002版.rar` (15.8MB — "梦幻西游(青岛站)" /
  "Fantasy Journey to the West (Qingdao Station)"). Self-identified name
  per `config.mhxy`: `name : 梦幻西游`; the in-game banner/welcome text
  brands it `梦幻西游(青岛站)`.
- Mudlib root: nested at `mhxy/world/` (same layout convention as archive
  #19). Config at `mhxy/config.mhxy` (MudOS 0.9.20 format, jjgod's
  Chinese localization of the standard MudOS sample config — same
  template as archive #19's `mhxy`).
- Port: **40050** (per TODO.md's next-free-port ledger at the time this
  archive was picked up; 40046-40049 reserved for archives #52-55 being
  processed concurrently).

## Lineage: SAME codebase as `mhxy` (archive #19) — confirmed via diff, not assumed from the title

The task brief called for verifying this explicitly rather than trusting
similar Chinese titles (per the project's repeated "similar titles ≠
same lineage" lesson) — and repeated for the opposite conclusion this
time: **this archive and archive #19 (`mhxy.rar`) are the same release**,
not just the same lineage family.

Diff method: extracted both archives' raw `mhxy/world/` trees and
compared file-by-file.
- **File tree structure**: byte-identical (both 14,563 files, identical
  path listing, zero diff in `find -type f | sort`).
- **Content**: md5sum every file in both trees and joined on path — only
  **2 real differences** out of 14,563 files:
  1. `adm/daemons/logind.c` — this archive's copy adds the branding
     string `(青岛站)` into two banner lines (`"梦幻西游现有注册玩家..."`
     → `"梦幻西游(青岛站)现有注册玩家..."`); everything else in the file
     (including `check_legal_name`, `check_legal_id`, the whole
     registration callback chain) is byte-identical to #19's copy.
  2. `adm/etc/wizlist` — differs (expected: reflects each site's actual
     wizard roster/admin state at snapshot time, not mudlib code).
  3. (A handful of duplicate-named `复件 (n).c` backup files under one
     NPC directory showed up as differing in a naive per-path md5 compare,
     but this was an artifact of `awk` field-splitting on the literal
     space in those filenames, not a real content difference — the
     files' multiset of hashes across that directory matched between
     the two trees.)
  - `adm/obj/master.c` and `adm/simul_efun/chinese.c` (the two files
    AGENTS.md specifically calls out to check): **byte-identical** to
    archive #19's copies, confirmed via md5sum before touching either.

Conclusion: this is effectively the SAME 2002-era mhxy release
re-uploaded/re-shared as its own archive, with only the site-branding
string edited. **Every fix already proven on `mhxy` (#19) was ported
directly** rather than rediscovered — confirmed applicable file-by-file
since the underlying source (aside from that one cosmetic string) is
identical.

## Status: DONE — boots clean, full registration flow verified end-to-end into the game world

## Fixes applied (all ported directly from `mhxy`/#19's proven fixes, confirmed applicable via the diff above)

1. **Standard conversion** (`scripts/convert_lib.sh`): GB18030→UTF-8 on
   every text file, `.c`→`.lpc` rename (11,785 `.lpc` files), literal
   `".c"` reference fixes, angle-bracket `#include <x.c>` fixes, local
   angle-bracket `#include <x.h>`→`"x.h"` conversion (same "west of
   xiyouji.org lineage" pattern noted as unusually common on #19), and
   `static`→`nosave` (confirmed 0 remaining `static` on functions/vars
   after the pass). A handful of files (`d/lingtai/obj/yuanpinzhu.lpc`,
   `u/tianlin/tianlin/*.lpc`, `d/qujing/start/24/12.lpc`,
   `daemon/class/yaomo/xueshan/cuixin-zhang/cuixin.lpc`) are flagged by
   `file` as "data" post-conversion but verified to be valid UTF-8 via
   `iconv -f UTF-8 -t UTF-8` — same known `file`-heuristic false-positive
   documented in #19's NOTES.md, not actually broken.
2. **AGENTS.md §15h (is_chinese / check_legal_name GBK byte-range bug)**
   — applied proactively to `adm/simul_efun/chinese.lpc`'s `is_chinese()`
   (GBK lead-byte range `str[0]>160 && str[0]<255` → CJK Unicode block
   `str[0]>=0x4e00 && str[0]<=0x9fff`) and `adm/daemons/logind.lpc`'s
   `check_legal_name()` (byte-count bounds `<2 || >12` → character-count
   bounds `<1 || >6`; dropped the `i%2==0 &&` byte-lead-position gate).
   Both functions were confirmed byte-for-byte identical to #19's
   PRE-fix originals before editing, so #19's already-proven fix was
   applied verbatim rather than re-derived.
3. **`adm/daemons/convertd.lpc`'s Greek-table stray-trailing-backslash
   typo (§8h)** — same 45 occurrences as #19 (confirmed: file is
   byte-identical), same CRLF gotcha (`s/\\"(,)?$/"\1\r/` — the naive
   `$`-anchored sed silently matches 0 without the `\r?` since the file
   has CRLF line endings). Fixed all 45 with the CRLF-aware pattern.
4. **`/u/feizei/log` missing file** — `adm/obj/master.lpc`'s
   `log_error()` does `efun::write_file(home + "log", message)` where
   `home = user_path("feizei") = "/u/feizei/"` (NOT `/u/tianlin/feizei/`,
   despite the wizard's actual home directory being nested under
   `tianlin/` — `user_path()` resolves independently of the real
   directory layout). The archive never shipped `/u/feizei/log` as a
   file, causing repeated `Wrong permissions for opening file
   /u/feizei/log for append` / `"No such file or directory"` errors
   every time `choose_feizei()` (a `baoshi`-daemon treasure-placement
   routine) ran during preload. **Gotcha hit while porting this fix**:
   the first attempt created `/u/feizei/log` as a DIRECTORY (mirroring
   the wrong mental model from the task description's phrasing "log
   directory"), which does NOT fix the problem — `write_file()` wants a
   plain FILE at that exact path, and a directory there causes the same
   class of open failure. Verified against #19's actual on-disk state
   (`libs/mhxy/work/u/feizei/log` is a 9.8KB **plain text file**, not a
   directory) before correcting: removed the directory, `touch`ed an
   empty file instead. Confirmed fixed by rebooting and diffing the
   error-count before/after: 14 occurrences → 0.
5. **§15p (DNS/intermud daemon preload exclusion)** — applied
   proactively before the first boot attempt: removed
   `/adm/daemons/network/dns_master` from `adm/etc/preload` (identical
   preload list to #19's, same standing project policy).

## What was checked and confirmed NOT needed (verified by reading the actual source, not assumed from #19's precedent)

- **§4 (master.lpc `load_object()`-in-`valid_read`/`valid_write`
  recursion)**: `master.lpc`'s `valid_read`/`valid_write` only call
  `find_object(SECURITY_D)`, never `load_object()` — no lazy-load
  recursion risk. `securityd` is preloaded up front. Confirmed by
  reading both functions directly; matches #19 (which also needed no §4
  fix).
- **§7 (`get_root_uid`/`get_bb_uid` master applies)**: both present in
  `master.lpc` (lines 205/210 in this copy). No stub needed.
- **§15l (master.lpc `create()` destructing `SIMUL_EFUN_OB`)**: grepped
  `master.lpc` for `destruct`/`SIMUL_EFUN_OB` — no such bootstrap-reload
  pattern present.
- **§8c / §15n (custom `securityd.lpc` `this_player()`-override /
  func-discrimination gap)**: this lib DOES have a genuinely custom
  `securityd.lpc` ACL (`exclude_read`/`trusted_read` tables keyed by
  euid/status), but its `valid_read()` already has the correct shape
  natively — it early-returns `1` (allow) for any `func` OTHER than
  `read_file`/`file_size`/`stat`/`read_bytes`/`tail`/`ed_start`, which
  means `load_object`/`recompile_object`/`include` (the driver's own
  compile-time file accesses) are never subjected to the ACL table at
  all. This is architecturally the *inverse* structure of the
  shujian2008-family bug (§15n) that needs an explicit allowlist added —
  here the allow-by-default-except-these-specific-data-read-funcs shape
  already has the correct behavior built in. No `this_player()`-override
  footgun (§8c) present either — grepped `securityd.lpc` for
  `this_player()`, zero hits. Confirmed empirically too: the real boot +
  full registration test produced **zero** "Read access denied" errors.
- **§8d/§15o (`get_include_path()` master apply for `<local.h>`-style
  includes)**: `master.lpc` does not define `get_include_path()` at all,
  and the lib has ~7,168 angle-bracket `#include <x.h>` directives, but
  the real boot + full registration test produced **zero** `Cannot
  #include` errors — `convert_lib.sh`'s automatic local-angle-bracket
  detection already converted every include that actually needed to
  resolve against its own directory into quote-form during conversion
  (matches #19's experience, where this was likewise not needed as a
  master.lpc-level fix).
- **§15 (nitan/NT-family simul_efun-based generic dbase architecture
  bug)**: `adm/simul_efun/wizard.lpc` (this lineage's simul_efun
  aggregate) defines no bare `set`/`query`/`delete`/`add` functions at
  all — grepped for the defining signatures, zero hits. This lineage's
  actual generic-property engine lives in `feature/dbase.lpc`, which
  already implements real LOCAL `set`/`query`/`delete`/`add` methods
  (confirmed by reading the file) — the architecturally-correct pattern,
  not the simul-efun-shared-storage bug. Not applicable to this lineage,
  same as #19.
- **named.lpc PATH()/sliding-window bug (part of the §15h family, common
  in the nitan lineage)**: `adm/daemons/named.lpc` in this lib is a
  Chinese-surname→pinyin lookup table (`mapping surname = (["赵":"zhao",
  ...])`), a completely different implementation from the nitan-family's
  byte-indexed `named.lpc` — no `PATH()` macro, no `strlen`/byte-offset
  logic present. Not applicable.
- **§8e (missing `tail()` efun)**: found exactly one call site,
  `cmds/wiz/tail.lpc:15` (`tail(file)`), a wizard admin command — same
  as lib #1's non-fatal instance, not lib #6's fatal
  compiled-into-simul_efun instance. This file is never preloaded or
  `#include`d elsewhere; it only shows up as one `lpcc`-sweep failure,
  confirmed absent from the real boot/registration debug.log. Not fixed
  (dead-unless-invoked admin tool, out of scope per the "breadth over
  depth" policy).

## Boot verification

`cd libs/mhxyqd && ~/src/fluffos/build-debug/src/driver config.fluffos`
— accepts telnet connections within ~1 second of start; preload of the
full NPC/room tree (hundreds of `/d/qujing/...` treasure-placement NPCs
via `adm/daemons/baoshi.lpc`) continues for roughly another 1-2 minutes
in the background after the socket opens. **Zero FATAL errors, zero
SIGSEGV, zero "Read access denied", zero "Cannot #include", zero
"Undefined function" across the full boot.** The only recurring
non-fatal error categories seen in `log/debug.log` across a full boot
(all confirmed non-blocking, all caught by the preload loop's own
`CATCH()`):
- 5-6× `*Too long evaluation. Execution aborted.` — a `baoshi.lpc`
  treasure-placement routine occasionally exceeds the 400,000usec eval
  budget while placing a large batch of preload NPCs/items; aborts that
  one placement call, preload continues normally afterward.
- 1× `*restore_object(): Illegal mapping format while restoring emote.`
  — `adm/daemons/emoted.lpc`'s save data (`/data/emoted`) has a corrupted
  entry in the ORIGINAL archive (same known category as archive #1's
  seed-data corruption, not introduced by this conversion pass); caught
  by master's preload `CATCH()`, daemon continues with an empty
  emote-history mapping.
- 1× `*Bad argument 1 to EFUN call_other()` in
  `adm/daemons/questd.lpc:153` (`spread_quest()`) — a `create_object`
  style factory call returning `0` for one quest-room path with no
  `objectp()` guard at the call site (§15e-shaped pattern); caught by
  preload's `CATCH()`, does not block boot or any other daemon.
- 1× `*Can't catch eval cost too big error.`

## Registration flow — read from source before testing

Read `adm/daemons/logind.lpc`'s full `input_to` callback chain before
scripting the test (per the task's explicit instruction — hidden
pre-id gates have bitten other libs in this project):
`logon()` → (GB/BIG5 encoding prompt, conditionally compiled under
`#ifdef GB_AND_BIG5`) → `encoding()` → age-gate `if_young()` ("are you a
student", any non-"no" answer ends the session) → `get_id()` (English
id; typing the literal `new` branches to new-player registration) →
`get_new_id()` (pick an English id) → `confirm_id()` (auto-invoked with
"Yes", no separate y/n prompt) → `get_name()` (**the Chinese name
prompt, gated by `check_legal_name`/`is_chinese`** — the fix under
test) → `new_password()` → `confirm_password()` → `get_new_superpasswd()`
(a SEPARATE "identity token" password, must contain both upper- and
lower-case letters plus a non-letter character, ≥6 chars) →
`confirm_new_superpasswd()` → `get_email()` → `get_webpage()` →
`get_icq()` → `get_gender()` → `confirm_gift()` (auto-invoked with
default `"n"`, sets up starting stats) → `enter_world()`. No hidden
client-version/BIG5-literal gate found in this chain (unlike
xyzx3's §15q case) — the only pre-id gate is the visible
GB/BIG5 encoding choice and the age-gate question, both confirmed by
reading the code, not inferred from prompt text.

Also checked `banned_name`/`banned_id` lists (`logind.lpc`'s
`banned_name` array, `adm/etc/banned_id` file) to pick a real test name
that wasn't pre-rejected: `"秦风"` / id `"qinfeng"` — neither is banned
in this lib's lists (banned names here: 你/我/他/她/它/江泽民/邓小平/
李鹏/朱榕基/自己/某人/尸体/我们/你们/他们/大家/他妈的/去你的/毛泽东/巫师/
他奶奶的/田林/田/杜剑锋/杜剑/杜/尹/尹斌/晕/雲/暈/李).

## Registration flow — actual transcript outcome (ONE continuous `mudclient.py` connection)

```
python3 scripts/mudclient.py 127.0.0.1 40050 --timeout 20 \
  --send "gb" --send "no" --send "new" --send "qinfeng" \
  --send "秦风" --send "test1234" --send "test1234" \
  --send "Qinfeng123" --send "Qinfeng123" \
  --send "qinfeng@example.com" --send "" --send "12345" --send "m" \
  --send "look" --send "quit"
```

Outcome, in order, all confirmed from the actual transcript (not
inferred):
1. `"gb"` → GB banner accepted, full MOTD/stats/uptime banner rendered
   correctly in UTF-8 Chinese, no mojibake.
2. `"no"` → student age-gate passed, advanced past it.
3. `"new"` at the English-id prompt → "欢迎您，新玩家!" (welcome new
   player) banner shown, advanced to `get_new_id`.
4. `"qinfeng"` → accepted as a legal, unused English id (3-8 lowercase
   letters, not in `banned_id`, no existing save file) — advanced
   straight to the Chinese-name prompt with NO rejection message.
5. **`"秦风"`** (the critical test) → accepted with **NO** "对不起，
   请您用「中文」取名字" / "至少要..." rejection message — advanced
   directly to "请设定您的密码：" (set your password). This is the
   §15h fix working correctly, confirmed by the flow actually
   advancing to the next stage, not just reaching the prompt.
6. Password set (`test1234`, ≥5 chars) and confirmed — no mismatch
   rejection, advanced to the superpasswd prompt.
7. Superpasswd set (`Qinfeng123` — has uppercase Q, lowercase, and
   digits, ≥6 chars) and confirmed — no rejection, advanced through
   email/webpage/icq prompts.
8. Gender `"m"` selected → auto-flowed through `confirm_gift()` and
   `enter_world()` with **zero crash** — reached the actual gift/stat
   allocation screen ("请选择你想重新设置哪一项天赋的取值[0-3]") and the
   full in-game welcome banner/MOTD/news feed, i.e. **the real game
   world**, not just a login-adjacent prompt.
9. One pre-existing cosmetic wart (present verbatim in #19 too, not
   introduced by this conversion): `get_name()` has a leftover debug
   `printf("%O\n", ob);` right before `ob->set("name", arg)`, which
   leaks the object's default string representation
   (`/obj/login#81`-shaped text) into the player's own terminal for one
   line. Harmless, not fixed (pre-existing in the original archive,
   confirmed identical in #19's copy).
10. Some `default error message` ("你发现事情不大对了，但是又说不上来。")
    lines appeared interleaved in the transcript during registration —
    traced to `master.lpc log_error()`'s behavior of broadcasting the
    generic error message to `this_player(1)` for ANY preload-time error
    that happens to fire while a player connection exists (this test ran
    while the background NPC-tree preload was still active) — i.e. this
    is preload noise bleeding into the only connected session's screen,
    not a registration-flow defect. Confirmed non-blocking: the flow
    still advanced correctly at every single prompt with no re-prompt or
    rejection.

**Definitive independent confirmation** (beyond the transcript): the
completed registration was actually **persisted to disk** with the
correct Chinese name, in valid UTF-8:
```
$ grep -a name libs/mhxyqd/work/data/login/q/qinfeng.o
dbase (["email":"qinfeng@example.com",...,"name":"秦风","icq":"12345",...])
$ grep -a name libs/mhxyqd/work/data/user/q/qinfeng.o
dbase (["...,"gender":"男性",...,"race":"人类",...,"name":"秦风",...])
```
Both the login record and the full player-body record (race, gender,
starting stats, channels) were created and saved correctly with the
real Chinese name intact.

## `lpcc_check.sh` sweep result

**11,468 / 11,785 pass (97.31%)** — essentially identical to #19's
97.3% (expected, given the near-identical codebase). 317 failures
triaged by category (not all individually fixed, consistent with
AGENTS.md §6b's "triage by category, fix genuine bugs, note the rest"
policy — none of the categories below appear anywhere in the real boot
log):
- **~40+ failures**: NPC/room files under `u/tianlin/d/shaolin/`,
  `d/qujing/kusongbak/`, `d/guzhanchang/`, `u/redrain/menpai/d/tianpeng/`
  etc. referencing zone/NPC paths that genuinely don't exist anywhere in
  this archive (e.g. `/daemon/class/shaolin/cheng-shi` — confirmed via
  `find` that neither the directory nor the file exists anywhere in the
  tree). This is AGENTS.md §13's "missing zone content is a real archive
  gap, not a bug" category — these rooms/NPCs are never on any preload
  list and never touched by normal play.
- **22 failures**: `error: Unable to find the inherited function
  'setup'` and related "Undefined function query" cascades, all rooted
  in quest-definition fragment files (e.g. `d/kaifeng/npc/quest.lpc`,
  `#include`d by `quest_wr.lpc` and siblings) that are `#include`-only
  data/logic fragments with no `inherit` of their own — meant to be
  pulled into a real NPC file that already inherits the right base
  class, not compiled standalone. Confirmed via source read (no
  `inherit` statement in the fragment) and confirmed absent from the
  real boot log — classic §6b fragment-file sweep artifact.
- **13 failures**: `www/cgi-bin/*.lpc` files using an undefined
  `F_REMOVEANSI` macro (`inherit F_REMOVEANSI;` with no corresponding
  `#define` anywhere in `include/`). This is a legacy web-CGI interface
  subsystem, entirely separate from and never touched by the telnet
  mudlib (confirmed absent from the boot log) — a real but low-priority
  content gap in a feature area out of scope for this conversion.
- **Remainder (~240 failures)**: a long tail of one-off syntax errors,
  undefined variables (`SAVE_EXTENSION`, `F_DISASTER`, `WELCOMEN`, `ID`),
  and "Illegal character" hits scattered across individual, rarely-
  reached NPC/item/room files — consistent with genuine pre-existing
  authoring-era typos in content that was never exercised during
  original play either (the same long-tail pattern documented across
  most other libs in this project). Not fixed given the "breadth over
  depth" policy and the fact that none of them touch the boot or
  registration path.

## How to re-run

```
cd libs/mhxyqd
~/src/fluffos/build-debug/src/driver config.fluffos
python3 ../../scripts/mudclient.py 127.0.0.1 40050 --timeout 20 \
  --send "gb" --send "no" --send "look" --send "quit"
```
(Use a fresh, never-before-used id/name if re-testing full registration
— `qinfeng`/`秦风` is already registered from this pass's test, saved
under `data/login/q/qinfeng.o` and `data/user/q/qinfeng.o`.)

Driver process was killed after testing — confirmed no lingering
`driver config.fluffos` process left running on port 40050 or
otherwise.

## QA re-verification pass (2026-07-23) — found and fixed a real, intermittent bug plus two minor robustness gaps

**Bug found: ~1-in-6 chance every connection silently died with zero output
at the very first prompt.** `adm/daemons/logind.lpc`'s `logon()` picks a
random banner via `switch(random(6))` between `BANNER`/`BANNER1`..`BANNER5`
(`include/login.h`: `/adm/etc/banner`, `/adm/etc/banner1`..`banner5`). Only
`banner1`..`banner5` existed on disk — the base `/adm/etc/banner` (no
numeric suffix) did not, only a differently-cased `/adm/etc/Banner` (a
Windows-origin case-sensitivity mismatch, AGENTS.md §15k's pattern). Since
`cat()` is `write(read_file(file))`, a missing file makes `read_file()`
return `0`, and `write(0)` then threw inside the player object's
`receive_message()`, which the driver's `new_conn_handler` catches by
silently disconnecting the connection with **zero output at all** — exactly
matching an apparently "hung"/dead server, but only on the `random(6)==0`
branch (~16.7% of connections). Confirmed by direct read of `logon()` and by
reproducing it live (my first test connection hit exactly this branch).
Fixed by `cp adm/etc/Banner adm/etc/banner` (matching AGENTS.md §15k's
established fix pattern — copy to the exact case-sensitive path the code
expects, leave the original in place too). Re-verified with 8 quick
connection attempts plus a full registration — no further silent
disconnects, and the previously-missing banner variant now renders correctly
when selected.

**Second fix**: `adm/obj/master.lpc`'s `log_error()` broadcast every message
reaching it — including ordinary compile *warnings*, not just real errors —
to a connected non-wizard player as the alarming generic `default error
message`. A real registration session showed several of these lines
interleaved with the registration prompts (this was already noted as
"preload noise" in the original pass's NOTES above, but not fixed). Applied
the standard AGENTS.md §15w fix: gate the broadcast on the message NOT
containing `"warning:"`, still logging everything to file regardless.
Verified: a post-fix registration session showed zero such lines.

**Third, minor fix**: the gift-finalization step (`d/wiz/init.lpc`'s
`do_finish()`) triggers a `log_error()`-adjacent write to
`/u/npc/log` (a lazily-compiled file's `file_owner()` resolves to wizard
"npc", whose home directory was never shipped in this archive) — every new
character's registration hit `*Wrong permissions for opening file
/u/npc/log for append. "No such file or directory"` (caught, non-fatal, same
class as the already-documented `/u/feizei/log` fix from the original pass,
just a different user). Fixed the same way: created `/u/npc/` and an empty
`/u/npc/log` file (not a directory).

**Re-verified after all three fixes**: full registration (`gb → no → new →
id → 中文姓名 → password ×2 → 身份标识 ×2 → email → webpage → icq → gender →
gift-accept(9,y)`) followed by `look`/`score`/`quit`, with both genders
(male "秦岭十三" / female "秦岭十四" — the female run also showed correct
gender-specific NPC dialogue "这位小姑娘"). Both landed correctly in the real
starting room (南城客栈), `look` and `score` rendered correctly, zero
`"你发现事情不大对了"` spam and zero new runtime errors beyond the
already-documented pre-existing preload noise (corrupted `emote` save data,
one `questd.lpc` factory-return-0 gap, a few `baoshi.lpc` eval-cost
timeouts during large treasure-placement batches — all non-fatal, all
pre-existing, none on the registration/gameplay path).

## Re-verification pass: driver rebuild + LPC formatter + WASM build

- **LPC formatter**: ran `format-corpus.mjs` over all 11,785 `.lpc`
  files — 11,635 reformatted in place, 112 already-idempotent, 38
  refused (nonzero `errors` expected/fine per the tool's own contract).
  Double-checked the §15k `adm/etc/banner` case-fix (`cp adm/etc/Banner
  adm/etc/banner`) survived — both files still present post-reformat.
- **Native retest against rebuilt driver** (`~/src/fluffos/build-debug/
  src/driver`, freshly rebuilt from upstream master): booted clean,
  zero fatal errors. Full registration re-verified with fresh real
  names (秦风田, plus 秦风齐/秦风水 during flow discovery) via the
  documented `gb → no → new → id → 中文姓名 → password×2 → 身份标识×2 →
  email → webpage → icq → gender → gift(9,y)` flow; arrived correctly
  in 南城客栈 (banner rendered correctly, confirming §15k still holds),
  `look`/`score`/`quit` all correct. One single non-fatal, self-recovering
  `Too deep recursion.` (`/feature/name.lpc:14`, triggered by a lazily-
  compiled `/d/moon/npc/zhangmen` NPC during one run) was observed —
  the driver's recursion guard caught it and continued, the connection
  was unaffected (registration/look/score/quit all still succeeded in
  that same run) — noted as a pre-existing quirk, not chased further
  per this lib's breadth-over-depth policy. No regressions from the
  rebuilt driver or the reformat pass; nothing required fixing.
- **WASM build test** (`scripts/wasm_client.js` against
  `build-wasm/src`): boots cleanly in-process (the sockets-requiring
  `ftpd.lpc`/`httpd.lpc` daemons correctly throw `Undefined function
  socket_create` etc. under WASM's no-`sockets`-package build, caught
  non-fatally by `master.lpc`'s preload `catch()`, same as natively
  when the package is absent). **Login is blocked**, but via a
  different concrete mechanism than the simple ban-check case: this
  lib's `logind.lpc` `encoding()` step calls into
  `adm/daemons/ipd.lpc`'s `seek_ip_address(query_ip_number(ob))` to do
  a geographic ISP lookup, and `seek_ip_address()` does
  `explode(ip, ".")` then indexes `user_ip[1]` assuming a real
  dotted-quad; under WASM's malformed/empty `query_ip_number()` return
  value this throws an uncaught `Array index out of bounds` (not even
  wrapped in `catch()`), which unwinds far enough to leave the
  connection stuck emitting "什么？" (unknown command) for every
  further input instead of ever reaching the id/name prompts. Root
  cause is the same documented `query_ip_number()` WASM limitation as
  the simpler ban-check case seen elsewhere in this batch — confirmed
  by the clean native run above using the identical code path on
  `127.0.0.1` — so no mudlib fix was attempted. Classified as: boots
  under WASM; login blocked by the driver's known `query_ip_number()`
  limitation (this lib's manifestation: an uncaught array-bounds error
  in its IP-geolocation daemon, rather than an explicit ban check).

## WASM-enablement pass (loopback-allow / uptime / throttle / admin seed)

Standard pass per AGENTS.md §1.3(b)/(e), §1.5.

**Gates patched (all tightened to strict loopback -- see fail-closed
correction below):**
- `adm/daemons/band.lpc` `_is_loopback()` helper (~line 148), shared by
  `is_banned()` (~155), `create_char_banned()` (~170), and
  `is_strict_banned()` (~185): strict loopback short-circuits `return 0`
  before the regexp site-list scan.
- `adm/daemons/logind.lpc` `encoding()` (~line 156, `is_loopback` local):
  gates the "no IP name" kick (~175), the non-numeric-IP kick (~181), and
  the 40-characters-per-host cap (~215) — all three now apply to
  everything except strict loopback.
- `adm/daemons/logind.lpc` `get_id()` (~line 413): the per-IP
  multi-login cap (`NowLogin >= MaxLimit`) now applies to everything
  except strict loopback.
- `adm/daemons/securityd.lpc` `match_wiz_site()` (~line 117): strict
  loopback always matches (wizard per-site login restriction).
- `adm/daemons/ipd.lpc` `seek_ip_address()` (~line 13): NOT a security
  gate — this is the crash-prevention guard already documented above
  (§ "Re-verification pass") against the `explode()`/array-index crash
  on a malformed IP; kept as-is (returns `"本地"` cosmetic placeholder),
  no fail-closed retrofit needed since it grants no access.
- Uptime startup gate: none found.
- Anti-flood throttle: covered by the `is_loopback`/`NowLogin` gates
  above (this lineage's throttles are per-IP character-count caps, not a
  separate connect-time gate).

**Fail-closed correction (retrofit):** every gate above (except
`ipd.lpc`, which is not a security gate) was initially written with a
`!stringp(ip)`/`ip == ""` "treat malformed IP as loopback" fallback per
the original pre-driver-fix instructions. Since `query_ip_number()` is
now fixed upstream and always returns a clean `127.0.0.1` for loopback,
that fallback was tightened to strict `127.0.0.1`/`localhost`/`::1`/
`127.*` matching only — a malformed/non-string IP now falls through to
the ORIGINAL gate logic (fail closed) instead of being waved through.
Retested after tightening: `fluffos` loopback login + `update` still
works (native and WASM).

**Admin account:** id `fluffos`, pw `Mud@2026`, name 浮浮, `(admin)` via
`adm/etc/wizlist` (already registered by save-file evidence on disk when
this pass started; wizlist entry present). Verified: relogin as
`fluffos` shows 仙衔 `【天神】`; `update /adm/daemons/band` → 重新编译
：成功. Note: as a wizard, `fluffos` transits `/d/wiz/init` (the gift/
attribute-allocation room) on EVERY login, not just first registration —
this is `init.lpc`'s own `init()` logic (the "skip if already has
combat_exp/daoxing/no_gift" early-return only applies to non-wizards),
not a bug; just press `9` then `y` each time.
Save files (untracked, NOT gitignored — orchestrator must add):
`work/data/user/f/fluffos.o`, `work/data/login/f/fluffos.o`.

**Retest:** fresh normal registration (id `ceshiliu`, name 秦风寅)
end-to-end OK (look/score/quit correct); test character saves removed
afterward — `ceshiliu` (this pass) and `ceshiwu` (an untracked leftover
from an earlier interrupted pass, confirmed via `git ls-files` to NOT be
committed, safe to delete). **Caution for future passes:** `qinfeng`
(`data/{user,login}/q/qinfeng.o`) LOOKS like a similar test-registration
leftover (it's documented above at "Registration flow — actual
transcript outcome" as this project's own earlier test character) but IS
committed to git (`git log -- ...qinfeng.o` → part of the original
`Add mhxyqd` commit) — it was deleted once during this pass by
mistake and had to be restored via `git show HEAD:path > path`; do NOT
delete it as "test-character cleanup" without first checking
`git ls-files`/`git log` on the exact path. No new errors in debug.log.
WASM retest (`wasm_client.js`): `fluffos`
login + `score` + `quit` also verified working post-`ipd.lpc`-guard —
this lib's WASM-login-blocked verdict in the "Re-verification pass"
section above is now superseded; WASM is fully playable.

## WASM 修复摘要（迁移自 meta.json 的 group_note）

同一套代码库，14561/14563 个档案完全相同。状态已从过时的 limited 修正——这份档案自己的 README 里从未记录过任何缺陷说明，本轮重新测试也没有发现：完整流程（GB/BIG5 选择→未成年人关卡（否）→管理员 id+密码→如果存档数据还没经历过，登录成功后会立即在 /d/wiz/init.lpc 触发一次仅限首次的天赋/礼物定制画面，用'9'接受再用'y'确认）全程无错误地进入"南城客栈"，quit 也干净（"浮浮(Fluffos)离开游戏了"）。

## 深度功能测试（§10.7，本轮）：发现并修复一处真实的 printf 调试残留 leak，加上 3 处 §7.68 死亡软锁

这份档案此前只做过注册流程验证，没有真正玩到移动/战斗/死亡。这次先
核对了最近几轮在 jqxz2008/xkx2017/xkx100 系列上确认过的 5 个 bug——
虽然本档案自己的 README 说和 xyj2000f 同属"ES II 引擎家族/西游题材"，
但实测下来这几个 bug **一个都不存在**：`adm/daemons/logind.lpc` 没有
`ob->query("age") == 14` 这种错对象的年龄检查、`chinesed.lpc` 存在但
自己的 `data/e2c_dict.o` 根本不存在（同 xkx100，`restore()` 对着不存
在的档案不会抛异常）、`combatd.lpc`/`kill.lpc` 完全没有往
`/log/nosave/` 写任何东西、`bai.lpc`/`apprentice.lpc` 也没有那处括号
错误。说明这份档案和 jqxz2008/xkx 那条分支实际上是不同的、独立演化
的 ES II 变体，不能想当然地认为"同宗必有同 bug"。

**不过还是找到了一个真实、独立的 bug**：`adm/daemons/logind.lpc` 的
`get_name()` 函式在成功接受玩家的中文名字后，紧接着有一行明显的调试
残留 `printf("%O\n", ob);`——每一个新玩家输入完中文名字、正要进入下
一步设定密码的那一刻，都会在屏幕上看到一行 `/obj/login#123` 这样的
原始物件引用字串，纯属调试遗留、没有清理干净。已经删除这一行。用真
实驱动分两次完整注册验证：删除前能重现（"您的中文名字：/obj/login#123"
后紧接着"请设定您的密码："），删除后干净地直接进入密码设定，不再出
现物件引用。（在 `www/`、`adm/daemons/network/dns_master.lpc`、
`cmds/eld/where.lpc` 里也发现了同款 `printf("%O\n", ...)`，但这些都
不在真人玩家会走到的注册/游戏路径上——网页端专用副本、DNS 精灵、巫
师专属指令——本轮判断不在范围内，未处理。）

**另外发现并修复了 3 处 §7.68 死亡/复活软锁**：`d/death/npc/{b,
bgargoyle,wgargoyle}.lpc` 的 `death_stage()` 都有
`if (!ob || !present(ob)) return;` 这种把"角色永久离开"和"角色只是
暂时不在场"混在一起处理的写法，按各文件自己的重试间隔（均为 5 秒）
拆分成"暂时不在场则重试"。

用真实驱动完整验证了两次全新注册（走完英文 id→new→中文名字→登录密
码→身份标识/超级密码→email→个人主页→ICQ→性别→天赋赠礼确认的完整
流程，比 jqxz2008/xkx 系列多了身份标识和个人主页/ICQ 三个额外步骤），
成功进入"南城客栈"，NPC"黄飞鸿""孙悟空""店小二"都正确打招呼；
`score` 显示食物/饮水状态均为"正常"（不是空的，本来就没有 §8.9 那
个 bug）；在"南城客栈"尝试攻击"孙悟空"被正确挡下（"这里不准战斗。"，
合理设计不是 bug）；移动到"朱雀大街"实际攻击了游荡 NPC"疥顶小僧"，
角色被打死，干净地触发"你死了"→"阴阳界"死亡场景→NPC"崔判官"自动
（不需要玩家任何操作）念白+翻生死簿+还阳，把角色送到复活点"荒郊小
店"——`debug.log` 全程保持空白，确认没有任何遗留问题。

### 未继续测试的部分

时间关系，没有测试拜师、购物、留言板（虽然已经看到留言板存在且有历
史留言）。


## 更正（2026-08-05）：§7.68 复活软锁"修复"已撤销

上面提到的"鬼魂离开/不在场时被永久放弃复活流程"曾被当作 AGENTS.md
§7.68 记录的一类 bug 修复（把单次判定改成每 5 秒重试）。经用户指出并
重新审视：这更可能是**有意的游戏设计**，不是 bug——大多数这类档案里
鬼魂根本无法自行移动，所以"不在场"要么从未真正发生，要么是"离开去
在阴间游荡，想回来时再走回这个房间、流程会通过 init() 重新从头开始"
这种有意为之的宽松机制，而不是需要强制追上玩家的错误。强行重试还可能
引入新问题：如果鬼魂之后又走回这个房间，旧的重试和 init() 重新触发的
新一轮流程可能同时运行，导致对话重叠错乱。已把这处改动撤销，恢复成
原始的 `if (!ob || !present(ob)) return;` 单次判定写法（`bmxkx2001`
除外——那份档案里这确实是一个真实存在、经过实际复现验证的 bug：鬼魂
本身完全无法移动，是另一个不相关的 NPC 强行把鬼魂拖走导致的）。详见
AGENTS.md §7.68 顶部的撤销说明。

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BBS_BOARD`、`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 47 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试（2026-08-14，post driver-upgrade re-test）

Round-two re-verification pass against the rebuilt `fluffos` driver
(picks up upstream PRs #1343/#1344) plus the corpus-wide `quest_times`
`%`-operator fix — neither of which touches this lib's own code paths,
but a live re-play was still warranted since this lib was last tested
before the rebuild.

**All previously-documented fixes independently re-verified still in
place** (grepped/read the actual source, not just NOTES.md prose):
`adm/etc/banner` exists as a real file alongside `Banner` (§15k case
fix), `adm/obj/master.lpc`'s `log_error()` still gates the broadcast on
`strsrch(message, "arning:") == -1` (§15w), `/u/npc/log` and
`/u/feizei/log` are both plain files (not directories), `logind.lpc`'s
`get_name()` debug-leak `printf("%O\n", ob);` is gone,
`is_chinese()`/`check_legal_name()` still use the CJK-codepoint /
character-count logic (not the old GBK byte-range check), and the
`d/death/npc/{b,bgargoyle,wgargoyle}.lpc` death files still carry the
ORIGINAL single-check `if (!ob || !present(ob)) return;` shape — the
2026-08-05 §7.68 revocation held, no regression crept back in. The
§7.86 board `replace_program()` sweep fix also spot-checked clean (0
files remaining with both a `BBS_BOARD`/`BULLETIN_BOARD` `inherit` and
a redundant `replace_program()`).

**New standard-checklist items checked this round (not previously
checked in this lib's history):**

1. **`adm/simul_efun/file.lpc`**: `log_file()` (line 7) textually
   precedes `assure_file()` (line 11), but `log_file()` doesn't call
   `assure_file()` at all — no forward-declaration risk here, unlike
   the sibling `mhxy`'s finding this session. No fix needed.
2. **`config.fluffos`'s `maximum evaluation cost`**: was `400000`,
   matching the exact value that caused 100%-reproducible
   `enter_world()`/`make_body()` aborts on the sibling `mhxy` this
   session (and matching this lib's own previously-documented
   `*Too long evaluation.`/`*Can't catch eval cost too big error.`
   preload noise). Raised to `5000000` (matching `mhxy`'s fix).
   Re-verified live: the preload's previously-documented eval-cost
   error categories (`Too long evaluation`, `Can't catch eval cost too
   big error`) are now **zero** across a full boot, vs. the
   previously-documented handful per boot.
3. **§7.106 (`cmds/wiz/update.lpc`'s `present(file, environment(me))`
   crash)**: already fixed (`environment(me) && (obj = present(file,
   environment(me))) && interactive(obj)`) — this lib was one of the
   135 libs covered by the corpus-wide mechanical sweep referenced in
   AGENTS.md §7.106. Live-verified: `update /adm/daemons/band` as
   admin succeeded cleanly (`重新编译 /adm/daemons/band.lpc：成功！`).

**New bug found and fixed (not from the standard checklist, found
while executing this round's required "two rapid reconnects" step):**
the admin account (a wizard) got blocked by the 40-second "刚退出就想
进来？为了降低系统负荷，还是等一小会再连入吧！" quick-reconnect
throttle in `adm/daemons/logind.lpc`'s `get_passwd()`, even though the
guard is written as `!wizardp(user) && ...` (i.e. intended to exempt
wizards). `wizardp(user)` evaluates false at this point in the login
sequence (before `enter_world()` grants full wizard status to the
freshly-restored body), so the exemption never actually fires for
anyone, admin included — reproduced live twice. The byte-identical
sibling `mhxy` hit and fixed this exact gap earlier this session by
adding an explicit loopback-IP exemption alongside the (non-functional
at this point) `wizardp()` check; ported that fix verbatim: a new
`reconn_ip` local captures `query_ip_number(ob)`, and the throttle is
skipped when it's `"127.0.0.1"`, `"::1"`, or a `"127."`-prefixed
string. Verified live: recompiled `logind.lpc` via `update`, then did
two back-to-back quit→reconnect cycles within a few seconds each —
both landed straight back into the game with no throttle message
(previously reproduced the block twice before the fix). This gap was
present in the archive from the original conversion; the
WASM-enablement pass's loopback carve-outs (band.lpc, `encoding()`'s
IP/host-cap gates, `get_id()`'s multi-login cap, `securityd.lpc`'s
`match_wiz_site()`) evidently didn't cover this specific throttle site
when `mhxy` and `mhxyqd` diverged in prior passes — now aligned with
`mhxy`.

**Live re-play** (real driver, `scripts/tmux_mud.sh`, existing admin
account, logging in via `gb → no → id → password`, transiting
`/d/wiz/init` with `9` then `y` each login as documented): confirmed
`look`/`score` render correctly (food/water both "正常", no §8.9
issue), `update` gives real write access, and re-walked the exact
death/resurrection path this lib's original §10.7 pass documented —
moved 南城客栈 → 朱雀大街 (west), attacked 疥顶小僧 (`kill seng`; the
`kill jieding` alias from the original NOTES no longer resolves since
the NPC's id list is `({"jieding xiaoseng", "xiaoseng", "seng"})`, not
a bare `"jieding"` token — a client/id quirk, not a mudlib bug), died,
landed at 「阴阳界」, and 崔判官 auto-ran the full unattended dialogue
→ judgment → "送你还阳" sequence, landing cleanly at 「荒郊小店」 —
identical to the pass documented before the driver upgrade.
`log/debug.log` grew only with expected lazy-compile warnings (unused
locals, a couple of pre-existing signature mismatches) across the
entire session; zero FATAL, zero SIGSEGV, zero new error classes.

**Process/repo hygiene**: driver killed by exact PID (`kill 1638278`,
confirmed dead via `ps`), never `pkill -f`. `git status --short
libs/mhxyqd/` post-test showed only the two genuine fixes
(`config.fluffos`, `adm/daemons/logind.lpc`) plus the admin's own
`data/{login,user}/f/fluffos.o` saves (real gameplay state from this
session — timestamp, kill/death record, stat drain from the death
tested above) — all kept. Six untracked `data/{login,user}/c/chen{ba,
shi,wu}.o` files predate this session (timestamped 2026-08-05, not in
`git ls-files`) and were left untouched, consistent with this lib's own
caution about not deleting unfamiliar test-character residue without
checking history first; `qinfeng`'s committed save files were not
touched.

## §7.100 sweep fix (`ROOM` base-class redundant `replace_program()`)

`#define ROOM "/std/room"`: deleted 550 redundant, live, standalone
`replace_program(ROOM);` lines (kept `inherit ROOM;`) — 548 caught by
the scripted sweep, plus 2 hand-fixed instances baked into the two
copies of this lib's room-building tool (`obj/roommaker.lpc`,
`clone/misc/roommaker.lpc`), same shape as sibling `mhxy`. 8
pre-existing `//`-commented instances remain untouched, confirmed
harmless. Verified via a clean `build-debug` driver boot (0 new
compile errors, port 40050 listening, zero new "cannot replace"/
"cannot bind" `debug.log` lines) plus a raw-socket connectivity check
(login banner rendered correctly) — a handful of transient "Too deep
recursion" errors during a weapon object's lazy compile
(`d/obj/weapon/mace/copperjian.lpc`, `/adm/obj/master.lpc:433`)
appeared well after "Initializations complete" and are unrelated to
this fix (no room/ROOM involvement); boot log growth briefly looked
stalled but was confirmed to be stdio buffering, not a real hang, via
the same connectivity check. No full §10.7 gameplay walkthrough this
pass. The 6 pre-existing untracked `data/{login,user}/c/chen{ba,shi,
wu}.o` files (timestamped 2026-08-05, predating this session) were
left untouched.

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

## AGENTS.md §7.19 sweep (2026-09-01): `enable_player()` reentrancy from `init()`

Same corpus-wide bug class as `mhxy`/`wuhanzhan` (AGENTS.md §7.19): this
lib's `feature/command.lpc` `enable_player()` wrapper (around the raw
`enable_commands()` efun) is reachable from an NPC's `init()` via a
redundant `create()`-then-`init()`-calls-`setup()` (or `reset_me()`
calling `setup()`) chain -- confirmed live via a static scan of every
`init()` body in this lib: 55 NPC/item files call `setup()` directly
or via `reset_me()` from `init()`, after `create()` already called
`setup()` once (which already made the object `living()`). Calling
`enable_commands()` a second time on an already-`living()` object makes
the driver re-invoke that object's own `init()` as a side effect, which
re-enters this same chain while the original call is still on the
stack -- genuine reentrancy, crashing with "Too deep recursion" (most
likely to surface on an NPC's first-ever preload/compile).

`feature/damage.lpc`'s `revive()` and `cmds/std/sleep.lpc`'s `wakeup1()`/`wakeup2()` call `enable_player()` again while the object is still `living()`. This confirms a bare `if (living(this_object())) return;`
guard would be the WRONG fix (it would silently break that legitimate
re-enable) -- used the same true reentrancy-flag fix as `mhxy` instead:
a `nosave private int in_enable_player_now;` set for the duration of the
wrapper's body, guarding only genuine same-call-stack reentrancy while
leaving every legitimate re-enable (revive/wakeup/disguise) unaffected.
`feature/command.lpc`'s `enable_player()` had a single fall-through exit
(no early `return`s), so one guard-at-top + one clear-at-bottom pair was
sufficient. Verified via a single-file `lpcc --batch` compile check
(PASS) -- not individually live-boot-tested.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 5 line(s) in 2 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.


## 深度功能测试（§10.7，2026-10-04）— undefined macro and simul_efun gaps

- 2 file(s) `inherit F_SSERVER;` and no header defines it (2 did not compile: `syntax error, unexpected L_IDENTIFIER, expecting L_STRING or '('`). `#define F_SSERVER SSERVER` in `include/globals.h` (KB 04 §6.2, `scripts/lpc_alias_macro.py`). 0 still fail.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 here-document block(s) repaired (1 with the terminator glued to the last text line, 0 with it indented), so `End of file in text block` no longer hides the room or object behind them: `d/moon/bedroom.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-04）— paths named in another case

The archive comes from a case-insensitive host: files are stored as `BAGUA0.lpc`, `longjing.C`, `d/SHAOLIN/`, the code names them in lower
case (`__DIR__ "bagua0"`, `"tea/longjing"`, `"/d/shaolin/..."`), so the rooms, NPCs and items behind them could not be loaded (a `.C` file is
not an `.lpc` file; KB 03 §4.5). `scripts/lpc_case_paths.py --convert --apply mhxyqd`: 129 file(s) renamed to lower case (`.C` -> `.lpc`,
`.H` -> `.h`) and 2 path reference(s) in 2 file(s) rewritten to the new spelling; 0 skipped, 1 ambiguous. Load check of the 161 objects that were renamed, edited or name a renamed path (HEAD against the working tree, an object is the same under any spelling of its path): 19 PASS -> 137 PASS, 0 that loaded before fail now, 118 more load.

129 files moved (112 `.C`, 17 `.lpc`); mostly under `d/youxia/OBJ` (32), `d/youxia/NPC` (14), `u/tianlin/wuqi` (13), `d/newjob/longzhu` (11). A rescan with `scripts/lpc_warnings.py mhxyqd` is still due: the renamed files are compiled for the first time.

## 深度功能测试（§10.7，2026-10-05）— room base survives a raising NPC

`scripts/lpc_resilient_room.py --apply`: `make_inventory()` of `std/room.lpc` loads each inventory object as `if (catch(ob = new(file)) || !objectp(ob)) return 0;`. `new()` of a file that is not there returns 0 (the room just lacks that NPC), but `new()` of a file whose `create()` raises (a skill file for `set_skill()` this archive never had, a `carry_object()` item that is not there, a header that never shipped) raised inside the room and the room did not load at all. The wrong-case renames of this lib (the section above) make the NPCs behind them reachable for the first time, so a room that holds one with such a content gap would have gone from "NPC missing" to "room missing"; now it loads without that NPC, as it did before. The room base compiles and loads with the change (HEAD against the working tree). KB 03 §4.5.

## 深度功能测试（§10.7，2026-10-05）— tail() simul_efun

`scripts/lpc_add_tail.py --apply`: `cmds/wiz/tail.lpc` calls `tail(file)`, an efun of the MudOS this archive ran on that FluffOS does not have (`Undefined function tail`: the command did not compile). `adm/simul_efun/file.lpc` now defines `void tail(string file)`: the last 10 lines of the file, written to the player. Load check (HEAD against the working tree): 1 of the 1 tail command file(s) failed to load at HEAD, all load now, and the simul_efun file loads. KB 04 §6.2.

## 深度功能测试（§10.7，2026-10-05）— 任务表里的 `.c` 路径与任务守护进程的防护

`scripts/lpc_dynamic_rows.py`：`d/obj/quest/dynamic_location`、`d/obj/quest/dynamic_quest` 里 281 行写的是原档案的 `.c` 路径。转档时文件已改名 `.lpc`，而显式后缀按原样解析，`load_object("/d/x.c")`、`new("/d/obj/quest/x.c")` 返回 0 且不报错（KB 03 §4.2，KB 06 §7.220），所以 `adm/daemons/questd.lpc` 读到的每一行都加载不出来：随机任务和任务物品从未生成，在 `create()` 里直接对结果调用 `tar->set()` 的版本还会崩溃，连带加载它的 cron 守护进程和 `give` 的任务钩子。这些行已改为 `.lpc`；另有 2 行指向的文件两种后缀都不存在（档案缺内容），保持原样。
`scripts/lpc_dynamic_quest_guard.py`：1 处 `spread_quest()` 调用（`init_dynamic_quest()` 的循环里）包进 `catch()`，缺失的任务物品或编译不过的房间只跳过那一个任务，守护进程照常加载、其余任务照常生成。
验证：`adm/daemons/questd.lpc`和 cron 守护进程在新进程里加载（HEAD 一次，工作树三次，选房是随机的）：HEAD 通过 2 个，工作树三次分别通过 2、2、2 个（共 2 个），无回退。

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `std/room.lpc`：`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 OK，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-06）— 编译警告整理

`scripts/lpc_warnings.py mhxyqd --fix`：无用局部变量 2259 个、`varargs` 69 处、转义 50 处、`nosave` 函数 17 个改 `protected`、裸 `return` 7 处，共改动 1204 个 `.lpc`。这些文件在 HEAD 与工作树分别加载（新进程）：1178 -> 1178 通过，无回退；`scripts/lpc_audit_removed_locals.py HEAD` 的 21 条候选都是声明被重建（仍在用的名字保留；有 `#if` 的只有 `d/city/piggy*.lpc`，与被删的名字无关）。手工：`adm/daemons/logind.lpc` `enter_world()` 里的 `if (!silent) { }` 只剩一行被注释掉的进场消息，空的条件判断删去（注释保留）。启动时警告 546 -> 0；新进程启动后登录界面（学生问答、英文名校验）正常。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 28 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 15 个，只在 #if 分支用的声明移进分支 0 个文件；改动 39 个文件，HEAD 与工作树各载入一次无回退（39 objects; HEAD PASS 38, tree PASS 38; regress 0; newly loading 0），这些文件的警告 83 -> 40。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 3）

- `daemon/skill/*-archery.lpc` `practice_skill()`：`(: throw_weapon :);` 只造函数指针不调用（练习本就不该射箭），删去。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 5）

- `d/city/silao.lpc`：`if (msg == "ground") msg == "center";` 应为 `=`。
- `d/youxia/npc/shaolong.lpc`：注释掉的 `chat_msg` 里漏了一行字符串没注释，成了独立语句；一并注释。
- `daemon/skill_wiz/archery/xuanyuan-archery.lpc` `practice_skill()`：`(: throw_weapon :);` 只造函数指针不调用，删去。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["tell"/"finger"] & SVC_KNOWN)) {` 里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 体为空（“无副作用”警告）；把 `#if`/`#endif` 挪到 if 外面（KB 04 §6.10，2026-10-07 那次扫描漏掉了 `! (` 带空格、大括号另起一行的写法）。载入无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["finger"/"tell"] & SVC_KNOWN))` 块里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 为空（“无副作用”警告报在下一句）；把 `#if`/`#endif` 挪到 if 外面（KB 04，2026-10-07 那次扫描漏了 `! (` 加括号换行这种写法）。载入无回退。

## 深度功能测试（§10.7，2026-10-12）：编译警告收尾

本库与 mhxy（梦幻西游青岛站）几乎逐字节相同。mhxy 今天的收尾（提交 a9cd825122a）改过的 40 个文件里，37 个在本库是 token 级孪生（`lpc_twin_port.py classify`），全部 `adopt`；另 3 个（`long.lpc`、两份 `YI.lpc`）本库没有。之后跑 `toolkit_fix.sh` 重扫：能编译的文件里的警告 62 -> 0（11698 个文件可编译，剩下 2 条警告在本来编译不过的文件里）。搬过来的 12 处删 `inherit F_CLEAN_UP` 都逐个核对过：本库自己的扫描都报了 `clean_up() inherited from both`，或继承的 `SSERVER` 与 mhxy 同一文件、本身已带 `F_CLEAN_UP`（KB 08 §10.13）。

**真问题（与 mhxy 相同）：**
- `d/qujing/sanda/npc/pusa.lpc`、`d/qujing/xihai/npc/aoshun.lpc`：关卡前置条件的括号写错（`if (A == "done") || B != "done"` 再另起一行 `)`），两个文件从来编译不过，三打白骨精、西海两关的 NPC 载不进来；改正后能载入。
- `d/obj/cloth/jiasha.lpc` 锦镧袈裟：CLOTH 与 F_UNIQUE 都有 `init()`，`tear` 动作丢了；叶子里两个都调用。

**其余：** 开封擂台 `ground.h`/`colors.h` 表格 guard（含 `u/redrain` 拷贝）、`feature/alias.lpc` 私有 `last_time` 改名 `last_cmd_time`（三花计数器自己的 `last_time` 一直正常存档，不动）、`yg/yaoguai.lpc` 删掉从不读的 `yaoguai_type`、几个 `die/unconcious/kill_ob` 钩子改 `void`、`dns_master.lpc` 空 if、14 个多余 `inherit F_CLEAN_UP`。

验证：改动文件、开封两处目录、`d/city/npc` 全部对象、`/obj/user`、`/std/char` 共 550 个对象，HEAD 与工作树各用新进程载入：508 -> 510 通过（新增 pusa、aoshun），regress 0；删除声明审计 0 项待看。550 个对象载入无回退。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。11 个文件 20 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）；`x op= 浮点` 先把浮点转成整数再运算（系数小于 1 时 x 直接变 0），改为 `x = to_int(x op ...)`：`/daemon/class/wudang/taiji-quan/zhenup.lpc`（`damage *=`）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。

## 负数伤害当作消耗（2026-10-15，KB 06 §7.241）

`receive_damage("neili", -52)`、`receive_damage("qi", -12)` 之类把 `add()` 的负数写进了 `receive_damage()`：本库 `feature/damage.lpc` 对负数伤害报错（或归零），练功/运功时报 `F_DAMAGE: 伤害值为负值` 或消耗失效。已改为正数伤害，内力/精力类改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py`）：`/daemon/skill/evilmove`。

## 内力/精力当作伤害种类（2026-10-15，KB 06 §7.241 第二类）

本库 `feature/damage.lpc` 的 `receive_damage()` 不接受 `jingli`/`neili`/`force` 等种类，`me->receive_damage("jingli", 30)` 之类在练功、绝招、吸取时报 `F_DAMAGE: 伤害种类错误`。7 处改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py` 第二步）。

## 无门派玩家的 family 映射（2026-10-15，KB 05 §7.30 第三种）

`mapping fam = ob->query("family");` 之后直接 `fam["family_name"]`：没有门派（新人或叛师后）的玩家在学习、练功、拜师、进入门派房间时报 `Value being indexed is zero`，而不是作者写好的提示。1 处在声明行加上 `if (!mapp(fam)) fam = ([ ]);`（`scripts/lpc_fix_family_guard.py`）。

## 其他体系的属性名（2026-10-15，KB 06 §7.241 第三类，`--any-file`）

13 个文件（技能、绝招、兵器、书籍、区域 NPC 等）来自侠客行体系（qi/jing/neili），而本库人物是 gin/kee/sen/force：`receive_damage("qi", ...)` 报 `伤害种类错误`，`query("neili")` 永远为 0。按 qi→kee、jing→sen（本库学习/读书指令消耗的就是它）、neili→force、max_neili→max_force、jiali→force_factor 改名（`scripts/lpc_port_es_props.py --any-file`）。

## 治疗/疗伤的属性名（2026-10-15，KB 06 §7.241）

`receive_heal()`/`receive_curing()` 也只接受本库的种类。4 个文件（多为只调用 `receive_heal`/`receive_curing` 的药物、NPC）来自侠客行体系，按 qi→kee、jing→本库学习指令消耗的池、neili→force 改名（`scripts/lpc_port_es_props.py --any-file`）。


## 转码吃掉的引号（2026-10-15，KB 03）

原档在右引号前有一个孤立的 GBK 前导字节，转 UTF-8 时连引号一起丢了（如 `return name + HIM "发作身亡了;`），字符串一直延续到后面，文件编译失败：`/d/obj/books-nonskill/hmeng014`、`/d/wusheng/shijie5`。补回引号（`scripts/lpc_fix_eaten_quote.py`）。

## `->query_(` 笔误（2026-10-15，KB 06 §7.245）

调用不存在的函数 `query_`，call_other 静默返回 0，相关判断永远按 0 计算。改为 `->query(`：`buhui`。

## 技能名拼错：技能文件里拼错自己的名字（2026-10-15，KB 06 §7.249）

技能自己的文件（或它的绝招目录）里，`query_skill()` 读的是差一个字母的自己的名字，永远得 0：“基本功夫要高过本技能”之类的限制从不生效，按等级取招、计算伤害的那一项一直是 0。改为本技能的名字（`scripts/lpc_fix_skill_typo.py` 的 self 判据）：`lingguan-quan`→`lingguang-quan`（`lingguang-quan`）。

## family 映射内联取下标（2026-10-15，KB 05 §7.30）

`ob->query("family")["master_name"]`、`me->query("family")["family_name"]`（泥潭式为 `query("family", ob)[...]`）直接对门派映射取下标：没有门派的人（新玩家、叛师者、大多数 NPC）在 NPC 的打招呼和问话、绝招的门派判断、房间的 `valid_leave` 里报 `Value being indexed is zero`，而不是得到拒绝。1 处（1 个文件）改为 dbase 路径查询 `query("family/master_name")`：有门派时值相同，没有时得 0；原有的判断照常生效（`scripts/lpc_fix_family_index.py`）。给映射赋值的写法未动。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

24 个文件、29 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`），多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/d/city/npc/obj/choupao`、`/d/city/npc/obj/bingfu`、`/u/fly/obj/jinshan`）。本库 NPC 基类 `std/char/npc.lpc` 的 `carry_object()` 第一句是 `if (file->query_unique())`，对不存在的文件直接 call_other，驱动在这里报 `call_other() couldn't find object`，`new()` 来不及返回 0，所以只要 NPC 带着一件本库没有的物品就载入不了（调用处加判断对它无效）。在它前面补 `if (!objectp(load_object(file))) return 0;`（`--base`），缺的物品就跳过，NPC 照常载入；上面那些调用处同样改成带判断的块（基类以后改回去也不怕）。载入检查：改动的文件改前能载入 1 个，改后 23 个（22 个原来载入不了），没有退步；其余 2 个另有原因（多为 `set_skill()` 了本库没有的武功）。

## 去掉的预定义宏 `SAVE_EXTENSION`（2026-10-18，KB 04 §6.11）

老版 MudOS 给每个 LPC 对象预先定义了 `SAVE_EXTENSION`（`".o"`）；FluffOS 的 ChangeLog（COMPAT_BUSTER 一条）把它删了，改用 `__SAVE_EXTENSION__`。本库没有自己 `#define` 这个宏，用到它的文件一律 `Undefined variable 'SAVE_EXTENSION'`，整个对象载入不了。改成 `__SAVE_EXTENSION__`（`scripts/lpc_fix_predefined_macro.py`）：`adm/daemons/network/netmail.lpc`。`netmail` 是网络邮件守护进程（本库缺 `mailer.h` 等头文件，改后仍载入不了）。改后用 `lpcc` 逐个载入这些对象：0 个通过，1 个还有别的错误（`adm/daemons/network/netmail`：/adm/daemons/network/netmail.lpc:17: error: Cannot #include mailer.h）。

## 蓬莱三星的 `ref()` 是保留字（2026-10-18，KB 04 §6.14）

福星、禄星、寿星（`d/penglai/npc/`）里有一个函数叫 `int ref ()`，`call_out("ref", 20)` 去调它；`ref` 在 FluffOS 里是关键字（引用），`unexpected L_REF`，三个 NPC 都载入不了。函数和 `call_out` 都改叫 `reff`（本系里 dtxyzjb、zitengzhan 早就这么改，`call_out` 却没跟着改）：`d/penglai/npc/luxing.lpc`、`d/penglai/npc/shouxing.lpc`。改后载入：2/2 通过。

## `d/moon/obj/poem` 两句诗丢了收尾的引号（2026-10-18，KB 03 §4.6）

`string *poem` 数组里 `"不放玉花飞堕地，留在广寒宫阙。,` 和 `"把酒送春春不语，黄昏却下潇潇雨。,` 的收尾引号没了（转码时跟半个汉字一起丢了），下一行的开引号把字符串合上，后面的诗句成了代码：`Illegal character 0xe6`，整个物件载入不了。补回 `",`。载入：通过。

## `d/shendian/obj/niepan` 的收尾引号变成了私用字符（2026-10-18，KB 03 §4.6）

`set("long", HIR"……五种符号<U+E4D4>NOR);` 里本该是 `"` 的位置是一个私用区字符（转码时半个汉字加引号被换成了它），`Illegal character 0xee`，整个物件载入不了。换回 `"`。载入：通过。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 6 个对象设了本库没有文件的武功（10 个名字，最多的是 `strike`、`cuff`、`qiankun-danuoyi`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：6 个里 4 个通过，其余 2 个停在别的错误上（`d/city/obj/npc/zhong`：*No program in object '/d/city/obj/npc/zhong'!；`d/wuguan/npc/master`：*No program in object '/d/wuguan/npc/master'!）。（`scripts/lpc_guard_set_skill.py`）

## 通向不存在房间的出口，按对面房间的回头出口改正（2026-10-18，KB 06 §7.257）

房间出口 `"west": __DIR__"xxx"` 指向的文件本库没有，玩家走过去就被卡住（笔误、改过名的房间，或者没带进档案的编号房间）。对面的房间存在、并且它相反方向的出口正好指回这个房间，说明出口原本就是通向它：`/d/qujing/baoxiang/gongmen` 的 `west`：`jitan1` → `jitan`；`/d/qujing/biqiu/jie4` 的 `north`：`jitan1` → `jitan`；`/d/qujing/chechi/xinshi` 的 `south`：`jitan6` → `jitan`；`/d/qujing/fengxian/shikou` 的 `up`：`jitai1` → `jitai`；`/d/qujing/jinping/fumen` 的 `north`：`jitan1` → `jitan`；`/d/qujing/jisaiguo/centermarket` 的 `north`：`jitan1` → `jitan`；`/d/qujing/nuerguo/towna2` 的 `north`：`jitan1` → `jitan`；`/d/qujing/qinfa/qiankun` 的 `north`：`jitan1` → `jitan`；`/d/qujing/tianzhu/jiedao18` 的 `north`：`jitan1` → `jitan`；`/d/qujing/wudidong/temple-houdian` 的 `south`：`jitan1` → `jitan`；`/d/qujing/wuji/square` 的 `south`：`jitan1` → `jitan`；`/d/qujing/yuhua/fumen` 的 `west`：`jitan1` → `jitan`；`/d/qujing/zhuzi/gulou` 的 `up`：`jitan1` → `jitan`。改动后每个出口都能解析到本库的文件（`scripts/lpc_fix_dead_exits.py`；目标在运行时本来就能载入的库——虚拟房间——不动）。

## 补回本库没有的基类文件（2026-10-18，KB 04 §6.15）

下面这些基类本库没有，继承它们的对象（房间、NPC、物品）整批载入不了（`inherit XXX;` 的宏没定义，或者 `inherit "/std/…";` 的文件不在）。同系的库里有同名文件，两库有大量逐字节相同的文件（亲缘关系），所以从那边原样拷来，缺的宏补进全局头文件 `include/globals.h`：`/std/weapon/unarmed`（宏 `UNARMED`）←sjsh，1 个对象继承它，抽样 1/1 载入。每个基类补回后单独载入、再抽样载入使用它的对象，基类载不进来或者一个用户也载不进来的就撤掉（本库撤掉了它们，不再补）。（`scripts/lpc_restore_bases.py`）

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 18 处、18 个文件：`dagonforce`→`dragonforce`（4 处）、`dragon-step`→`dragonstep`（4 处）、`yange_blade`→`yange-blade`（3 处）、`hellfire_whip`→`hellfire-whip`（2 处）、`lahua-shou`→`lanhua-shou`（2 处）、`changqaun`→`changquan`（2 处）、`cuixi-zhang`→`cuixin-zhang`（1 处）。（`scripts/lpc_fix_skill_names.py`）

## 技能基类丢了“预备武功”那一段（2026-10-19，KB 06 §7.262）

`feature/skill.lpc` 有 `skill_map`/`map_skill()`，却没有预备武功（`prepare_skill`）这一块：变量 `skill_prepare`、`prepare_skill()`、`query_skill_prepared()`、`query_skill_prepare()`。来自 xkx 系列的 NPC 在 `create()` 里调用 `prepare_skill("cuff", ...)`，于是 `Undefined function prepare_skill` 整个 NPC 载入不了。从同系的 xkx100 把这一块原样补回（声明加在 `skill_map` 后面，函数加在文件末尾），受益 NPC 2 个：`d/city/obj/npc/zhong`、`d/wuguan/npc/master`。（`scripts/lpc_transplant_function.py`）

## 全局头文件丢了 3 个宏（2026-10-19，KB 04 §6.16）

`/include/globals.h` 里没有定义 `WEAPON_OB`、`MAILDIR`、`F_DISASTER`，用到它们的物件（名单里 4 个）编译时报 `Undefined variable`/`Undefined function`，整个物件载入不了（编译器在第一个未定义的名字上停下，后面的错误和警告都看不到）。同系的库在各自的头文件里都有这几行：照其中和本库共有文件最多的那个库，原样补到 `/include/globals.h` 最后一个 `#define` 之后，宏体里出现的路径在本库里都存在。补完后名单里有 1 个载入，其余还差别的东西。（`scripts/lpc_restore_defines.py`）

## 同一个 init() 写了两遍、内容不同（2026-10-19，KB 06 §7.265）

`d/youxia/npc/maihuanu1` 里 `init()` 定义了两次（一个加 `buy`/`work` 之类的指令，另一个再加 `list`/`block_cmd`），驱动报 `Redeclaration of function 'init'`，整个物件载入不了。两处作者本来都要：把第二个 `init()` 里的 `add_action(...)` 并到第一个 `init()` 末尾，删掉第二个。（`scripts/lpc_merge_dup_init.py`）

## 找不到父类函数的 ::fn() 调用（2026-10-19，KB 06 §7.259）

`/d/city/npc/duguoyin.lpc`共 1 个物件里写着 `::create();`、`::init();` 这类调用，而它们继承的基类并没有这个函数。老驱动把这种调用当成什么都不做、返回 0 的空调用，本驱动在编译时报 `Unable to find the inherited function 'init'.`，整个物件载入不了。这些物件的错误只有这一种（其他错误清掉之后才露出来的），逐个删掉这些调用（`return ::fn(...)` 改成 `return 0;`）。（`scripts/lpc_fix_dangling_super.py`）

## 出口指向不存在的房间（2026-10-19，KB 06 §7.257）

下列房间的出口写的文件不存在，而对面恰好只有一个房间的出口指回本房间，所以按对面的房间改正（笔误、大小写、路径少了一级）：

- `/d/qujing/wuji2/shandao3.lpc` 的 `west` 出口：`guankou` → `goukano`
- `/d/qujing/wuji2/shandao4.lpc` 的 `east` 出口：`guankou` → `goukano`

改后房间照常载入（与 HEAD 逐个对比，没有退步），出口现在指向存在的房间。

## 区域物件的零碎修正（2026-10-19，KB 06 §7.267–§7.271）

- `/d/city/obj/npc/daiyu.lpc` 的 `#include "/u/fly/npc/npc.h"` 改成 `/d/city/obj/npc/npc.h`（巫师目录 `/u/…` 不在档案里，头文件的唯一副本在区域里）

逐个物件与 HEAD 对比载入，没有退步。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 载入不了的零碎文件（2026-10-19，KB 03 §4.7、KB 04 §6.10）

- `daemon/class/yaomo/xueshan/cuixin-zhang/cuixin.lpc` 的一句出招描述里夹着一个 NUL 字节（`接着\0:`），`d/lingtai/obj/yuanpinzhu.lpc` 的第一行注释里也有一个（`张天师\0,`）：驱动报 `Illegal embedded NUL byte (0x00) in source`，技能和物件都载入不了。删掉 NUL，其余文字不动。

逐个载入与 HEAD 对比，没有退步。

## 标准整理轮，第二轮（2026-10-19，`scripts/toolkit_fix.sh`）

本库在新驱动下重扫，机械修复：3 个未使用的局部变量，1 处重复的 inherit。修后与 HEAD 逐个物件对比载入，没有退步。

## 补回丢失的标点（2026-10-19，KB 03 §4.6）

转换时丢掉的分号、逗号、引号或文件末尾的 `}`，共 1 个文件，修前 HEAD 载入失败。别的库里同路径的完好副本只比这里少几个标点，按它补回（括号里是那个库）：`/d/jz/npc/jiang.lpc`（dtxyzjb）。修后与 HEAD 逐个对比载入：这 1 个物件全部载入，没有退步（`scripts/lpc_restore_from_twin.py`、`lpc_fix_eaten_quote.py --comma`、`lpc_fix_eof_braces.py`）。

## `x != "a" || x != "b"` 和 `x == "a" && x == "b"`：同一个值的比较链永远成立/永远不成立（2026-10-20，KB 06 §7.282）

`if (arg != "wan" || arg != "丸") return notify_fail(...)` 对任何 `arg` 都为真，`dir == "south" && dir == "north"` 永远为假：条件下面的守卫要么永远拦、要么永远不拦。作者要的是“既不是 A 也不是 B”（`&&`）或“是 A 或 B”（`||`）。`!=` 链的 `||` 改成 `&&`（仅当条件下面是 `return` 的拒绝/守卫），`==` 链的 `&&` 改成 `||`（`scripts/lpc_fix_cmp_chain.py`）。改动：`/daemon/class/mojie/liejiuquan/ball.lpc`（1 处）、`/daemon/class/mojie/lingguang-quan/shoot.lpc`（1 处）。

## `member_array('/', str)` 改为 `strsrch(str, "/")`：字符字面量的 member_array 按字节搜索（2026-10-20，KB 06 §7.283）

`member_array('/', str)` 里的 `'/'` 是整数，驱动按 UTF-8 **字节**搜索，返回字节偏移（带第三个参数时起点也是字节）；最新的 FluffOS（923cdbc0）在字符串里有非 ASCII 文字时，对每个调用点警告一次（`Warning: member_array(int, string) searches BYTES`）。而 `str[0..idx-1]` 按字符切，中文字符串会在错误的位置截断。改为 `strsrch(str, "/")`（找不到同样返回 -1，按字符计数；`scripts/lpc_fix_member_array_char.py`，JSON 编码器等少数几处手改）。改动：`/adm/daemons/vrm_server.lpc`（1 处）。

## `call_out_info()` 的每一项只有 3 个元素（2026-10-20，KB 06 §7.287）

驱动返回的是 `({ 物件, 函数, 延迟 })`，不带 call_out 的参数，旧代码读第 4 项 `info[i][3]`（`callouts` 指令、`calloutd`、`cod` 工具）一读就报 `Array index out of bounds`，指令从第一行起什么也打印不出来。改为 `(sizeof(info[i]) > 3 ? info[i][3] : 0)`（`scripts/lpc_fix_callout_info.py`）。改动：`/cmds/adm/callouts.lpc`（1 处）、`/cmds/arch/callouts.lpc`（1 处）、`/cmds/wiz/callouts.lpc`（1 处）。

## 浩劫系统 `verdict_time()`：领头玩家已经离线时 `lead->name()` 报错，戒严不解除（2026-10-20）

三十分钟后收场时 `lead`（接战书的玩家）若已退出游戏就是 0，`lead->name()` 在宣布战果的 `message()` 里报错，后面的 `LOGIN_D->set_madlock(0)` 不再执行，戒严一直保持，`quit` 指令因此对所有人关闭。改为 `(lead ? lead->name() : "各派豪杰")`。改动：`/feature/back/disaster.lpc`（2 处）、`/feature/disaster.lpc`（2 处）。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 21 处）。改动：`/clone/medicine/liushen.lpc`（1 处）、`/cmds/wiz/dns.lpc`（1 处）、`/cmds/wiz/finger.lpc`（1 处）、`/d/city/mjlady3.lpc`（3 处）、`/d/shendian/babu/obj/longzhua.lpc`（4 处）、`/d/wiz/npc/jing.lpc`（3 处）、`/daemon/class/bonze/lunhui-zhang/puzhao.lpc`（1 处）、`/daemon/class/fighter/bawang-qiang/bailie.lpc`（1 处）、`/daemon/class/mojie/evilfight/dragonshoot.lpc`（3 处）、`/daemon/class/mojie/evilsword/16slash.lpc`（1 处）、`/daemon/class/mojie/segokee/mindshock.lpc`（1 处）、`/www/cgi-bin/board_h.lpc`（1 处）。

## `callouts`：`sizeof(info[i]) == 4` 把每一行都挡掉了（2026-10-20，KB 06 §7.287）

驱动的 `call_out_info()` 每项只有 3 个元素，输出行前的守卫 `if (sizeof(info[i]) == 4)` 永远不成立，指令只打印表头。改为 `>= 3`。改动：`/cmds/adm/callouts.lpc`（1 处）、`/cmds/arch/callouts.lpc`（1 处）、`/cmds/wiz/callouts.lpc`（1 处）。

## `socket` / `dumpsocket` 指令：`dump_socket_status()` 驱动里没有（2026-10-20，KB 06 §7.291）

这些巫师指令 `write(dump_socket_status());`，MudOS 的 efun 在 FluffOS 里不存在，指令编译不过。在模拟 efun 文件里补了 `dump_socket_status()`：用 `socket_status()` 排出同样的表（没有 sockets 包的构建，比如 WASM，只有表头；`scripts/lpc_add_sefun.py dump_socket_status`）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## sefun `cat()`：缺文件时 `write(0)` 报错（2026-10-20，KB 06 §7.297）

`void cat(string file) { write(read_file(file)); }`：文件不存在（压缩包没带的欢迎/公告文件，或只有运行中的 mud 才会写的日志）时 `read_file()` 回 0，`write(0)` 在本驱动里报 `Bad argument 1 to receive()`，调用者（登录对话、`cat` 指令）被中断；老驱动什么也不打印。改成 `write(read_file(file) || "");`（`scripts/lpc_fix_cat_unchecked.py`）。改动：`/adm/simul_efun/file.lpc`。

## 访客计数 `howmany_visitor()` 读文件不检查（2026-10-20，KB 06 §7.301）

`howmany_visitor()` 读访客计数文件（`VISITORS` / `COUNTER` / `BBSVISITOR`，只有运行中的 mud 才会写；`.gitignore` 把它排除在仓库之外），新检出的树里没有，`read_file()` 回 0，`sscanf(0, ...)` 报错。这份副本登录时不一定走到它，但调用时同样会出错。在读文件之后加了 `if (!stringp(content)) return 0;`（xkx100、xiakexing100、zzfy 早先的写法，`scripts/lpc_fix_visitor_count.py`）。改动：`/www/cgi-bin/logind.lpc`、`/www/relative/logind.lpc`。

## `setmission`：`explode(read_file("/adm/daemons/wizmission"))`（2026-10-21，KB 06 §7.326）

巫师命令 `cmds/wiz/setmission` 读 `/adm/daemons/wizmission`（归档里没有，由这条命令自己写），`explode(0)` 抛错，读在写之前所以这个文件永远建不出来。`read_file(...) || ""`，第一次用时走 `write_file()` 新建的分支。mhxy 和 mhxyqd 同一处。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库现有的 NPC 文件里没有字面写成空 `chat_msg` 的（扫描只认 `set("chat_msg", ({ }))`）；守卫挡的是运行时才为空的列表和以后新增的 NPC。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/std/char/npc.lpc`（共 1 个文件）。

## 巫师命令不带参数时对 0 调用 efun（2026-10-21，KB 06 §7.336）

巫师（管理员）把命令敲成不带参数时，驱动把 0 传给字符串参数；下面的命令第一句就把这个 0 交给 efun，运行时报 `Bad argument 1 to ...`，这条指令从来没有用过。用 `scripts/lpcc_bare.py` 不登录、在一次 `lpcc` 求值里以 0 调用 `main()` 逐个确认后，由 `scripts/lpc_fix_bare_arg.py` 在第一处使用参数的语句前加守卫：文件自带 `int help(object me)` 的，守卫是 `if (!arg) return help(me);`（`help()` 定义在 `main()` 之后的 1 个文件补了原型 `int help(object me);`，否则编译报 `Undefined function help`）。改动（1 个文件，括号里是接住 0 的 efun）：`/cmds/adm/dumpprog.lpc`（`new`）。加载检查 HEAD 与工作树对照，没有退步。

## `cron.lpc`：`emery()` 用循环外的下标，第一次越界就让 cron 停摆（2026-10-21，KB 06 §7.345）

怪兽入侵事件 `emery()`（`/adm/daemons/cron.lpc`）末尾 `for (m = 0; m < sizeof(user); m++) user[i]->set("kill_guaishou", 1);`：`i` 是前面随机选的地区下标，循环变量 `m` 没用上，同一个玩家被标记 `sizeof(user)` 次，在线人数不到 `i + 1` 时下标越界（`Array index out of bounds`，yueyingqiyuan 管理员扫描里的控制台行；`call /adm/daemons/cron->emery()` 一个人在线时四次里三次抛错）。`init_cron()` 在 15 分钟的整点调用 `emery()`，之后才 `call_out("init_cron", 60)` 重新排自己：抛错之后重排没有执行，玩家自动存盘（`autosave()`）、动态任务刷新（`TASK_D->init_dynamic_quest()`）和后面所有事件在这次启动里都停了。改成 `user[m]`（yueyingqiyuan 上实测：连续六次 `emery()` 都正常返回）。这个标记档案里没有任何地方读它（`go.lpc` 里的用法是注释掉的）。

## 观礼台 `d/city/under.lpc`：`wait_and_start()` 里的 `fan` 没赋值，比武开不了（2026-10-21，KB 06 §7.346）

接受挑战（`defend`）两秒后 `wait_and_start()` 调用 `fan->command("chat ...比武开始")`，`object fan;` 声明了却没有 `fan = load_object(__DIR__ "npc/fan");`（dtxywzxzb 的同一份文件有），抛错之后两条 `kill` 和 `call_out("finish_match", 300)` 都不执行，比赛不开始。补上这一句（`npc/fan.lpc`、`ground.lpc` 本库都有）。

## 忆如鞭「天地同泣」：`weapon` 没赋值（2026-10-21，KB 06 §7.348）

招式描述里读 `weapon->query("name")`，`weapon` 从未赋值，每次使用都抛错。补 `weapon = me->query_temp("weapon");`，没装备武器时提示一句（同目录的 `yue.lpc` 要求拿鞭子，这里不加类型限制）。改动：`/daemon/class/shushan/yirubian/tiandi.lpc`。

## 拼错的 `call_out()` / `input_to()` 目标（KB 06 §7.349，2026-10-21）

计时器或输入提示给驱动的函数名和文件里定义的差一个字母；驱动对不存在的函数静默不理，所以对应的计时从来没有触发过。调用和配套的 `remove_call_out()` 改成已定义的拼法：`find_seal`：`disapprear` → `disappear`（法术产生的封印十分钟后从不消失）。改动：`/d/jjf/obj/find_seal.lpc`。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 31 条注册（22 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/d/changan/pinqiting.lpc`（`do_pass`、`do_resign`）、`/d/city/npc/duguoyin.lpc`（`do_vendor_list`）、`/d/city/npc/work.lpc`（`do_buy`、`do_list`）、`/d/city/obj/clloth.lpc`（`do_gan`）、`/d/city/obj/jia.lpc`（`do_gan`）、`/d/city/obj/npc/baochai.lpc`（`do_mo`）、`/d/dntg/sky/bishagong.lpc`（`do_ji`）、`/d/eastway/npc/petboss.lpc`（`do_cost`、`do_list`、`do_upgrade`）、`/d/eastway/petboss.lpc`（`do_cost`、`do_list`、`do_upgrade`）、`/d/lingjie/npc/guanli-officer.lpc`（`do_loan`） 等共 22 个文件。最多的函数名：`do_fuming` 5 处、`do_list` 3 处、`do_vendor_list` 2 处、`do_gan` 2 处、`do_mo` 2 处。

## 对象路径里的 `..`：`new(__DIR__ "../obj/x")` 报 `Read access denied`（2026-10-22，KB 06 §7.351）

`__DIR__` 是当前文件所在目录（带结尾斜杠），`__DIR__ "../obj/x"` 就是 `/d/zhiye/npc/../obj/x`；驱动的 `legal_path()` 不接受带 `..` 的路径，`new()` / `load_object()` 直接抛 `*Read access denied.`（实测，`find_object()` 对它答 0）。走库自己的 `carry_object()` / 房间 `objects` 表的路径，库的基类会先规范化，能用；直接把路径交给 `new()` / `clone_object()` / `load_object()` / `move()` 的不行，调用到那一步才报错。改成规范化后的绝对路径（`scripts/lpc_fix_dotdot_dir.py --direct`）：`/d/wudang1/npc/xiaocui.lpc`（`__DIR__ "../obj/nuerxiang"` → `"/d/wudang1/obj/nuerxiang"`）。

## 缺失物品的 `new()` / `carry_object()` 调用链加了保护（2026-10-22，KB 06 §7.73 补充）

`new(路径)->move(...);` / `carry_object(宏("x"))->wear();` 这类语句，路径指向的文件在这个压缩包里没有：`new()` 返回 0，`->move()` 在 0 上报 `Bad argument 1 to EFUN call_other()`。在 `create()` 里这个对象永远加载不了，在 `reset()` 里第一个缺失物品之后的刷新每次 reset 都被跳过。1 个文件里 3 处（`new`）改成 `{ object new_ob = new(路径); if (new_ob) new_ob->move(...); }`（`scripts/lpc_guard_carry_object.py --new`：路径按这个文件自己看到的宏解析，宏名冲突、虚拟对象路径一律跳过）。 对这 1 个改动文件做加载检查（HEAD 与工作区对比）：HEAD 能加载 1 个，现在 1 个（新增可加载 0 个，回归 0 个）。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/moneyd.lpc` ← aoxiangtianji：`price_str()`（8 处调用）；`/adm/daemons/natured.lpc` ← mnhf：`room_event()`（1 处调用）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 4 个函数没有补（inquiry 2, other 1, chat_msg_combat 1）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/cmds/usr/bangzhu.lpc`:`confirm_l_choice`、`/d/city/obj/npc/baochai.lpc`:`ask_tea`、`/d/death/npc/yanluowang.lpc`:`ask_cancel`、`/d/xueshan/obj/hufabird.lpc`:`saysth`。

## 运行期目录 `log/nosave` 不存在，写日志的 `write_file()` 直接报错（2026-10-22，KB 03 §4.3 补充）

这个库的 35 个文件里有 53 处 `write_file("/log/nosave/...")` / `log_file("nosave/...")`（`static` 改 `nosave` 时连字符串里的日志路径一起改了，原来是 `log/static/`）：`nosave/CRASHES`、`nosave/PURGE`、`nosave/using` 等。压缩包和站点包里没有这个目录，`write_file()` 在目录不存在时抛 `*Wrong permissions for opening file /log/nosave/... for append. "No such file or directory"`，调用它的函数（杀人记录、重启记录、`call` 日志……）当场中断。把 `log/nosave` 记进 `scripts/wasm_keep_dirs.txt`（站点和 pristine 树都按它建空目录）；没有把字符串改回 `static`。证明（`scripts/lpcc_eval.py`，`catch(write_file("/log/nosave/ZZTEST", ...))`，fqyy2 / hy5 / bmxkx2001 的新进程）：补目录前报上面的错误，补后写成功。

## 家丁 NPC 用了库里没有的函数式宏 `CLOTH_OB()` / `WEAPON_OB()`，加载不了（2026-10-22，KB 04 §6.16 补充）

`d/wuguan/npc/jiading.lpc` 和 `jiading1.lpc`（武馆前院 `qianyuan` 的守卫）写 `carry_object(CLOTH_OB("cloth"))->wear(); carry_object(WEAPON_OB("changjian"))->wield();`：`CLOTH_OB` 在这个库里没有定义（`Undefined function CLOTH_OB`），`WEAPON_OB` 在 `include/globals.h` 里是一个裸路径字符串 `"/d/obj/weapon/"` 而不是带参数的宏，`WEAPON_OB("changjian")` 展开后是 `"/d/obj/weapon/"("changjian")`，语法错误：两个 NPC 都没有程序。同目录的别的 NPC 用的是 `__DIR__ "obj/cloth"`（区域自己的布衣）和 `/d/obj/weapon/sword/changjian`（`dongfangying`）。改成这两条路径。证明（`scripts/lpcc_eval.py`）：HEAD 两个 NPC 编译失败，工作区两个都能 `new()`，各带 2 件物品并且都已装备。

## 不带前导斜杠的物品路径：缺失物品的 `new()` / `carry_object()` 调用链加了保护（2026-10-22，KB 06 §7.73 补充）

`carry_object("d/city/obj/jiasha")->wear();` 这类路径不带前导斜杠的写法在这个驱动里按根目录解析（`new("d/city/obj/changjian")` 能加载 `/d/city/obj/changjian`），所以和带斜杠的一样：文件不在压缩包里时 `new()` 返回 0，`->wear()` 在 0 上报 `Bad argument 1 to EFUN call_other()`，整个 NPC 加载不了。此前的保护工具把这种写法当作「相对当前目录，没法判断」跳过了。4 个文件里 4 处（`obj/weapon/sword`）改成带保护的块（`scripts/lpc_guard_carry_object.py`）。 对这 6 个改动文件做加载检查（HEAD 与工作区对比）：HEAD 能加载 0 个，现在 6 个（新增可加载 6 个，回归 0 个）。

## `log/` 下的日志子目录没有人建：写日志的 `write_file()` / `log_file()` 报错（2026-10-22，KB 06 §7.358）

这个库的代码往 `log/` 的 1 个子目录写日志：`log/vote`（`d/wiz/votebox.lpc`）。压缩包、`git clone` 和站点包里都没有这些目录（本地启动没有写过它们，`gen_keep_dirs.py` 没记），`write_file()` 对不存在的目录抛 `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"`，调用它的函数在写日志那一行中断，后面的奖励、标志、步骤都没有执行。本库的 `log_file()` 是 `write_file(LOG_DIR + file, text)`，目录不存在就抛同样的错误（实测）。把 `log/vote` 记进 `scripts/wasm_keep_dirs.txt`（`scripts/lpc_keep_log_dirs.py`；站点和 pristine 树按它建空目录）。证明（`scripts/lpcc_eval.py`，在 `/adm/daemons` 这类目录下的求值对象里写 `/log/zzdirprobe/...`，新进程）见 KB 06 §7.358 的实测表。

## `(: 函数名 :)` 指针指向本库没有的函数：只含这个指针的行加了注释（2026-10-22，KB 06 §7.355 补充）

`inquiry` / `item_desc` / `chat_msg*` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：用到时（`ask`、`look`、NPC 闲聊）驱动抛 `*Undefined lfun pointer called: 函数名`，这一拍心跳的后半段被跳过。这些函数没有可以补回的来源（别的库同一路径的文件里没有，或者它还要用本库没有的东西），所以 3 个文件里 4 行只含这个指针的行（`"茶": (: ask_tea :),` `"tea": (: ask_tea :),` `"cancel": (: ask_cancel :),`）加了注释，原文保留并写明原因，这一项当作没有这个话题 / 物品 / 闲聊条目（`scripts/lpc_fix_dangling_lfun.py`；`#include` 的文件在库里缺失的对象、指针不在整行上的写法没动）。 前提（`function_exists()`）和加载检查（HEAD 与工作区对比，本库改动的 `.lpc` 文件）的结果见 KB 06 §7.355：没有一个回归。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 3 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）。

本库 3 处（2 个文件）：拼名字的赋值 3 处。例：`name[0..1]` → `name[0..0]`（`/d/nanhai/npc/master.lpc:104`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：15 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 15 处（8 个文件）：`if (strlen(arg) > 20) return notify_fail("标题过长,请控制在10个中文字符以内！\n");`（`/cmds/usr/news.lpc:158`）；`if ((strlen(name) < 4) || (strlen(name) > 16)) {`（`/d/city/npc/huangfeihong.lpc:49`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 16 个文件；茶馆猜诗 `mixup` 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 血条 / 表情标题按字节算显示宽度（2026-10-23，KB 06 §7.365）

老档把汉字当两字节：`bar_string[0..(val * N / max) * 2 - 1]` 把「格数」换成字节下标，半格血条在本驱动（按字符算区间）上会整条画满；巫师表情 `edemote` 的 `repeat_string("─", 13 - (strlen(emotion) / 2))` 也会少减汉字宽度。`scripts/lpc_fix_display_pad.py`：去掉 CJK 血条 / 空白条上的 `* 2`（`jings`/`qis` 赋值和 `blank_string3[0..(23-a)]` 的 23→11 一并改），表情标题去掉 `/ 2`；ASCII 空格的 `none_string` / `empty_string` 仍保留 `* 2`（一格两个空格）。本库 8 处（4 个文件）。证明（`lpcc_eval.py` hhsj）：`tribar_graph(6,9,12)` 在 HEAD 画出整条 12 个■，改后为 6 个■+3 个□；麻将 `strlen(tempB)/2` 是两字符牌码，未改。


## 阿修罗界出口仍指向 /u/tianlin（2026-10-23，KB 06 §7.369）

可玩的阿修罗区域已在 `/d/xiuluo/`（或 `/d/axiuluo/`、`/d/axlj/`），出口仍写作者目录 `/u/tianlin/阿修罗界/…`。`scripts/lpc_fix_tianlin_xiuluo.py` 在目标存在时改写，并优先跟源文件所在区名。本库 24 处。证明：shenmo `diyu5` HEAD 下向 `/u/tianlin/…/diyu6`，改后 `/d/xiuluo/diyu6` 可加载；sjshwzb `lu1` enter → `/d/axiuluo/lu2`。


## 黑风山 pusa1 用未声明的 ob 且函数外残留 call_out（2026-10-27，KB 06 §7.348 Also）

`d/qujing/heifeng/npc/pusa1.lpc` 的 `announce_success(object who)` 写成 `if (!ob->query("obstacle/hf"))`（`Undefined variable 'ob'`），同目录 `pusa.lpc` 是 `who->query("obstacle/hf") == "done"`；`who->save(); }` 之后还残留 `call_out("die"...); return; }`，落在函数外（`unexpected L_STRING`），对象无程序。改成与 `pusa` 相同的门，并删掉残留语句。证明：HEAD 加载失败；改后加载成功。


## 雪山 obj/hufabird set_level 缺 }（2026-10-27，KB 04 §6.28 Also）

`d/xueshan/obj/hufabird.lpc` 的 `set_level` 在 `setup();` 后少了一个 `}`，后面的 `int heal_up()` / `leave` / `invocation` / `die` 都嵌进了 `set_level`（`unexpected '('`），对象无程序；同目录 `npc/hufabird.lpc` 正常关闭。顺带：`messege_vision`→`message_vision`，`return : die()`→`return ::die()`，以及无 `saysth` 的 `(: saysth :)` 按 7.355 注释掉。证明：HEAD 加载失败；改后加载成功。


## 洗衣盆 is_container 映射缺值编不过（2026-10-27，KB 04 §6.28 Also）

`d/gao/obj/pen.lpc`（或 `d/qujing/gao/obj/pen`）的 `is_container()` 写成 `set("objects", ([ "/u/bula/gao/obj/kaoji" ]));`：映射只有键没有值（`unexpected ']'`），对象无程序。同族 hy5 / xyj2000 已把该函数注释掉。改成标准的 `return 1;`。证明：HEAD 加载失败；改后加载成功。


## 月宫 quest/road 模板缺 index（2026-10-27，KB 06 §7.348 Also）

`d/moon/quest/road.lpc`（及误放在 `npc/road.lpc` 的副本）出口写 `sprintf("%d", index ± 1)`，却没有像 `road1`…`road10` 那样声明 `int index = N;`（`Undefined variable 'index'`），对象无程序。补上 `int index = 5;`（中间段，东西出口都能落到已有房间）。证明：HEAD 加载失败；改后加载成功。


## 星君/罗汉模板缺 ID 宏（2026-10-27，KB 06 §7.348 Also）

`d/dntg/sky/stars/star.lpc` 与 `d/nanhai/luohan/npc/luohan.lpc` 用 `title[ID]` / `first_name[ID]`，真正带号的副本是 `#define ID N` 再 `#include` 本文件；单独编译模板时 `Undefined variable 'ID'`。加 `#ifndef ID` / `#define ID 0` / `#endif`，带号 include 仍用各自的 N。证明：HEAD 模板加载失败；改后模板与 `stars/5`、`luohan5` 均加载成功。


## 雷神 check 在 stop_fight 定义之前调用且 call_out 缺逗号（2026-10-27，KB 04 §6.28 Also）

`d/qujing/start/24/1.lpc` 的 `check()` 里调用 `stop_fight(who)`，函数却写在后面（`Undefined function stop_fight`）；`call_out("lost", 1 who)` 少了逗号（`unexpected L_DEFINED_NAME`）。把 `stop_fight` 挪到 `check` 之前，并改成 `call_out("lost", 1, who)`。证明：HEAD 加载失败；改后加载成功。


## updatei 缺 playerp / TEMP_OB / message_system（2026-10-27，KB 04 §6.16 Also）

`cmds/adm/updatei.lpc` 用 `playerp`、`TEMP_OB`、`message_system`，本 lib 的 sefun/globals 没有（同系 sjshv2578bb 有 user.lpc / message_system，并把 TEMP_OB 行注释掉）。对象无法编译。新增 `adm/simul_efun/user.lpc`（`playerp`≈`userp`）、在 `message.lpc` 补 `message_system`，并在 `globals.h` 的 `VOID_OB` 旁定义 `TEMP_OB` 为 `"/obj/void"`（本 lib 无独立 temp 房间）。证明：HEAD 加载失败；改后加载成功。


## 对象路径残留 .c 后缀（2026-10-27，KB 06 §7.356 Also）

`set("objects"/"exits", …)` 与 `__DIR__"….c"` 在改名为 `.lpc` 后仍带 `.c` 时，`new`/`load_object`/房间 reset 找不到文件（血池房 `inv=0`）。凡旁有对应 `.lpc` 的，去掉 `.c` 后缀。证明：HEAD `stone2` reset 后 inv=0；改后 inv=1（`/d/youxia/obj/blood`）。

## 玉皇 yuhuang1 去引号无法加载（2026-10-27，KB 04 §6.25 Also）

`d/dntg/sky/npc/yuhuang1.lpc`：字符串与路径几乎全部丢掉引号（`set_name(玉皇大帝,…)`、`carry_object(/d/obj/cloth/mangpao)`、`setup()` 后无 `;`），下一句 `int promote_me()` 成语法错误。同目录手足 `yuhuang.lpc` 完好；用本库 `yuhuang` 字节覆盖 `yuhuang1`。证明：HEAD 加载失败；改后加载成功。

## 悬空 ::init / unique::init（2026-10-27，KB 06 §7.259 Also）

`kugu-1/2/3`、`kunxian-suo` 写 `::init();`，`tianyi` 写 `unique::init();`，而 `F_UNIQUE` / `ITEM` / `feature/unique` 没有 `init`；本驱动编译报 `Unable to find the inherited function 'init'`（tianyi 带 `in file 'unique'`），物件无法加载。老驱动把空父调用当返回 0。`lpc_fix_dangling_super.py` 删掉这些语句；`cloth::init()` 保留。证明：HEAD 加载失败；改后加载成功。

## dami 误调 init_unarmed（2026-10-27，KB 04 §6.25 Also）

`d/obj/food/dami.lpc` 继承 `ITEM`+`F_FOOD` 却调用 `init_unarmed(5)`（并 `#include <weapon.h>`），未继承空手兵器基类，驱动报 `Undefined function init_unarmed`。手足 hymud 已注释该行。删掉该调用与无用的 weapon 头。证明：HEAD 加载失败；改后加载成功。

## 深度功能测试（2026-10-27，§6.25 tell_object 缺 me（自动放弃/愿否））

一参 `tell_object("…")` 在已有 `me` 时改为 `tell_object(me, "…")`（city.lpc）。证明：抽样 city / xiaolongnv 加载。

## 深度功能测试（2026-10-27，§6.25 tell_object 路径当房间）

`tell_object("/…", …)` → `tell_room(load_object("/…"), …)`（去掉 `.lpc`）。


## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（2026-11-04，F_REMOVEANSI 收养 §6.15）

同 mhxy：收养 `/feature/removeansi.lpc` 并定义 `F_REMOVEANSI`。证明：样本 HEAD 0 PASS / 7 FAIL → 树 7 PASS。


## 深度功能测试（2026-11-09，DAEMON→cmd_m 残余语料扫 §6.16/§6.15）

`adm/daemons/network/pingd|pingtcp`（或同族路径）继承 `DAEMON`：补 `#define DAEMON "/std/cmd_m"`（若缺），收养精简 `std/cmd_m.lpc`，并在需要时补 `include/uid.h`。本轮为 2026-11-04 二十三库扫的残余。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，port 40050。`scripts/play_login.py` 注册并执行 `look`/`score`/`i`/`quit`，驱动 stdout 与 `debug.log` 无错误/警告。本轮无新编程缺陷。

## `/www/cgi-bin/wizlist.lpc` 缺 `/adm/etc/wizjob` 与越界读取修复（2026-11-19，KB 06 §7.386）

- `gateway()` 直接 `explode(read_file("/adm/etc/wizjob"), "\n")`（归档未附带该文件），`--head` 调用直接报错 `*Bad argument 1 to explode() Expected: string Got: 0.`；改为 `(read_file("/adm/etc/wizjob") || "")`，并为循环第 89 行补上 `(i < sizeof(task) ? task[i] : "")` 防越界，同时移除第 29 行未用局部变量 `j`。
- 验证：`mhxy` `lpcc_eval.py` `gateway(0, "")` 由 `--head` 崩溃转为返回 4012 字节 HTML 且零编译警告，`scripts/lint.py --changed HEAD` 零告警。
## `daemon/class/` 兵器外功 `perform` 徒手崩溃修复（2026-11-19，KB 06 §7.246）

- 扩展 `scripts/lpc_fix_perform_weapon.py` 扫描 `daemon/class/`（同步修补 `! (ob = me->query_temp("weapon"))` 已检判定以消除误报），为本馆 `50` 个未判空直接解引用 `me->query_temp("weapon")` 的绝招补全 `if (!objectp(...)) return notify_fail(...)` 保护。
- 验证：全 `50` 文件 `HEAD` 与工作树差分 `lpcc` 载入零回归（全批 52 馆 1,368 文件 `PASS=1367 FAIL=1` 与 `HEAD` 一致，`regressions=0`），代表馆 `dtxywzxzb` `huohun` 与 `xbtxiii` `lastattack` 徒手实测由 `--head` `*Bad argument 1 to EFUN call_other()` 转为 `err=0`，`lpc_format_changed.py` 与 `scripts/lint.py --files` 均零错误零告警。

## `d/wiz`/`cmds/wiz` UTF-8 中文长度阈值与奇偶位字符校验修复（2026-11-19，KB 06 §7.362 / §7.363）

- 因历史修补脚本跳过含 `/wiz/` 路径而遗漏：修复 `/cmds/wiz/sm.lpc` `check_legal_name()` 中 `strlen(name) < 3 || strlen(name) > max_len`（拒绝合法 2 字法宝名却放行 5-8 字）与 `i % 2 == 0 && !is_chinese(name[i..<0])`（漏检奇数位 ASCII）改为 `< 2 || > max_len / 2` 与逐字 `!is_chinese(name[i..i])`；`/d/wiz/comment.lpc` `in_chinese()` 中 `len < 2` 与 `i = i + 2` / `str[i..i + 1]` 改为 `len < 1` 与 `i++` / `!is_chinese(str[i..i])`（避免单字拒绝并堵住混合 ASCII 漏检）。
- 验证：全 `42` 馆 / `62` 文件 `lpcc` 差分编译全部通过（`ok=62, regressions=0`）；代表 `lpcc_eval.py` 实测 `xyj2000` `sm`（`法宝` `0->1`、`金a棒` `1->0`、`一二三四五` `1->0`）、`mhxy` `comment`（`好` `0->1`、`好a` `1->0`）、`hxxtjqb` `huang`（`天龙` `0->1`、九字 `1->0`）、`hy2000`/`xjcq2000` 自创武功（`剑` `0->1`、`剑a` `1->0`、七字 `1->0`）均与预期一致；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。
## `->query*()` 拼写错误修复（2026-11-19，KB 06 §7.397）

- 全语料排查无定义函数调用（`call_other` 静默返回 `0`），修正 `/d/hen/npc/hen.lpc`、`/d/death/npc/zhangmen.lpc`、`/daemon/class/lingjie/lingfan-san/lieshi.lpc`、`/daemon/skill/yirubian.lpc`（共 `4` 个文件） 中的 `->qurey`/`->qeury`/`->quert`/`->queyr`/`->quety_temp`/`->querk_skill`/`->quert_respect`/`->query_tmp`/`->quary`/`->queryr`/`->quer` 等拼写错误为标准方法名（并顺手修正 `yirubian.lpc`/`yiruwhip.lpc` 括号错位 `->query("family/master_name") != ...`），消除功能失效或条件误放行问题（保留原文件行尾）。
- 验证：全批 `698` 文件（`691/698` 编译通过、`7` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`dtxywzxzb` 非蜀山 `valid_learn` 由 `1` 转为 `0`，`fqyy2` `qurey=0 -> query=50`）；`scripts/lint.py`（新增 `query-method-typo`，共 `69` 条规则）全库与 `--fast` 零错误零告警；`10` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/d/kaifeng/migong/mi8.lpc`、`/d/shulin/lin8.lpc`、`/d/shulin/valley.lpc`、`/d/guzhanchang/pomiao.lpc` 等共 `6` 个文件 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## 扩展 `->delete_temp`/`->start_busy`/`->*_condition` 等拼写错误修复（2026-11-19，KB 06 §7.399）

- 扩扫 `->delete_tem`/`->strat_busy`/`->start_bus`/`->receive_damgae`/`->recive_damage`/`->receive_woud`/`->query_conditon`/`->apply_conditon`/`->clear_conditon`/`->query_skill_perpare`/`->start_perfrom`/`->is_figting` 等无定义拼写错误（避开真实方法 `del_temp` 与 `start_exert`），统一修正 `/d/wuguan/lianwuch1.lpc`、`/daemon/class/yaomo/xueshan/bingpo-blade/kuangmo.lpc`（共 `2` 个文件） 中的错误调用为标准方法名（保留原文件行尾）。
- 验证：全批 `130` 个 `.lpc` 差分编译通过 `115/130`（`15` 处 `wenfang*` 为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`aoxiangtianji` `clear_conditon` `10 -> 0`、`bxsj` `cond_typo=0 -> cond_fix=5` 且 `del_typo=1 -> del_fix=0`、`chidi` `busy_typo=0 -> busy_fix=1`）；`scripts/lint.py`（共 `70` 条规则）全库与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## 技能 `call_out` 失效/缺失回调修复（2026-11-19，KB 06 §7.400）

- `/daemon/class/lingjie/lingfan-san/lieshi.lpc` 移除引用不存在回调 `perform_jiaoyang` 的失效 `call_out`（保留原文件行尾）。
- 验证：全批 `36` 文件 `lpcc` 编译全部通过（`36/36`）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 验证 `nitan6` `beidou-zhenfa`（`--head` `fn=0 after=1` → `after=0`）及 5 组技能加载正常；`lpc_scan_callout_targets.py` 对应 `6` 类路径剩余 `0` 命中；`scripts/lint.py`（新增 `skill-dead-callout`，共 `71` 条规则）零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/cmds/usr/back/bangzhu.lpc`、`/d/changan/npc/wei.lpc`、`/d/death/new-walk2.lpc`、`/d/death/npc/yanluowang.lpc`、`/d/jz/obj/yugan.lpc` 等共 `10` 个文件 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## <SecCrypt>/文件尾乱码截断修复（2026-11-21，KB 04 §6.35）

- 修复 `/d/obj/quest/shuijingqiu.lpc` 第 43 行 `locate_quest(this_player(), arg ...)` 处 `<SecCrypt>`/PUA 截断尾，补全为 `);\n}`。
- 验证：`lpc_format_changed.py --apply` 对本批 `26` 个文件确认零重排（`sjcs/work/d/wuguan/npc/sunguanshi.lpc` 按历史未格式化状态保持 `KEEP`，`xyj20032/work/d/sea/npc/beast1.lpc` 保留 CRLF，其余 25 份保留 LF）；`lpcc_eval.py` 验证全数 `26/26` 消除 `Illegal character`/`*No program` 编译失败——`13` 份 `shuijingqiu.lpc` 与 `2` 份 `sunguanshi.lpc` 全部干净加载 `PASS`，`11` 份 `beast1.lpc` 全部编译通过并执行 `create()` 至既有的字符串字面量丢字问题 `*Chard: undefined race Ұ.`；`scripts/lint.py`（新增规则 #89 `seccrypt-tail-corruption`）通过 `26/26` `HEAD` 正例、全库 `--all --jobs 8`、`--files` 与 `--fast` 零错误零告警；全批 `18` 馆（端口 `47571..47588`）逐一通过 `play_boot.sh`+`play_stop.sh` 启动验证且 `ZERO_DRIVERS`。

## 巫师法宝 `rabbit.lpc` / `ARMOR.lpc` 缺失闭合引号与花括号修复（2026-11-21，KB 04 §6.37）

- 修复 `/clone/misc/rabbit.lpc` 第 589 行 `ob->set_alias(cmd, ");` 缺失闭合引号导致的语法/引号奇偶崩溃，补全为 `ob->set_alias(cmd, "");`。
- 验证：`lpc_format_changed.py --apply` 对本批 `9` 个文件确认历史未格式化 `KEEP` 且完整保留 `5` 份 CRLF / `4` 份 LF 行尾；`lpcc_eval.py` 验证全数 `9/9` 由 `--head` 编译报错（`rabbit.lpc` `syntax error, unexpected L_IDENTIFIER`/`Illegal character 0xee`，`ARMOR.lpc` `whereis()`/`do_give()`/`do_rm()`/`set_alias()` 语法错）转为干净加载 `PASS`；`scripts/lint.py`（新增规则 #91 `unclosed-set-alias-quote`）通过 `9/9` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 零错误零告警；全批 `6` 馆（端口 `47601..47606`）逐一通过 `play_boot.sh`+`play_stop.sh` 启动验证且 `ZERO_DRIVERS`。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/d/jjf/zuixing2.lpc`（共 `1` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-23 归档文件尾部截断/控制字节损坏修复（KB 04 §6.57）

- 还原 `/d/qujing/start/24/12.lpc:41-43` 被归档截断损坏的 `carry_object("/d/qujing/tianzhu/obj/piyi")->wear();` 尾部与闭合 `}`（保留原 CRLF/LF 行尾与 `KEEP` 状态）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc_eval.py`（`xyj2000`/`xyj2000f`/`sjsh`/`sjshv2578bb`/`xyj20032`/`mhxy` 代表）全数由 `--head` 编译报错转为干净加载 `PASS`；`scripts/lint.py`（新增规则 #118 `xyj-eof-tail-corruption`，共 118 条）`--changed HEAD` 与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh`（端口 `47681..47686`）均通过且 `ZERO_DRIVERS`。

## 2026-11-23 游侠八卦阵 `bagua{0..7}.lpc` 错路径 `#include` 与 `BAGUA.H` 告警修复（KB 04 §6.67）

- 将 `/d/youxia/BAGUA/bagua{0..7}.lpc:6`（`8` 份）的 `#include "/d/bagua/bagua.h"` 修正为同目录 `#include "/d/youxia/BAGUA/BAGUA.H"`，并清理 `BAGUA.H:11` 未用局部 `i`（保留原 LF 与 `KEEP` 状态）。
- 验证：`lpc_format_changed.py` `16/16` `0` 重排；`lpcc --batch` 全批 `2` 馆 `16` 份房间零错零告警 `PASS`；`lpcc_eval.py` 由 `--head` 报错转为全 `8` 间 `PASS`；`scripts/lint.py`（新增规则 #128 `mhxy-bagua-include`，共 128 条）`--changed HEAD` 与 `--fast` 零错零告警；`play_boot.sh`+`play_stop.sh`（端口 `47781..47782`）均通过且 `ZERO_DRIVERS`。

## 2026-11-23 `clone/misc/rabbit.lpc` 与 `www/cgi-bin/*` 未用局部变量清理（KB 04 §6.10）

- 清理 `/clone/misc/rabbit.lpc`（`verb`×2）以及 `/www/cgi-bin/{board_h,board_list,mudlist,top,who}.lpc`（`time1`/`time2`/`notes`/`i`/`nummuds`/`j`/`option`/`fname` 共 `8` 处）的未使用局部变量，保留原 CRLF/LF 行尾与格式状态；`mhxy` 全库 `11,981` 份可编译文件现已实现零编译告警。
- 验证：`lpc_audit_removed_locals.py HEAD` `75` 处 `0 to look at`；`lpc_format_changed.py` `21/21` `0` 重排；`lpcc --batch` 全批 `7` 馆 `21` 份文件零错零告警 `PASS`；`lpcc_eval.py` 差分实测 `mhxy` 由 `10` 条告警降为 `0` 告警 `PASS`；`scripts/lint.py` `--changed HEAD` 与 `--fast`（`128` 条规则）零错零告警；`play_boot.sh`+`play_stop.sh`（`47791..47797`）通过且 `ZERO_DRIVERS`。

## 2026-11-26 `vcd3`/`yueru`/`lingfan-san`/`abc` 四份活跃编译阻断修复（KB 04 §6.109）

- 全库 `scripts/lpc_warnings.py` 复扫（`11,791` 份可编译文件零活跃告警）并修复 `4` 份活跃编译阻断文件（保留原 CRLF/LF 行尾）：删除 `/clone/misc/vcd3.lpc:264-265` 跨行多余的 `users()\r\n);`；补全 `/d/shushan/npc/yueru.lpc:44` `command("heng " + me->query("id"));` 缺失的右括号并将 `int attempt_apprentice()` 第 `46` 行裸 `return;` 改为 `return 0;`；将 `/daemon/skill_wiz/umbrella/lingfan-san.lpc:92` 未定义变量 `umbrella_parry_msg` 修正为 `unarmed_parry_msg`；在 `/d/qujing/wudidong/npc/obj/abc.lpc` 补齐 `int qn;` 并将 `str * 3 / 2` 修正为 `COMBAT_D->chinese_daoxing((int)query("reward") * 3 / 2)`。
- 验证：`lpc_format_changed.py --apply` `0` 错误；`lpcc --batch` `4/4` 零错零告警 `PASS`；`lpcc_eval.py` 由 `--head` `0/4` 转为 `4/4 PASS`；`scripts/lint.py`（放宽规则 #160 `xyj-xiwangmu-vcd3-blockers` 并新增规则 #168 `mhxy-yueru-lingfan-abc`，共 `168` 条）`--changed HEAD` 与 `--fast` 零错零告警；`play_boot.sh`+`play_stop.sh`（端口 `48112`）通过且 `ZERO_DRIVERS`。

## 2026-11-27 油葫芦 `do_drink()` 裸指令崩溃修复（KB 06 §7.418）

- 修复 `d/obj/food/youhulu.lpc` 的 `do_drink()` 在未判断 `arg` 前直接调用 `present(arg, who)`，导致携油葫芦输入裸 `drink` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (arg && me == present(arg, who) && ...)`，使无参调用安全回落至 `::do_drink(arg)`（`youhulu-do-drink-null-arg`）。

## 2026-11-27 物件编辑器 `do_mkobj()` 裸 `mkobj` 崩溃修复（KB 06 §7.422）

- 修复 `clone/misc/objmaker.lpc` 的 `do_mkobj()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s", file)`，导致巫师输入裸 `mkobj` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s", file) != 1)`（与同文件 `do_rset`/`do_rrset` 一致，`objmaker-do-mkobj-null-arg`）。

## 2026-11-27 西游取经饮食道具 `do_eat()`/`do_drink()` 裸指令崩溃修复（KB 06 §7.424）

- 修复 `d/qujing/baoxiang/obj/dan.lpc`、`d/qujing/pansi/obj/doufu.lpc`、`d/qujing/wuji/obj/jing.lpc`、`d/qujing/wuji2/obj/jing.lpc` 在未判空 `arg` 前直接调用 `present(arg, ...)`，导致玩家输入裸 `eat`/`drink` 时抛出 `*Bad argument 1 to present()` 的问题：补齐 `arg ? present(arg, who) : 0` / `if (!arg || present(arg, me) != dan)` 判空保护（`qujing-food-drink-null-arg`）。

## 2026-11-28 西游取经容器 `do_put()`/`do_get()` 裸指令崩溃修复（KB 06 §7.425）

- 修复 `d/qujing/biqiu/obj/elong.lpc`、`d/qujing/chechi/obj/chantai.lpc`、`d/qujing/chechi/obj/guizi.lpc`、`d/qujing/chechi/obj/youguo.lpc` 的 `do_put()`/`do_get()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s in/from %s", item, id)`，导致玩家输入裸 `put`/`get` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, ...))`（`qujing-container-put-get-null-arg`）。

## 2026-11-28 将军府军械归还 `do_huan()` 裸 `huan` 崩溃修复（KB 06 §7.427）

- 修复 `d/city/npc/sender.lpc`、`d/jjf/npc/qinping.lpc` 的 `do_huan()` 在未判空 `arg` 前直接调用 `present(arg, me)`，导致玩家输入裸 `huan` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (!arg || !objectp(ob = present(arg, me)))`（`sender-qinping-do-huan-null-arg`）。

## 2026-11-28 开封比武场 `ground2.lpc` `do_debug()` 裸指令崩溃修复（KB 06 §7.429）

- 修复 `d/kaifeng/ground2.lpc` 的 `do_debug()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s %s %s", s0, s1, s2)`，导致输入裸 `@debug@` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s %s %s", s0, s1, s2) != 3)`（`kaifeng-ground2-do-debug-null-arg`）。

- **2026-11-28（KB 06 §7.432）**：修复 `/d/dntg/hell/wang.lpc`、`/d/dntg/hgs/npc/liuer-mihou.lpc` 中地府阎王 `do_kill(string arg)` 与六耳猕猴 `do_get(string arg)` 均未判空 `arg` 即调用 `present(arg, environment(...))`，裸 `kill`/`get` 触发 `*Bad argument 1 to present()` 崩溃，补齐 `!arg ||` 判空保护，使裸指令回落标准指令。

- **2026-11-28（KB 06 §7.438）**：修复 `/d/changan/bx.lpc` 蒙古大夫医馆 `do_bianxing(string arg)` 在 `if (arg)` 前误调 `present(arg, environment(me))` 且未判空 `ob` 导致的裸 `bianxing`/无效目标崩溃。

- **2026-11-28（KB 06 §7.441）**：修复 5 份宝物法宝 `baowu*.lpc`（含 `/d/newjob/baoshi/obj/baowu1.lpc` 等）`do_ji(string arg)` 未判空 `arg` 即调用 `sscanf(arg, ...)` 的裸 `ji` 崩溃，补齐 `!arg ||` 判空保护。

### 2026-11-29 指令运行期崩溃批量修复（§7.452）
- 修复 `/cmds/adm/cpu.lpc` 中的运行期报错（`cpu.lpc` `uptime()==0` 除零 / `xupdate.lpc` `foreach(0)` / `ban.lpc` `sprintf` 参数缺失）。
## 深度功能测试（2026-11-29 Readiness Pass Wave 9）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=2`、`relogin=in:0`）。
- **实机漫游与指令集**：`play_walk_probe.py --moves 30` 遍历 11 间房、0 异常；`lpc_load_census.py --cmds` 236/236 全部通过（0 警告）。
- **修复**：`d/city/chatroom.lpc` 清理指向缺失巫师房间的死出口 `east -> /u/gua/damen`；复测 `lpc_reach_census.py --dead` 0 死出口（644/644 房间、346/346 对象全部加载通过）。

## 跨馆巡检联动修复（2026-11-30 Readiness Pass Wave 22）

- 修复垃圾桶 NPC `init()` 移动崩溃：`obj/npc/trash*.lpc` 在 `init()` 中同步调用 `command("get ...")` 触发 `*An object was moved at call of init()`，改为 `remove_call_out("do_clean_trash"); call_out("do_clean_trash", 0);` 延迟清理。

### 2026-11-30 深度功能测试（Readiness Pass 2 Wave 9：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick`：`185` 条玩家指令实机扫测，`0` 控制台/屏幕运行错误。
- `play_sweep_many.py --probe combat`：`5` 个目标实机战斗探针，`0` 错误。

## 跨馆同源修复（2026-12-01，Readiness Pass 3 Wave 1）

- 同步 Pass 3 巫师指令总清扫：`cmds/*/alarm.lpc` 补 `if (!obj)` 守护（KB 06 §7.463 / Rule #245）；`cmds/*/cp.lpc` 补 `file_size(src) < 0` 守护（KB 06 §7.465 / Rule #247）。

### 深度功能测试（2026-12-01，Readiness Pass 3 Wave 2 跨馆巫师/拍卖指令总清扫）

- 同步修复 `cmds/adm/mv.lpc`、`cmds/arch/mv.lpc`、`cmds/wiz/mv.lpc` 缺失 `file_size(src) == -1` 检查导致 `rename(src, dst)` 抛出 `lstat failed` 的问题（KB 06 §7.466 / Rule #248 `mv-missing-src-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 6 跨馆 `dbxframe`/`aband` 总清扫）

- 同步修复 `cmds/imm/aband.lpc` 调用 `SKILL_D(arg)->valid_enable()` 前缺失 `file_size(SKILL_D(arg) + ".lpc") < 0` 保护的问题（KB 06 §7.469 / Rule #251 `aband-skill-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 7 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`360v/0err(norobot)`）：clean。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/adm/clone.lpc`、`cmds/arch/clone.lpc`、`cmds/wiz/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

## 深度功能测试（2026-12-04，西游记2000 全流程实玩与跨馆修复）

- 修复 `adm/daemons/logind.lpc` 登录首屏 BIG5 乱码（`き絏` / `﹁村癘` 等 GB18030 误解码字节无损还原为正确繁体 UTF-8；永久 CI 规则 Rule #261 `logind-big5-mojibake`，KB 06 §7.479，全库 62 馆同步修复）。
- 修复 `d/wiz/init.lpc` `do_finish()` 新手完成天赋分配首次进城未穿新手衣物（补 `me->save_autoload(); me->restore_autoload();`，首次落地即穿戴 `粗布衣`/`skirt`+`shoes`，全库 25 馆同步修复）。
- 修复 `d/death/npc/pang.lpc` 还阳提示错别字（`满满地聚成了一个人的样子` → `慢慢地聚成了一个人的样子`，全库 38 馆同步修复）。

## 深度功能测试（2026-12-06，WASM 首屏登录去阻断优化）

- 注释 `include/mudlib.h` `#define GB_AND_BIG5`（走自带 `#else encoding("gb", ob)` 路径并令 `convertd` 零开销直通 UTF-8），浏览器访客连线后直达游戏标题与登录提示。

## Readiness C2 Wave 4 深度复测（2026-12-19）

- 实时探测（端口 `49280..49283`）：`play_survey.py --relogin` `in`（`14` 步、启动 `0` 错、游玩 `0` 错、`saved=2`、`relogin=in:0`）；`play_walk_probe.py` 访问 `21` 房 / `50` 步 / `0` findings；`play_combat_probe.py` 候选 `board`/`huang feihong`/`xiao er`/`qianli yan`/`sun wukong`，起始客栈为禁战区（`这里不准战斗。`），实测 `3` 个目标（`62`/`62`/`63` 回合），`console=0`、`bad=0`、`0` findings。
- `play_sweep_lib.py` `185` 动词 / `4` 种参数形态 / `724` 行：`0` 条控制台错误；仅 `10` 条交互提示类发现（`9` 条 `needed-escape`：`semote`×4、`sos`×1、`to`×4，均以 `~q` 正常退出；`1` 条 `stuck-reconnect`：`bangzhu`，为交互式帮助/BBS 菜单提示 `你现在的打算：`），均属设计行为。
- 告警与编译：`lpc_warnings.py` `11795` 个文件可编译 / `100` 个不可编译，`140` 条去重诊断，**`0` real warnings**。唯一 warning（`adm/simul_efun/oo.lpc:72` `Expression has no side effects, and the value is unused`）同行同时报 `Invalid simulated efunction override` 错误，文件本就无法编译，属 moot。其余带诊断文件共 `46` 个（非 `/u/` `15` 个：`adm/daemons/network/{inetd,mail_serv,ms,netmail,telnetd,userid}.lpc`、`adm/obj/toy/xoxroom.lpc`、`adm/simul_efun/oo.lpc`、`d/biwu/npc/wujing.lpc`、`d/kaifeng/npc/quest.lpc`（被 `quest_*.lpc` `#include` 的片段）、`d/mojiao/npc/{power.h,tian.lpc}`、`d/wiz/angell/hp7.lpc`、`www/{cgi-bin,relative}/logind.lpc`；`/u/` `31` 个），均为上游缺失依赖或被包含片段，记录不补。
- 可达性：`lpc_reach_census.py` `rooms=644 objects=346 dead_exits=0`（起点 `/d/city/kezhan`）。
- 本轮无源码修改（`git status --porcelain libs/mhxyqd` 仅 `NOTES.md`）。
