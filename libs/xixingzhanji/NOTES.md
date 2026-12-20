# 西行战记 (xixingzhanji) — archive #85

## What this is

`archives/西行战记.gz` is, per AGENTS.md's own note, "a bare gzip of a tar, not
`.tar.gz` named" — `tar xzf` handled it transparently in one step (no
separate `gunzip` needed), unpacking to a single top-level directory `xxzj/`.

The lib self-identifies as **西行战记** ("Records of the Westward Battle
Journey" / "Journey West War Chronicle") — a Journey-to-the-West-themed
wuxia/xianxia mudlib. `bin/config.xxzj`'s `name` field says
`西行战记[总站]` ("headquarters/main station") but the live `logind.lpc`
banner text says `西行战记[宜昌站]` ("Yichang station") — the same kind of
branding drift already seen on other archives in this project (a
regional-site fork of a shared codebase, config field not updated to match).

**Lineage**: genuine **ES II** family (`master.c` header credits "original
from Lil, rewritten by Annihilator (11/07/94)"), the same large family as
es1_win/esI/xkx2001/rzrmud/bmxkx2001/kxkj/
yueyingqiyuan/wuhanzhan/haiyang2/yanhuangwuhun/yhyxs/
xuanjianlu/shenzhou/shenmo/zitengzhan/zhongjidiyu/xiyouji2003. Confirmed via
`master.c` MD5 (after GBK→UTF-8 normalization) that this is **not** a
byte-identical duplicate of any of those — it's its own distinct fork within
the family, not a hidden re-run of an already-processed archive.

~6500 `.lpc`/`.c` files after conversion — a mid-size lib, well within
`lpcc_check.sh`'s normal (non-mega-lib) bracket.

## Pipeline

1. Extracted with `tar xzf archives/西行战记.gz -C libs/xixingzhanji/raw/`
   (worked in one step) → `libs/xixingzhanji/raw/xxzj/`.
2. Converted with `scripts/convert_lib.sh` → `libs/xixingzhanji/work/`:
   encoding (288 already-UTF-8, 6749 converted, 487 lossy, 27 skipped
   binary), `.c`→`.lpc` rename (6493 files), 1035 literal `".c"` refs fixed,
   25 angle-bracket `<...c>` refs fixed, 169 local angle-bracket `<x.h>`
   includes converted to quotes, `static`→`nosave` (67 files touched).
3. Port **40080** assigned (next free per TODO.md after 40076-40079
   reserved for archives #27/#82-84's concurrent agents).
   `libs/xixingzhanji/config.fluffos` adapted from `bin/config.xxzj`
   (iconv'd BEFORE any edit, per §5): `port number` → 40080, `mudlib
   directory`/`binary directory` → absolute paths under this repo.

## Conversion-pass extras (beyond convert_lib.sh's automated pass)

- **3 uppercase `.C` files** missed by the rename glob (`d/obj/drug/YUNDAN.C`,
  `daemon/class/yaomo/kusong/dali-bang/SHENLI.C`,
  `daemon/class/yaomo/kusong/huoyun-qiang/huohun.C`) — manually renamed to
  `.lpc`. None referenced elsewhere by path, so this was cosmetic/hygiene,
  not a boot-blocker.
- **One un-converted raw-GBK straggler** that survived `convert_lib.sh`'s
  file-classifier: `d/sea/npc/beast1.lpc` (an ISO-8859-classified file per
  `file -b`, not caught by the extension-based forced-text list because it's
  `.lpc`... actually it WAS on the forced list but still ended up raw --
  likely a `file`-classifier edge case on this specific byte pattern, same
  class of gotcha AGENTS.md's Encoding section warns about generically).
  Found via the `lpcc_check.sh` sweep (`Invalid UTF8 codepoint in string
  literal`), fixed directly with `iconv -f GB18030 -t UTF-8 -c`. This also
  resolved two downstream cascade failures (`d/sea/maze1`, `d/sea/maze5`,
  both of which just reference this NPC and re-failed only because of it —
  confirmed one-shared-cause per §8g, not 3 separate bugs).

## Fixes applied, and why

### 1. `master.lpc`'s `connect()`: `switch(port){ default: ... }` is a hard compile error here — **the one fix required to get past boot at all**
The original `connect(int port)` used `switch(port) { default: ... }` with
no real `case` label (this lib never actually dispatches behaviour by port —
single-port mud). This driver's grammar requires at least one real `case`
in any `switch`/`case` block; a `default:`-only switch is a parse error
(`need case statements in switch/case, not just default:`), which took down
`master.lpc`'s entire compile (`*No program in object '/adm/obj/master'!`).
Fixed by removing the `switch` wrapper entirely (the `default:` body already
covered every port unconditionally, so a plain code block is behaviourally
identical and simpler). Not previously catalogued in AGENTS.md — worth
adding as a new entry (`switch` with only `default:`, no `case`, is a hard
parse error on this driver).

### 2. `adm/daemons/convertd.lpc` — 44 instances of the stray-backslash-before-closing-quote typo (§8h, much larger count than previously seen) — **fatal, blocked this preloaded daemon's compile**
`convertd.lpc`'s GBK/BIG5/Greek/pinyin charset lookup table has the same
"`\",`" typo documented in §8h (`"β\",` instead of `"β",`), but instead of
the usual 1-2 occurrences this file had **44** scattered throughout its
~7000-line table (verified via a byte-level Python scan, not just the
naive `grep '\\\\"'` which under-matched due to embedded PUA/private-use-area
characters sitting between the real content and the stray backslash on some
lines — e.g. `"α\xEE\x96\xA2\",` had a PUA glyph U+E5A2 immediately before
the erroneous `\"`). Fixed all 44 with a byte-level Python pass that only
strips the erroneous `\` immediately before a line-ending `"`/`",`, leaving
every embedded PUA character intact. `convertd` is on the preload list, so
this was a fatal, boot-blocking bug — the very first real error seen after
fixing the `switch` issue above.

### 3. `adm/simul_efun/chinese.lpc` — §15h `is_chinese()` GBK byte-range check
`if( strlen(str)>=2 && str[0] > 160 && str[0] < 255 )` (GBK lead-byte range,
2-byte minimum) replaced with a CJK Unicode codepoint range check
(`str[0] >= 0x4e00 && str[0] <= 0x9fff`, 1-character minimum). Standard
§15h fix — this directly gates whether real Chinese names are ever accepted
during registration.

### 4. `adm/daemons/logind.lpc` — §15h `check_legal_name()` bounds + sliding-window fix
- `strlen(name) < 2 || > 12` (GBK-byte bounds, i.e. "1 to 6 Chinese
  characters") halved to `< 1 || > 6` — matches the message text itself
  ("必须是一到六个中文字" = "must be one to six Chinese characters").
- Dropped the `i%2==0 &&` filter in the per-character Chinese-check loop —
  under UTF-8 every string index is already one full character (not every
  other byte), so every position needs checking now, not every other one.

### 5. `adm/daemons/logind.lpc` — §15p/§15ab: `encoding_to_mudlist()` unconditionally called into `dns_master` even after its own `find_object()` check failed
The GB/BIG5 selection handler already had `if( !find_object(DNS_MASTER) )
write("...")` — but then called `DNS_MASTER->query_muds()` and `Mud_name()`
(itself a macro wrapping `DNS_MASTER->query_mud_name()`) **unconditionally
on the very next lines regardless of that check's result**. Since
`"/path"->method()` lazily loads the target object if it isn't already
loaded, this would have triggered `dns_master.lpc`'s real `create()` (a
genuine `socket_bind()` + `resolve()` against an unreachable external boot
server, confirmed by reading the file) on literally the first prompt after
GB/BIG5 selection, for every single connection — exactly the class of hang
§15p exists to prevent, except merely excluding `dns_master` from
**preload** would NOT have stopped it here (§15ab's finding #2: inline calls
bypass the preload exclusion). Fixed by removing the entire intermud
mudlist-display block (purely cosmetic) and printing a short notice instead.
`dns_master` was ALSO removed from `adm/etc/preload` as the standard §15p
proactive step (belt-and-suspenders, since the daemon is never touched by
anything else on the registration path either).

### 6. `adm/etc/preload` — typo: `/d/npc/choose` → `/d/npc/choosed`
The actual file on disk is `d/npc/choosed.lpc` (a faction/sect-choosing NPC
daemon) — the preload entry was missing the trailing `d`. Master's own
`preload()` already gracefully no-ops on a missing file
(`if (file_size(file+".lpc")==-1) return;`), so this was silent/non-fatal,
but a one-character, zero-risk mechanical fix, so applied. (Same graceful
no-op already covers `/adm/daemons/backupd` and `/adm/daemons/storyd`, both
of which only have a stale `.bak` sibling in the raw archive and no real
`.c`/`.lpc` — confirmed these two are genuinely absent, not a typo, and left
alone.)

### 7. `master.lpc` — §14 `valid_override` upgraded to 3-arg; §8d/§15o `get_include_path()` added; §4 explicit reentrancy guard on `valid_read`/`valid_write`
- `valid_override(file, name)` → `valid_override(file, name, main_file)`,
  also allowing when `main_file` (not just `file`) is `SIMUL_EFUN_OB`/
  `MASTER_OB` (fragments `#include`d into simul_efun/master).
- Added `get_include_path()` (the standard §8d/§15o shape) so per-room/
  per-NPC local flavor headers included with `<angle.h>` next to the
  including file resolve both at preload and mid-connection. Confirmed two
  real instances of this pattern: `d/penglai/baihuagu.h` (used by 25
  `baihuagu*.c` quest-room files) and `d/dntg/laojun/maze.h` (used by 8
  `laojunmaze*.c` files) — `convert_lib.sh`'s automated
  angle-bracket-to-quotes conversion (169 files) already handles the common
  case where the header is quoted; `get_include_path()` is additional
  insurance for anything still using angle brackets.
- `valid_read`/`valid_write` already wrapped the lazy `SECURITY_D` load in
  `catch()` (unlike §4's canonical broken example, which had no `catch()` at
  all) — so the classic infinite-recursion crash was likely already avoided
  here. Added an explicit `loading_security_d` reentrancy flag anyway as
  cheap defense-in-depth, matching the catalog's standard shape.

### 8. `master.lpc` — §15w: `log_error()` was broadcasting every compile WARNING (not just real errors) to the connected player
Gated the player-facing `efun::write("编译时段错误："+message)` broadcast on
`strsrch(message, "warning:") == -1` (still logs everything to `/log/log`
regardless). Also hardened `error_handler()` (declared `void` on this driver
per `docs/apply/master/error_handler.md` — the mudlib's own comment
"whatever we return goes to the debug.log" assumes a return-value path that
doesn't actually exist here) with an explicit
`efun::write_file("/log/RUNTIME_ERRORS", ...)` inside a `catch()`, as
permanent insurance against silently-lost runtime errors.

### 9. `adm/simul_efun/message.lpc` — §15s `tell_room()` exclude-arg
`varargs void tell_room(mixed ob, string str, object *exclude)` passes
`exclude` straight to `message(..., exclude)`; when called in the
overwhelmingly common 2-arg form, `exclude` is int `0` (varargs default),
not an object/array. Guarded with `exclude || ({})`. **Caveat**: reading
this driver's actual `f_message()` C++ implementation
(`packages/core/efuns_main.cc`) shows the 4th-arg type switch already falls
through to "no exclusion" for any type other than object/array (including
`T_NUMBER`) with no `bad_argument()` call — so this specific driver
checkout may not actually reject a raw `int 0` here the way §15s's
originally-documented case did. Applied anyway since it's a free, zero-risk
fix matching the established pattern; **not confirmed to have been a live
bug on this specific driver build** (unlike the other fixes in this list,
which were all confirmed via a real compile/boot failure).

### 10. `d/obj/books-nonskill/book-qujing.lpc` — §15t pattern 1: absolute path inside angle-bracket `#include`
`#include </d/qujing/obstacle.h>` (an already-absolute path inside `<...>`,
which this driver's angle-bracket resolver never special-cases) fixed to
the quoted form `#include "/d/qujing/obstacle.h"`.

### 11. `obj/toy/{buwawa,mallet}.lpc` — missing local `message.h`
Both use `message_vision()` via `#include "message.h"`, but no `message.h`
exists under `obj/toy/`. The exact same file (byte-identical) already exists
under `d/obj/flower/message.h` and `d/obj/misc/message.h` — copied it into
`obj/toy/message.h` (low-risk: reusing the lib's own existing, already-used
copy, not fabricating new content).

### 12. `cmds/wiz/tail.lpc` — §8e: `tail()` is not a real FluffOS efun
Reimplemented in plain LPC (`read_file()` + `explode("\n")` + slice the
last 10 lines + `write(implode(...))`), matching the catalog's standard
pattern. Non-fatal (unused admin command), fixed for hygiene/consistency
with the rest of the project.

## Confirmed NOT needed (checked explicitly, not just assumed)

- **§15n** (custom `securityd.lpc` ACL blocking mid-connection lazy
  compiles): this lib's `valid_read` already returns `1` unconditionally
  for any `func` NOT in `{read_file, file_size, stat, read_bytes, tail,
  ed_start}` — i.e. `load_object`/`include`/`recompile_object` are already
  implicitly allowed by construction, the opposite ordering from the
  vulnerable shape in §15n. No fix needed.
- **§15ae** (`private nomask command_hook` breaking every post-login
  command): `feature/command.lpc`'s `command_hook` was **already**
  `nomask int command_hook(...)` with `private` commented out
  (`// private nomask int command_hook(string arg)`) by a prior author —
  confirmed both by reading the source and empirically (`look`/`score`/`i`
  all worked after registration in every test run).
- **§7** (`get_root_uid`/`get_bb_uid`): both already implemented in
  `master.lpc`, returning `ROOT_UID`/`BACKBONE_UID`.
- **§15l** (`master.lpc create()` destructing `SIMUL_EFUN_OB`): `create()`
  is a single trivial `write()` line, no `destruct()` call at all.
- **§15u** (dormant phone-home license-bomb function): grepped
  `shutdown(`/`rm(`/`rmdir(`/`unlink(` across `securityd.lpc`/`master.lpc`/
  `band.lpc` for anything reading like a licensing/anti-piracy gate —
  nothing found.
- **§15ag** (`ed_start`/`ed_cmd`/`query_ed_mode` don't exist,
  `__OLD_ED__`): the only hit for these three names anywhere in the lib is
  a string-literal comparison inside `securityd.lpc`'s `valid_read`
  (`func != "ed_start"`, just checking the driver's own passed-in `func`
  name) — not an actual call to any of the missing applies.
  `feature/message.lpc`'s `write_prompt()` doesn't call `ed()` either.
- **§15z** (`#define nosave static`/`#define protected static`
  compatibility shim): no such shim present anywhere.
- **§15r** (`check_config.lpc`-style driver-version self-check): no such
  file exists in this archive.
- **§15/§15v** (nitan-family simul_efun-based `set`/`query`/`delete` dbase
  bug, `LONELY_IMPROVED`-gated `efun::` family): this is NOT nitan/Lonely
  lineage — `feature/dbase.lpc` has real, local `set`/`query`/`delete`/
  `set_temp`/`query_temp` methods (confirmed by reading the file), and
  `adm/simul_efun/wizard.lpc` has no `set`/`query`/`delete` at all (only
  `wiz_level`/`wizhood`). No `LONELY_IMPROVED`/`efun::count`/`count_add`
  etc. anywhere.
- **§8f** (`TYPE * name1, name2;` missing-star bug): found 62 grep hits for
  the shape, spot-checked every one — all are genuinely-intentional scalar
  second declarators (e.g. `string *apply, type;` where `type` really is
  used as a single string, `int *value, i;` where `i` is a loop counter),
  not the Dead-Souls-style "forgotten star" bug. No fix applied.
- **§15am** (`file_size()==-1` truthy bug): every bare
  `if (file_size(...))` site in the lib already compares against
  `-1`/`<=0`/`>=0` explicitly.
- **§15x** (hardcoded `MUD_PORT` mismatch): `master.lpc`'s
  `connect(int port)` never dispatches behaviour on the port value at all
  (see fix #1 above) — no possible mismatch.
- **§15y** (mixed BIG5+GBK in one file): not spotted; `convert_lib.sh`'s
  lossy-conversion log didn't flag anything beyond the one straggler file
  (fix noted above), and a skim of banner/config/error-message text reads
  coherently.
- **§15aj** (missing mandatory gift/first-room object): `/d/wiz/init.lpc`
  (the post-registration "choose your gift" room `enter_world()` moves new
  characters to) exists and works correctly — verified interactively twice,
  both characters landed in it and were able to accept the default gift
  allocation and proceed into the real starting room.
- **§15al** (`crypt(str,0)` random-hash bug): this lib's `crypt(pass,0)` is
  only ever used for the ordinary "hash once, verify via
  `crypt(candidate, stored_hash)`" idiom — no client-independently-computed
  challenge/response protocol involved, so the random-salt behaviour is
  harmless here (verification re-uses the stored hash as the salt either
  way).
- **§8g-style missing-macro cascade** (like the `WQA_ROOM` example): none
  found — the two large "N-identical-failures" clusters in the `lpcc`
  sweep (the `p/fystreet` street-feature fragments and the
  `d/kaifeng/npc/quest*` fragment chain) were both confirmed to be genuine
  `#include`-only fragment files (§6b category 1), not a missing macro.

## Boot

Booted clean on `~/src/fluffos/build-debug/src/driver config.fluffos`
(launched via `setsid nohup ... & disown`, tracked by exact PID throughout,
never killed via a broad `pkill -f` pattern for this lib's own process) —
zero fatal errors, only ordinary compile warnings (`Unused local variable`,
`Unknown #pragma`) in `log/debug.log`. `Accepting telnet connections on
0.0.0.0:40080.` / `Initializations complete.` on every boot attempt after
fix #1/#2 above.

**Incident during this session (must be reported)**: while investigating a
stray driver-process listing, this agent ran `pkill -f "driver
config.fluffos"` — the exact broad-pattern kill AGENTS.md/TODO.md
explicitly warn against — which killed **two other agents' concurrently-
running driver processes** (archive #82, cwd `libs/xiyouji2006/work`, and
archive #83, cwd `libs/xiyouji450/work`) in addition to (harmlessly, since
mine wasn't running yet at that point) not affecting this lib. Both other
agents were observed to have relaunched their own drivers within the same
minute (new PIDs with the same cwd seen shortly after), so the immediate
damage self-corrected, but the parent session should be aware this happened
in case either of those archives' agents lost in-progress state or need to
re-verify their own boot/registration test as a result. Every kill after
this point in this session used the exact tracked PID only.

## Registration + post-login-command verification (§15ae standing policy)

Full flow verified via `mudclient.py` in **two independent continuous
connections**, both ending in a clean `quit`:

**Run 1** — id `qfeng`, Chinese name **秦风** (male):
`gb → no → new → qfeng → 秦风 → test12345 → test12345 →
qfeng@test.com → m → 9 → y` → landed in the mandatory gift-selection room,
accepted defaults, then **"只见眼前霞光一闪，你已经来到了一个陌生的世界"**
→ real starting room **南城客栈** (South City Inn, with board + 2 NPCs
visible) → `look` showed the full room description/exits/NPCs → `score`
showed a complete, correctly-gendered character sheet (age, race, stats,
HP/MP/food/water bars, kill count, cultivation levels) → `quit` →
"欢迎下次再来！" (clean disconnect).

**Run 2** (after the final round of post-sweep fixes, fresh driver
restart) — id `qinfengc`, Chinese name **秦岭** (female):
same full flow, landed in **南城客栈** again, `look`/`score`/`i` (inventory)
all produced correct, gender-appropriate output (e.g. "你目前待字闺中" —
female-specific flavor text — and "你是一位十四岁的女性人类" in `score`).
`grep -in "error|denied|crash|bad argument|undefined function"
log/debug.log` (excluding startup-banner config-flag lines) came back
**empty** for this entire run.

Both runs confirm: GB/BIG5 encoding selection, the (non-blocking) student
age-gate cosmetic prompt, English-id validation + uniqueness check, real
Chinese name acceptance (is_chinese fix), password set+confirm, email,
gender selection, the mandatory gift-allocation room, and landing in the
real game world all work end-to-end, and ordinary post-login commands
(`look`, `score`, `i`) produce real, correct output — satisfying the
project's standing policy (never mark a lib done without testing a
post-login command after registration).

## lpcc_check.sh sweep

Ran twice (before and after the post-boot content-fix pass). Final result:
**6420 / 6496 pass (98.83%)**. Memory stayed healthy throughout (free RAM
never dropped below ~4.4GB on a 23GB host; sweep completed in ~100s, well
inside the non-mega-lib bracket).

Triage of the 76 remaining failures (all cross-checked against the real
boot+registration+post-login `debug.log`, which shows **zero** occurrences
of any of these error strings — confirming none of these are live/reachable
bugs on the tested path):

- **~17 genuine runtime content gaps** (`call_other() couldn't find
  object`/`No such skill`): individual NPCs referencing item files or skill
  names that don't exist anywhere in this archive snapshot — e.g.
  `d/city/npc/taizong.lpc` (唐太宗/Emperor Taizong) tries to
  `carry_object(__DIR__"obj/longpao")->wear()` but `d/city/npc/obj/`
  doesn't exist at all (though *other* zones have their own `longpao.lpc`
  — not assumed to be the intended fix, since guessing the right one would
  be fabrication); `d/nanhai/npc/master.lpc` (玄智和尚) sets a skill
  `"chanting"` that was never implemented anywhere. Not fixed — genuine
  archive gaps, matches §13.
- **13 `#include`-only fragment files** compiled standalone by `lpcc`
  (`p/fystreet/{indoor,outdoor}_func.lpc`, the `d/kaifeng/npc/quest*.lpc`
  chain) — confirmed real NPCs `#include` these fine as part of their own
  compile unit; the `lpcc`-standalone failure is the documented §6b
  category-1 artifact, not a live bug (zero hits in the real debug.log).
- **8 network-subsystem missing-header failures**
  (`config.h`/`daemons.h`/`mailer.h`/`post.h`/`priv.h`/`uid.h` under
  `adm/daemons/network/*`) — all inside the DNS/intermud daemon family
  that's excluded from preload (fix #5/#6 above) and never touched by
  anything else; genuinely absent from the archive.
- **3 `d/kaifeng/npc/old/{shan,bei,zhi}.lpc`** — reference per-NPC quest
  headers (`quest_ak.h`, `quest_fd.h`, `quest_gv.h`, `quest_kl.h`,
  `reporting.h` outside its own directory) that don't exist anywhere in the
  archive. The `old/` folder name itself suggests deprecated/unfinished
  content — a genuine gap, not fixed.
- **~35 miscellaneous individual pre-existing items**, each confirmed
  low-impact and none reachable from the tested registration/look/score/i
  path: a few undefined admin-command helpers (`BACKUP_D`/`TEMP_DIR` in
  `cmds/adm/restore.lpc`, `dump_socket_status()` in `cmds/adm/dumpsocket
  .lpc`, `callouts()` in `cmds/wiz/block.lpc`), one alt/legacy `quit2.lpc`
  command with its own pre-existing missing-quote typo (the *actual*
  `quit` command was tested and works fine), a genuinely-undefined
  `F_DEALER` macro used by exactly one vendor NPC (`d/city/npc/huoji.lpc`
  — `F_VENDOR` exists and is plausibly the intended replacement, but not
  swapped in since that would be guessing intent rather than a confirmed
  fix), a "Too deep recursion" seen only when `lpcc` compiles
  `d/nanhai/guangchang.lpc` standalone (never reproduced in real
  interactive testing, and the zone was never visited by either test run —
  flagged, not chased further), and `d/nanhai/luohanta/a.lpc`, whose
  **raw pre-conversion content is literally just the word "test"** (5
  bytes) — a placeholder stub left by the original author, not something
  this pipeline broke.

## Directories created

- `libs/xixingzhanji/log/` (driver's own log directory, resolves relative
  to launch CWD per §6 — `work/log/`, `work/data/`, etc. already existed in
  the raw archive).
- `work/adm/tmp/`, `work/binaries/` (referenced by `config.fluffos`'s `swap
  file`/`save binaries directory`, didn't exist in the raw archive).

## Re-verification pass: driver rebuild + formatter + WASM (2026-07-23)

- **LPC formatter** applied to all `work/*.lpc` (6496 files): 6419
  reformatted, 77 already-clean/unchanged, 0 self-checked errors.
- **Native re-test against the rebuilt driver** (`~/src/fluffos/build-debug/src/driver`):
  booted clean (only pre-existing compile warnings, no fatals). Full
  registration flow re-verified end-to-end with a fresh real Chinese
  name ("秦风廿五") — gb/big5 encoding → student-age y/n → `New` →
  English id → Chinese name → password ×2 → email → gender → attribute
  screen (`9` then `y` to accept) → landed in the real starting room
  (`南城客栈`); `look`/`score`/`quit` all produced correct Chinese
  output. `log/debug.log` clean of real errors. Reformat + new driver
  build introduced no regressions.
- **WASM test** (`scripts/wasm_client.js` against `build-wasm/src`): boots
  cleanly — the only preload-time errors are the expected non-fatal
  `Undefined function socket_create`/`socket_bind`/`socket_close` in
  `adm/daemons/ftpd.lpc` (no `sockets` package under WASM). Full
  registration flow **completed successfully** under WASM with a real
  Chinese name ("秦风测试"), same prompt sequence, reaching the same
  `南城客栈` room, `look`/`quit` both correct. The known
  `query_ip_number()` WASM limitation shows up cosmetically (the
  "您的网路连线地址为：" banner line prints blank instead of
  `127.0.0.1`), but this lib doesn't gate login on IP format anywhere
  reached by this flow, so it's display-only — a clean, fully-playable
  WASM result.

## WASM-enablement pass (2026-07, loopback/uptime/throttle + admin seed)

Standard WASM-first pass per AGENTS.md §1.3(b)/(e) and §1.5. Loopback =
`127.0.0.1`, any `127.` prefix, or an empty/non-string/malformed IP
(covers older WASM `query_ip_number()` garbage). Gates patched:

- `adm/daemons/band.lpc`: added `IS_LOOPBACK_IP()` macro (before
  `is_banned()`, ~line 149) and loopback short-circuits at the top of
  `is_banned()`, `create_char_banned()`, and `is_strict_banned()`.
- `adm/daemons/logind.lpc::logon()` (~line 92): the per-IP anti-flood
  throttle (`login_cnt > 19` destruct) is now loopback-exempt.
- `adm/daemons/logind.lpc::login()` (~line 174): the per-host character
  cap (`ip_cnt >= 30` destruct) is now loopback-exempt (added local
  `cip` to the declaration list).
- No `uptime()` startup-grace gate exists in this lib (checked; the only
  `uptime()` uses are cosmetic/cmwhod).

Admin seed: registered `fluffos` / display 浮浮 / password `Mud@2026`
through the real flow (gb → "no" student gate → new → id → Chinese name
→ password x2 → email → gender m → gift room "9" then "y"; no
super-password step in this lineage, unlike sibling xiaoyuxiyou). Granted
`(admin)` by appending `fluffos (admin)` to `/adm/etc/wizlist` (the
`WIZLIST` file read by `securityd.lpc::create()`). Verified after
reboot: login as fluffos → `update /adm/daemons/logind` →
"重新编译 ...成功！".

Retest: fresh normal registration (`qfxxzj` / 秦风) re-verified
end-to-end into 南城客栈 with `look`/`score`/`quit` correct; test saves
removed afterwards. No new errors in `log/debug.log`.

Save files for the orchestrator to add (both paths are tracked, not
gitignored):
- `libs/xixingzhanji/work/data/user/f/fluffos.o`
- `libs/xixingzhanji/work/data/login/f/fluffos.o`

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BBS_BOARD`、`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 35 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试 / Deep functional test (AGENTS.md §10.7)

Full round-two pass: native driver rebuilt not needed (already present),
booted from the lib root, played one continuous session via
`scripts/mudclient.py`/a custom `interact.py` wrapper (adaptive send/recv,
since the plain idle-based script mis-synced on this lib's non-blocking
"student age gate" prompt), registered multiple real Chinese-name
characters, tested combat, both skill-acquisition paths, quit, a real
wall-clock-gap reconnect, and grepped `debug.log` + `work/log/
RUNTIME_ERRORS` throughout.

### Bugs found and fixed

**1. `config.fluffos`: `maximum evaluation cost : 400000` — 6th confirmed
instance of AGENTS.md §7.90 (unrelated lineage: ES II mega-family, distinct
from the five lineages §7.90 already lists).** The very first cold compile
of `/std/char` (during the first-ever `make_body()` in registration) and,
separately, of `START_ROOM` (`/d/city/kezhan` + its NPCs, on a wizard's
first real-startroom login) blew straight through the 400000usec ceiling —
one instance severe enough to bypass even `catch()`
(`*Can't catch eval cost too big error.`, matching the `xlqy_early`
variant already on file). Raised to `5000000` (the project's standard
remedy value, already used by 30+ other libs). Verified: after the fix and
a driver restart, `grep -c "cost limit reached" log/debug.log` across the
rest of this test session (multiple registrations + an admin `goto` into
a never-before-loaded room) came back **0**.

**2. `adm/daemons/toptend.lpc::topten_save()` — unguarded `write_file(f,
str, 1)` into the never-shipped `/topten/` directory, THROWS (not just
returns 0) on this driver — new escalated-severity instance of AGENTS.md
§7.11, full write-up added to that section.** Unlike the already-documented
`nitan_ceshi` instance (same shape, but the `if (!write_file(...))
return notify_fail(...)` guard degraded gracefully there), the 3-arg
"overwrite mode" `write_file()` call here throws `*Wrong permissions for
opening file /topten/rich.txt for overwrite` / `"No such file or
directory"` — an UNCAUGHT error that sits textually before the player's
start-room `move()` in the same `logind.lpc::enter_world()` function, so
the whole rest of that function (including the move) silently never ran.
Every fresh registration completed every prompt, printed the normal
"目前权限" banner, and then left the new character parented to **no room
at all** — `look` printed "你的四周灰蒙蒙地一片，什么也没有。" (confirmed via
`environment(me) == 0`), and a subsequent `quit` then crashed separately
(see bug 4 below) because `environment(me)` was passed as `message()`'s
3rd argument. No error was ever visible to the connecting player, and
nothing short of a `debug.log`/`RUNTIME_ERRORS` grep gave any indication
why — this is exactly the "silent stall, only the crash log tells the
true story" shape AGENTS.md §7.11 exists to catch. Fix: added
`assure_file(f_name)` before the `write_file()` call (the lib's own
existing helper, already used correctly elsewhere).

**3. `adm/daemons/toptend.lpc::topten_add()` — `sscanf(astr, ...)` passes
the whole line-array instead of `astr[i]`, the current line — new §7.54
addendum (third distinct bug shape confirmed in this recurring
`toptend.lpc` daemon's `topten_add()`, alongside `xo_final`'s `== 0`
comparison typo).** The fallback parse-format retry
(`sscanf(astr, "%s(%s)%d;%*s", ...)`, one line below the correct
`sscanf(astr[i], "%s(%s)%d", ...)`) throws `*Bad argument 1 to sscanf
Expected: string Got: array` the moment ANY existing leaderboard line
fails the primary pattern — reproducible only once at least one prior
registration has already written a line to that leaderboard file
(explaining why this bug was intermittent across successive test
registrations in this same session: it depended on what a PRIOR test
character's line looked like, not on the new registration's own data).
Same blast radius as bug 2 (uncaught, aborts the rest of `enter_world()`,
same silent-void-room symptom). Fix: `astr` → `astr[i]`.

**4. `cmds/usr/quit.lpc:72` — `message("system", ..., environment(me),
me)` with `environment(me) == 0` (a downstream symptom of bugs 2/3, not
a bug in its own right once those are fixed).** `*Bad argument 3 to EFUN
message() Expected: string, array, object, array, Got: int(0)` on every
`quit` for a character that had never successfully been placed in a room.
No code change needed here — this was purely a consequence of the
registration-time bugs above; confirmed by re-testing `quit` after fixes
1–3 and seeing a clean "欢迎下次再来！" with zero backtrace.

**Defense-in-depth**: also wrapped `logind.lpc::enter_world()`'s call
into `toptend.lpc` in `catch()` (`catch("/adm/daemons/toptend"->
topten_checkplayer(user));`), since two independent, unrelated bugs (2
and 3 above) both lived in that one unguarded call site — a `catch()`
there means any THIRD undiscovered bug in `toptend.lpc` can no longer
take the entire registration flow down with it.

### Live verification

Root cause was found via a "call `donglai->environment()`" red herring
first (call_other cannot invoke a real efun like `environment()` unless
the target program defines a same-named wrapper function — it silently
returns 0 for ANY object, proving nothing) — the real diagnosis came from
reading `work/log/RUNTIME_ERRORS`, which showed the uncaught
`topten_checkplayer()` backtrace landing squarely between `enter_world()`
line 739 (the toptend call) and line 746 (the `move()` call), with the
`move()` never appearing anywhere in any backtrace across the whole test
session — proof it was never reached.

After fixes 1–3, re-verified with driver restart + fresh test characters:

- Registration flow (`gb → no → new → <id> → <Chinese name> → password
  ×2 → email → gender → 9 → y`) for **two independent characters**
  (李氏终验 male, 张氏终验 female), both correctly landing in the real
  starting room **南城客栈** (with board + NPCs visible), `look`/`score`/`i`
  all producing correct, gender-appropriate output.
- `fight` command against 疥顶小僧 (a `can_speak` humanoid NPC, per
  `adm/daemons/race/human.lpc`'s race-default `can_speak=1`) went through
  the safe `fight_ob()`/`fight_ob()` sparring path exactly as
  `cmds/std/fight.lpc`'s source predicts — HP dropped from sparring damage
  but the bout ended in a normal "疥顶小僧胜了这招，向后跃开三尺，笑道：承让！"
  concession, not a real kill. **The same `can_speak`-gated
  fight-vs-kill split flagged as a recurring pattern this session (fight
  routes to `accept_fight()`+`fight_ob()` for `can_speak` NPCs, straight
  to a real `kill_ob()` otherwise) is confirmed present here too** — see
  "发现但判定为既有设计" below; not fixed, matches this lib's own `help
  fight`/`help combat` text describing `fight` as "点到为止" sparring and
  `kill` as the real-damage command.
- No dedicated training-dummy object (`d/city/obj/muren.lpc`, a
  stat-mirroring `accept_fight()` NPC matching the "safe sparring
  mechanism" pattern the checklist describes) is actually placed in any
  room's `objects` mapping anywhere in the archive — dead content, not a
  bug (nothing calls or references it). The ordinary `fight`-vs-`can_speak`
  NPC route above IS this lib's real, reachable safe-sparring mechanism.
- Skill/sect acquisition, both paths: **organic** — `apprentice qin qiong`
  (秦琼, a real `create_family()`-holding sect master reached via admin
  `goto`+`summon`) correctly ran the NPC's `accept` logic and rejected the
  request with in-character dialogue ("这位小兄弟还是先去跟本府家将打打基础吧！") —
  a level-gate, working exactly as designed, not a bug. **Admin shortcut**
  — `cmds/arch/setskill.lpc` (`setskill <id> <skill> <level>`) exists and
  works: `setskill lifinal unarmed 5` applied cleanly as `fluffos`.
- `quit` → grep `log/debug.log` and `work/log/RUNTIME_ERRORS` (both exist
  and were checked; the driver's own `debug.log` lives at the lib-root
  launch CWD per this driver's path resolution, `work/log/` holds the
  mudlib's own simul_efun `LOG_DIR`/`RUNTIME_ERRORS` output — both grepped
  every round) → **empty of new errors after the fix**. No
  new-account-quit-deletes-account grace period exists in this lib's
  `quit.lpc`/`logind.lpc` (checked explicitly) — a plain `quit` was safe
  to test directly, no raw-socket-kill workaround needed.
- **Real wall-clock-gap reconnect**: registered 李氏终验, played (combat +
  admin setskill), `quit` cleanly, then reconnected several minutes later
  (real elapsed time spent drafting this NOTES.md section and the AGENTS.md
  §7.11/§7.54 additions in between, not a scripted no-op wait) — state
  persisted correctly: same room (南城客栈), same stats, the earlier
  `setskill`-granted `unarmed` skill level, and full HP regenerated from
  the intervening rest, all confirmed via `score`/`skills` after
  reconnect.

### 发现但判定为既有设计、未改动的现象

- **`fight` vs `kill` safe/unsafe split by `can_speak`** (see above) —
  matches this lib's own help text, not a bug.
- **`apprentice`'s level-gate rejection** (see above) — an NPC declining
  a too-weak player, standard sect-gating design, not a bug.
- Two multi-error clusters seen only via `lpcc`-style standalone
  compilation of `#include`-only fragment files were NOT re-chased this
  pass (already triaged in the "Confirmed NOT needed"/"lpcc_check.sh
  sweep" sections above from the prior conversion-pass verification);
  nothing new surfaced from live play this round beyond bugs 1–4.

### WASM

Not re-verified under WASM this pass (native-only; this project's WASM
build path is permanently blocked). Confirm via:
`curl -sS "$HTTPS_PROXY/__agentproxy/status"` — emsdk's
`storage.googleapis.com` dependency is denied by the proxy, unchanged
from every other lib checked this session. This lib's own prior WASM pass
(2026-07, above) already covers WASM-specific gates (loopback exemptions,
admin seed); the four fixes in this pass are driver-behavior-general
(eval-cost ceiling, missing-directory guards, an `sscanf` argument typo)
and apply identically under WASM once that build path is unblocked.

## 深度功能测试第三轮 / Deep functional test round three (2026-08-15, post driver-upgrade re-test)

驱动于 2026-08-12 升级后的重测。标准检查清单发现并修复一处问题：

- **`obj/user.lpc::reconnect()`（AGENTS.md §7.108，第十二条独立确认
  的血统——本档案与 shenzhou/shiji/shujian2008/shujian3/xianlvqiyuan
  等血统均无关联，属于此 ES II 大家族自己的一条独立分支）**：
  `adm/daemons/logind.lpc` 有同款 `exec(old_link, user);` 踢掉重复登
  录写法，`reconnect()` 缺少 `enable_commands()`。按 §7.108 记录的写
  法预防性修复，现场用两个真实连线复现"保持第一个连线不断开→第二
  个连线登录→答 y 踢掉旧连线"验证：`score` 修复后立即正常显示完整
  角色档案。

`cmds/wiz/update.lpc`（§7.106）、`adm/simul_efun/file.lpc` 的
`log_file()`（已有 `assure_file()`）、`master.lpc::log_error()`
（§7.10 的 `"arning:"` 大小写无关写法）均已是正确写法，`maximum
evaluation cost` 已经是 `5000000`（此前一轮 §7.90 修复），仅 `cat()`
补上 `read_file() || ""` 空值防护；本档案无 `adm/daemons/closed.lpc`，
不受 §7.107 影响。

### 现场验证摘要

驱动干净启动，管理员 `fluffos`/`Mud@2026` 登录（GB/BIG5 选择→未成
年人关卡"no"→id+密码）确认 `目前权限：(admin)`，`update
/adm/daemons/logind` 成功验证真实写入权限。踢掉重复登录重连路径现
场验证通过（见上）。`debug.log` 全程干净（803 行，无真实错误）。

### 本轮修改的文件

- `work/adm/simul_efun/file.lpc`
- `work/obj/user.lpc`

## §7.100 sweep (2026-08-19)

Fixed the corpus-wide `inherit ROOM; ... replace_program(ROOM);` redundant-replace bug (AGENTS.md §7.100). 216 live occurrences deleted: 213 via scripted sweep (`fix_710_room.py`), plus 3 hand-fixed roommaker-tool occurrences (`obj/roommaker.lpc`, "room_code"/`str` 3-occurrence variant). 3 already-commented-out instances left untouched. No real `.lpc` source found under `work/data/`. Verified via `build-debug` driver boot: clean compile, zero new "cannot replace"/"cannot bind" debug.log lines; confirmed serving via raw-socket connect on port 40080.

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

## AGENTS.md §7.19: enable_player() reentrancy guard (2026-09-01)

Same corpus-wide bug class as `mhxy`/`wuhanzhan`: `feature/command.lpc`'s
`enable_player()` wraps `enable_commands()` and is unconditionally
reachable from an NPC's `init()` via `setup()`/`reset_me()` (confirmed
on this lib's own `d/*/npc/zhangmen*.lpc`-family NPCs, matching
`mhxy`'s originally-documented `d/xueshan/npc/zhangmen.lpc` pattern).
Calling `enable_commands()` on an object that's already `living()`
makes the driver re-invoke that object's `init()` as a side effect;
since `init()` calls back into `enable_player()`, that is genuine
same-call-stack reentrancy that repeats until "Too deep recursion"
aborts a room's first-ever visit.

Fixed with a true reentrancy flag (`nosave private int
in_enable_player_now;`), NOT a bare `if (living(this_object()))
return;` guard — this lib's `feature/damage.lpc` `revive()` and
`cmds/std/sleep.lpc` `wakeup()`/`wakeup2()` all legitimately
re-invoke `enable_player()` while the object is still `living()`
(that's how a fainted/asleep character gets commands back), so a
living()-gated guard would silently break every one of those real
re-enables. `enable_player()`'s single body has no early `return`
statements, so the flag is set at entry and cleared once, before the
function's fall-through end. Verified with a single-file `lpcc`
compile check (exit 0, no errors) against `feature/command.lpc`.

## 深度功能测试（2026-09-04，round three，shop + 拜师）

新角度：南城客栈购物 + 方寸山云清拜师。2026-08-15 第三轮只测了
`reconnect()` / §7.108，没有走 `list`/`buy`，也没有拜师（早期
§10.7 对秦琼的 `apprentice` 是等级门槛拒收，不是门派收徒）。手足
`hxxtjqb` 同日同路径已通过。端口 40080。第一输入是 GB/BIG5 选单，
发 `gb`，然后「是否中小学学生」发 `no`，再英文 id。

### 实测过程

管理员 `fluffos` / `Mud@2026`（权限 `(admin)`）。既有存档气血正常
（`kee:200`，没有昏迷）。`clone /obj/money/gold` 可用。

`goto /d/city/kezhan`（南城客栈，店小二 `d/city/npc/xiaoer.lpc`，
`F_VENDOR_SALE`）。`list` 炸鸡腿八十文钱 / 桂花酒袋一两银子 / 花生豆
二十文钱等。本库 `buy` 格式是 `buy <物> from <人>`，不是光 `buy
jitui`。`buy jitui from xiaoer` 成功（「你向店小二买下一根炸鸡腿」）。
当场 `i` 是九十九两银子 + 二十文钱 + 炸鸡腿。

`goto /d/lingtai/inside6`，云清（`d/lingtai/npc/yunqing.lpc`）无门槛
收徒。`apprentice yun` 一次成功：恭喜成为方寸山三星洞第四代弟子。
`score` 职称「方寸山三星洞第四代弟子」、师承云清。菩提祖师
（`/d/lingtai/room`）对本门低道行弟子说「还需多加努力才能早悟大道」，
不要拿他当新手拜师点。`cmds/usr/save.lpc` 真正写盘，10 秒内再 save
是「你迟点才可以储存」。save 后杀驱动冷启动再登录，门派/师傅/银子
铜板都在。炸鸡腿未进 autoload。

本轮没有新的 programming bug。

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 9 line(s) in 3 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.


## 深度功能测试（§10.7，2026-10-04）— undefined macro and simul_efun gaps

- 1 file(s) `inherit F_SSERVER;` and no header defines it (1 did not compile: `syntax error, unexpected L_IDENTIFIER, expecting L_STRING or '('`). `#define F_SSERVER SSERVER` in `include/globals.h` (KB 04 §6.2, `scripts/lpc_alias_macro.py`). 0 still fail.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 here-document block(s) repaired (1 with the terminator glued to the last text line, 0 with it indented), so `End of file in text block` no longer hides the room or object behind them: `d/moon/bedroom.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-05）— 任务表里的 `.c` 路径与任务守护进程的防护

`scripts/lpc_dynamic_rows.py`：`d/obj/quest/dynamic_location`、`d/obj/quest/dynamic_quest` 里 243 行写的是原档案的 `.c` 路径。转档时文件已改名 `.lpc`，而显式后缀按原样解析，`load_object("/d/x.c")`、`new("/d/obj/quest/x.c")` 返回 0 且不报错（KB 03 §4.2，KB 06 §7.220），所以 `adm/daemons/questd.lpc` 读到的每一行都加载不出来：随机任务和任务物品从未生成，在 `create()` 里直接对结果调用 `tar->set()` 的版本还会崩溃，连带加载它的 cron 守护进程和 `give` 的任务钩子。这些行已改为 `.lpc`；另有 14 行指向的文件两种后缀都不存在（档案缺内容），保持原样。
`scripts/lpc_dynamic_quest_guard.py`：2 处 `spread_quest()` 调用（`init_dynamic_quest()` 的循环里）包进 `catch()`，缺失的任务物品或编译不过的房间只跳过那一个任务，守护进程照常加载、其余任务照常生成。
验证：`adm/daemons/questd.lpc`和 cron 守护进程在新进程里加载（HEAD 一次，工作树三次，选房是随机的）：HEAD 通过 2 个，工作树三次分别通过 2、2、2 个（共 2 个），无回退。

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `std/room.lpc`：`make_inventory()` 用 `catch()` 包住 `new(file)`，做不出来就返回 0；`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 崩溃，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-06）— 编译警告整理

`scripts/lpc_warnings.py xixingzhanji --fix`：无用局部变量 914 个、`varargs` 47 处、转义 13 处、`nosave` 函数 23 个改 `protected`、裸 `return` 1 处，共改动 498 个 `.lpc`。这些文件在 HEAD 与工作树分别加载（新进程）：483 -> 483 通过，无回退；`scripts/lpc_audit_removed_locals.py HEAD` 的 17 条候选都是声明被重建（仍在用的名字保留）或同名的 efun 调用（`time()`）。手工：`d/moon/npc/yutu.lpc` 的 `int kill_ob()` 覆盖了 `/feature/attack.lpc` 的 `void kill_ob()`，还 `return ::kill_ob(victim)`（void 值），改为 `void`（没有调用者读它的返回值）。启动时警告 489 -> 0；新进程启动后新角色注册（英文名、中文名、密码、邮箱、性别、天赋）进入游戏，`look`、`score`、`quit` 正常。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 13 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 6 个，只在 #if 分支用的声明移进分支 0 个文件；改动 17 个文件，HEAD 与工作树各载入一次无回退（17 objects; HEAD PASS 17, tree PASS 17; regress 0; newly loading 0），这些文件的警告 39 -> 20。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 3）

- `daemon/skill/*-archery.lpc` `practice_skill()`：`(: throw_weapon :);` 只造函数指针不调用（练习本就不该射箭），删去。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 5）

- `daemon/skill_wiz/archery/xuanyuan-archery.lpc` `practice_skill()`：`(: throw_weapon :);` 只造函数指针不调用，删去。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["tell"/"finger"] & SVC_KNOWN)) {` 里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 体为空（“无副作用”警告）；把 `#if`/`#endif` 挪到 if 外面（KB 04 §6.10，2026-10-07 那次扫描漏掉了 `! (` 带空格、大括号另起一行的写法）。载入无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["finger"/"tell"] & SVC_KNOWN))` 块里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 为空（“无副作用”警告报在下一句）；把 `#if`/`#endif` 挪到 if 外面（KB 04，2026-10-07 那次扫描漏了 `! (` 加括号换行这种写法）。载入无回退。
- 2026-10-14（同一次重扫，手工部分，与 wuhanzhan/xlqy_early 同源同修）：
  - `d/kaifeng/ground.h` 加 `GROUND_TABLES_INHERITED` 守卫；`colors.h` 加防重复包含。
  - `jiasha.lpc` 的 `init()` 先后调用 `cloth::init()` 与 `unique::init()`。
  - `yaoguai_type` 的重复声明去掉。
  - `feature/alias.lpc` 的 `last_time` 改名 `last_cmd_time`（与 NPC 自己存档的同名字段分开）。
  - `lijing`/`xiwangmu` 的 `die`/`unconcious` 和 `yutu`/`jinren` 的 `kill_ob` 改 `void`。
  - `reporting.lpc` 未用的 `str` 删去；`roommaker` 被覆盖的 `special_props` 表删去；没有定义的 `int long();` 原型删去。
  - 改动的对象 HEAD 与工作树各载入一次，无回退。

- 2026-10-14：1 个文件用了颜色宏（`HIW`、`NOR`）却没有 `#include <ansi.h>`（首个错误 `syntax error, unexpected L_STRING`）；开头补上（KB 04 §6.1、§6.3）。新编译出来的文件露出的警告一并清掉（删去未用局部变量，有返回值函数里的空 `return;` 改为 `return 0;`）。新进程比对 HEAD 与工作树：1 个对象，新增载入 0，回退 0。

- 2026-10-14（补）：`cmds/usr/quit2.lpc` 的 `if (login_status = …) {` 少了收尾的 `}`，存档、`destruct(me)`、`return 1;` 被关进了 if，后面的 `do_drop()` 被读成局部声明，整份不编译；照 `quit.lpc` 的结构在频道消息后补上 `}`，现在载入。

## 其他体系的属性名（2026-10-15，KB 06 §7.241 第三类，`--any-file`）

1 个文件（技能、绝招、兵器、书籍、区域 NPC 等）来自侠客行体系（qi/jing/neili），而本库人物是 gin/kee/sen/force：`receive_damage("qi", ...)` 报 `伤害种类错误`，`query("neili")` 永远为 0。按 qi→kee、jing→sen（本库学习/读书指令消耗的就是它）、neili→force、max_neili→max_force、jiali→force_factor 改名（`scripts/lpc_port_es_props.py --any-file`）。

## 治疗/疗伤的属性名（2026-10-15，KB 06 §7.241）

`receive_heal()`/`receive_curing()` 也只接受本库的种类。2 个文件（多为只调用 `receive_heal`/`receive_curing` 的药物、NPC）来自侠客行体系，按 qi→kee、jing→本库学习指令消耗的池、neili→force 改名（`scripts/lpc_port_es_props.py --any-file`）。


## 转码吃掉的引号（2026-10-15，KB 03）

原档在右引号前有一个孤立的 GBK 前导字节，转 UTF-8 时连引号一起丢了（如 `return name + HIM "发作身亡了;`），字符串一直延续到后面，文件编译失败：`/d/obj/books-nonskill/hmeng014`。补回引号（`scripts/lpc_fix_eaten_quote.py`）。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

16 个文件、21 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`），多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/d/city/npc/obj/choupao`、`/d/city/npc/obj/bingfu`、`/d/city/npc/obj/cloth`）。本库 NPC 基类 `std/char/npc.lpc` 的 `carry_object()` 第一句是 `if (file->query_unique())`，对不存在的文件直接 call_other，驱动在这里报 `call_other() couldn't find object`，`new()` 来不及返回 0，所以只要 NPC 带着一件本库没有的物品就载入不了（调用处加判断对它无效）。在它前面补 `if (!objectp(load_object(file))) return 0;`（`--base`），缺的物品就跳过，NPC 照常载入；上面那些调用处同样改成带判断的块（基类以后改回去也不怕）。载入检查：改动的文件改前能载入 1 个，改后 16 个（15 个原来载入不了），没有退步；其余 1 个另有原因（多为 `set_skill()` 了本库没有的武功）。

## 去掉的预定义宏 `SAVE_EXTENSION`（2026-10-18，KB 04 §6.11）

老版 MudOS 给每个 LPC 对象预先定义了 `SAVE_EXTENSION`（`".o"`）；FluffOS 的 ChangeLog（COMPAT_BUSTER 一条）把它删了，改用 `__SAVE_EXTENSION__`。本库没有自己 `#define` 这个宏，用到它的文件一律 `Undefined variable 'SAVE_EXTENSION'`，整个对象载入不了。改成 `__SAVE_EXTENSION__`（`scripts/lpc_fix_predefined_macro.py`）：`adm/daemons/network/netmail.lpc`。`netmail` 是网络邮件守护进程（本库缺 `mailer.h` 等头文件，改后仍载入不了）。改后用 `lpcc` 逐个载入这些对象：0 个通过，1 个还有别的错误（`adm/daemons/network/netmail`：/adm/daemons/network/netmail.lpc:17: error: Cannot #include mailer.h）。

## 蓬莱三星的 `ref()` 是保留字（2026-10-18，KB 04 §6.14）

福星、禄星、寿星（`d/penglai/npc/`）里有一个函数叫 `int ref ()`，`call_out("ref", 20)` 去调它；`ref` 在 FluffOS 里是关键字（引用），`unexpected L_REF`，三个 NPC 都载入不了。函数和 `call_out` 都改叫 `reff`（本系里 dtxyzjb、zitengzhan 早就这么改，`call_out` 却没跟着改）：`d/penglai/npc/fuxing.lpc`、`d/penglai/npc/luxing.lpc`、`d/penglai/npc/shouxing.lpc`。改后载入：3/3 通过。

## `d/moon/obj/poem` 两句诗丢了收尾的引号（2026-10-18，KB 03 §4.6）

`string *poem` 数组里 `"不放玉花飞堕地，留在广寒宫阙。,` 和 `"把酒送春春不语，黄昏却下潇潇雨。,` 的收尾引号没了（转码时跟半个汉字一起丢了），下一行的开引号把字符串合上，后面的诗句成了代码：`Illegal character 0xe6`，整个物件载入不了。补回 `",`。载入：通过。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 3 个对象设了本库没有文件的武功（4 个名字，最多的是 `chanting`、`essencemagic`、`houquan`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：3 个里 3 个通过。（`scripts/lpc_guard_set_skill.py`）

## 补回本库没有的基类文件（2026-10-18，KB 04 §6.15）

下面这些基类本库没有，继承它们的对象（房间、NPC、物品）整批载入不了（`inherit XXX;` 的宏没定义，或者 `inherit "/std/…";` 的文件不在）。同系的库里有同名文件，两库有大量逐字节相同的文件（亲缘关系），所以从那边原样拷来，缺的宏补进全局头文件 `include/globals.h`：`/feature/dealer`（宏 `F_DEALER`）←sjshv150，1 个对象继承它，抽样 1/1 载入；`/std/weapon/unarmed`（宏 `UNARMED`）←sjsh，1 个对象继承它，抽样 1/1 载入。每个基类补回后单独载入、再抽样载入使用它的对象，基类载不进来或者一个用户也载不进来的就撤掉（本库撤掉了它们，不再补）。（`scripts/lpc_restore_bases.py`）

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 8 处、8 个文件：`dagonforce`→`dragonforce`（4 处）、`hellfire_whip`→`hellfire-whip`（2 处）、`yange_blade`→`yange-blade`（1 处）、`dragon-step`→`dragonstep`（1 处）。（`scripts/lpc_fix_skill_names.py`）

## 武功基类缺少 NewRandom()（2026-10-19，KB 06 §7.261）

基本武功（`boxing`、`houquan`、`westsword`、`taiji-quan` 等）用 `action[NewRandom(i, 20, level/5)]` 挑招式；`NewRandom()` 和它调用的 `sum()` 在别的库的武功基类里有，本库的 `/std/skill.lpc` 是更精简的版本，没有，于是这些武功全都报 `Undefined function NewRandom` 编译不过，有这门武功的人物只能空手。把这一对函数（115 个库共用的同一份文字）补进武功基类，受益武功 2 个：`/daemon/skill/jueqingbian.lpc`、`/daemon/skill_wiz/whip/jueqingbian.lpc`。（`scripts/lpc_restore_skill_helpers.py`）

## 找不到父类函数的 ::fn() 调用（2026-10-19，KB 06 §7.259）

`/d/city/npc/duguoyin.lpc`共 1 个物件里写着 `::create();`、`::init();` 这类调用，而它们继承的基类并没有这个函数。老驱动把这种调用当成什么都不做、返回 0 的空调用，本驱动在编译时报 `Unable to find the inherited function 'init'.`，整个物件载入不了。这些物件的错误只有这一种（其他错误清掉之后才露出来的），逐个删掉这些调用（`return ::fn(...)` 改成 `return 0;`）。（`scripts/lpc_fix_dangling_super.py`）

## 出口指向不存在的房间（2026-10-19，KB 06 §7.257）

下列房间的出口写的文件不存在，而对面恰好只有一个房间的出口指回本房间，所以按对面的房间改正（笔误、大小写、路径少了一级）：

- `/d/qujing/wuji2/shandao3.lpc` 的 `west` 出口：`guankou` → `goukano`
- `/d/qujing/wuji2/shandao4.lpc` 的 `east` 出口：`guankou` → `goukano`

改后房间照常载入（与 HEAD 逐个对比，没有退步），出口现在指向存在的房间。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 被注释吞掉的 inherit / include（2026-10-19，KB 06 §7.274）

`/daemon/class/moon/moonshentong/shiyue.lpc`：`inherit SSERVER;`。这些指令接在上一行 `//` 注释的末尾（档案里丢了换行），成了注释的一部分，驱动看不到：缺 `inherit` 的技能报 `Undefined function offensive_target`，缺 `#include <weapon.h>` 的兵器报语法错误。`scripts/lpc_fix_swallowed_directive.py` 把换行放回去。载入检查 1 个文件，1 个原来编译不过、现在载入，没有退步。

## 补回丢失的标点（2026-10-19，KB 03 §4.6）

转换时丢掉的分号、逗号、引号或文件末尾的 `}`，共 1 个文件，修前 HEAD 载入失败。别的库里同路径的完好副本只比这里少几个标点，按它补回（括号里是那个库）：`/d/obj/quest/quest_cl.lpc`（dtxywzxzb）。修后与 HEAD 逐个对比载入：这 1 个物件全部载入，没有退步（`scripts/lpc_restore_from_twin.py`、`lpc_fix_eaten_quote.py --comma`、`lpc_fix_eof_braces.py`）。

## 补回丢失的标点，另一个版本的完好副本（2026-10-19，KB 03 §4.6 第四轮）

`/daemon/class/yaomo/xueshan/dengxian-dafa/hufa2.lpc`：`inherit SSERVER;` 丢了开头的 `i`（`nherit`，注释行之后）；补回后载入，没有警告。同一个文件在 hxxtjqb 里完好，但那份少一个局部变量声明，所以用 `--diff --extra` 补，多出来的未使用声明 `lvl2` 删掉。

## `call_out_info()` 的每一项只有 3 个元素（2026-10-20，KB 06 §7.287）

驱动返回的是 `({ 物件, 函数, 延迟 })`，不带 call_out 的参数，旧代码读第 4 项 `info[i][3]`（`callouts` 指令、`calloutd`、`cod` 工具）一读就报 `Array index out of bounds`，指令从第一行起什么也打印不出来。改为 `(sizeof(info[i]) > 3 ? info[i][3] : 0)`（`scripts/lpc_fix_callout_info.py`）。改动：`/cmds/wiz/callouts.lpc`（1 处）。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 5 处）。改动：`/adm/daemons/logind.lpc`（1 处）、`/cmds/wiz/dns.lpc`（1 处）、`/d/wiz/npc/jing.lpc`（3 处）。

## `callouts`：`sizeof(info[i]) == 4` 把每一行都挡掉了（2026-10-20，KB 06 §7.287）

驱动的 `call_out_info()` 每项只有 3 个元素，输出行前的守卫 `if (sizeof(info[i]) == 4)` 永远不成立，指令只打印表头。改为 `>= 3`。改动：`/cmds/wiz/callouts.lpc`（1 处）。

## `socket` / `dumpsocket` 指令：`dump_socket_status()` 驱动里没有（2026-10-20，KB 06 §7.291）

这些巫师指令 `write(dump_socket_status());`，MudOS 的 efun 在 FluffOS 里不存在，指令编译不过。在模拟 efun 文件里补了 `dump_socket_status()`：用 `socket_status()` 排出同样的表（没有 sockets 包的构建，比如 WASM，只有表头；`scripts/lpc_add_sefun.py dump_socket_status`）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库现有的 NPC 文件里没有字面写成空 `chat_msg` 的（扫描只认 `set("chat_msg", ({ }))`）；守卫挡的是运行时才为空的列表和以后新增的 NPC。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/std/char/npc.lpc`（共 1 个文件）。

## 巫师命令不带参数时对 0 调用 efun（2026-10-21，KB 06 §7.336）

巫师（管理员）把命令敲成不带参数时，驱动把 0 传给字符串参数；下面的命令第一句就把这个 0 交给 efun，运行时报 `Bad argument 1 to ...`，这条指令从来没有用过。用 `scripts/lpcc_bare.py` 不登录、在一次 `lpcc` 求值里以 0 调用 `main()` 逐个确认后，由 `scripts/lpc_fix_bare_arg.py` 在第一处使用参数的语句前加守卫：文件自带 `int help(object me)` 的，守卫是 `if (!arg) return help(me);`（`help()` 定义在 `main()` 之后的 1 个文件补了原型 `int help(object me);`，否则编译报 `Undefined function help`）。改动（1 个文件，括号里是接住 0 的 efun）：`/cmds/adm/dumpprog.lpc`（`new`）。加载检查 HEAD 与工作树对照，没有退步。

## 拼错的 `call_out()` / `input_to()` 目标（KB 06 §7.349，2026-10-21）

计时器或输入提示给驱动的函数名和文件里定义的差一个字母；驱动对不存在的函数静默不理，所以对应的计时从来没有触发过。调用和配套的 `remove_call_out()` 改成已定义的拼法：`find_seal`：`disapprear` → `disappear`（法术产生的封印十分钟后从不消失）。改动：`/d/jjf/obj/find_seal.lpc`。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 11 条注册（6 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/d/changan/pinqiting.lpc`（`do_pass`、`do_resign`）、`/d/city/npc/duguoyin.lpc`（`do_vendor_list`）、`/d/eastway/npc/petboss.lpc`（`do_cost`、`do_list`、`do_upgrade`）、`/d/pansi/npc/qingxia.lpc`（`do_yes`）、`/d/qujing/jisaiguo/obj/luche.lpc`（`do_get`、`do_put`）、`/d/qujing/wudidong/cave2.lpc`（`do_push`）。最多的函数名：`do_push` 2 处、`do_pass` 1 处、`do_resign` 1 处、`do_vendor_list` 1 处、`do_cost` 1 处。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/chinesed.lpc` ← aoxiangtianji：`chinese_month()`（1 处调用）、`chinese_period()`（1 处调用）；`/adm/daemons/moneyd.lpc` ← aoxiangtianji：`price_str()`（3 处调用）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 1 个函数没有补（other 1）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/cmds/usr/bbs.lpc`:`confirm_l_choice`。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 3 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）。

本库 3 处（2 个文件）：拼名字的赋值 3 处。例：`name[0..1]` → `name[0..0]`（`/d/nanhai/npc/master.lpc:104`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：4 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 4 处（2 个文件）：`if ((strlen(name) < 2) || (strlen(name) > 12)) {`（`/adm/daemons/logind2.lpc:885`）；`if ((strlen(name) < 2) || (strlen(name) > 16)) {`（`/d/gao/npc/name.lpc:49`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 6 个文件；茶馆猜诗 `mixup` 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 血条 / 表情标题按字节算显示宽度（2026-10-23，KB 06 §7.365）

老档把汉字当两字节：`bar_string[0..(val * N / max) * 2 - 1]` 把「格数」换成字节下标，半格血条在本驱动（按字符算区间）上会整条画满；巫师表情 `edemote` 的 `repeat_string("─", 13 - (strlen(emotion) / 2))` 也会少减汉字宽度。`scripts/lpc_fix_display_pad.py`：去掉 CJK 血条 / 空白条上的 `* 2`（`jings`/`qis` 赋值和 `blank_string3[0..(23-a)]` 的 23→11 一并改），表情标题去掉 `/ 2`；ASCII 空格的 `none_string` / `empty_string` 仍保留 `* 2`（一格两个空格）。本库 4 处（2 个文件）。证明（`lpcc_eval.py` hhsj）：`tribar_graph(6,9,12)` 在 HEAD 画出整条 12 个■，改后为 6 个■+3 个□；麻将 `strlen(tempB)/2` 是两字符牌码，未改。


## 洗衣盆 is_container 映射缺值编不过（2026-10-27，KB 04 §6.28 Also）

`d/gao/obj/pen.lpc`（或 `d/qujing/gao/obj/pen`）的 `is_container()` 写成 `set("objects", ([ "/u/bula/gao/obj/kaoji" ]));`：映射只有键没有值（`unexpected ']'`），对象无程序。同族 hy5 / xyj2000 已把该函数注释掉。改成标准的 `return 1;`。证明：HEAD 加载失败；改后加载成功。

## 悬空 ::init / unique::init（2026-10-27，KB 06 §7.259 Also）

`kugu-1/2/3`、`kunxian-suo` 写 `::init();`，`tianyi` 写 `unique::init();`，而 `F_UNIQUE` / `ITEM` / `feature/unique` 没有 `init`；本驱动编译报 `Unable to find the inherited function 'init'`（tianyi 带 `in file 'unique'`），物件无法加载。老驱动把空父调用当返回 0。`lpc_fix_dangling_super.py` 删掉这些语句；`cloth::init()` 保留。证明：HEAD 加载失败；改后加载成功。

## dami 误调 init_unarmed（2026-10-27，KB 04 §6.25 Also）

`d/obj/food/dami.lpc` 继承 `ITEM`+`F_FOOD` 却调用 `init_unarmed(5)`（并 `#include <weapon.h>`），未继承空手兵器基类，驱动报 `Undefined function init_unarmed`。手足 hymud 已注释该行。删掉该调用与无用的 weapon 头。证明：HEAD 加载失败；改后加载成功。

## 深度功能测试（2026-10-27，§6.25 tell_object 参数顺序）

`tell_object("…", me/who)` 参数颠倒（消息当对象）；改为 `tell_object(me/who, "…")`（guest.lpc）。证明：残渣 0；抽样 guest/rukou/forest_c 加载。

## 深度功能测试（2026-10-27，§6.25 tell_object 路径当房间）

`tell_object("/…", …)` → `tell_room(load_object("/…"), …)`（去掉 `.lpc`）。


## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（2026-11-09，DAEMON→cmd_m 残余语料扫 §6.16/§6.15）

`adm/daemons/network/pingd|pingtcp`（或同族路径）继承 `DAEMON`：补 `#define DAEMON "/std/cmd_m"`（若缺），收养精简 `std/cmd_m.lpc`，并在需要时补 `include/uid.h`。本轮为 2026-11-04 二十三库扫的残余。

## toptend 缺目录：enter_world 写排行榜抛错（2026-11-10，KB 05 §7.11）

`adm/daemons/toptend.lpc` 的 `topten_save` 对 `/data/topten` 或 `/topten` 做 overwrite `write_file`，目录 gitignore 未入档；新人 `enter_world` 触发时抛 *Wrong permissions … No such file or directory*，master 刷「臭虫」WARNING。`scripts/lpc_fix_topten_dir.py`：补 `create()`（`seteuid(ROOT_UID); mkdir(...)`）+ `assure_file(f_name)`，并写入 `wasm_keep_dirs`。xfbhh 抽检：无 keep 目录冷启动后登录写出 rich/exp/…，无 debug.log。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，port 40080。`scripts/play_login.py` 注册并执行 `look`/`score`/`i`/`quit`。
- 驱动 stdout 与 `debug.log` 无 `*Error`/`Wrong permissions`/`Could not open`/`执行时段错误`。本轮无新编程缺陷。

## `adm/daemons/toptend.lpc` 空榜单与 `sscanf` 崩溃修复（2026-11-15，KB 06 §7.385）

- 通过 `scripts/lpc_fix_topten_guard.py --apply` 将 `topten_query`/`topten_del`/`topten_add` 内的 `file_size(...) == -1` 改为 `<= 0`，补充 `- ({ "" })` 与 `topten_del` 后 `stringp()` / `!sizeof(astr)` 空表保护（空表复用原建榜语句），并将未注释的 `sscanf(astr, "...;%*s", ...) != 3` 改为 `astr[i]` 与 `< 3`（并列行下 FluffOS 将 `%*s` 计入返回值）。已验证 `lpcc_eval.py` `load_object("/adm/daemons/toptend")` 编译加载通过。
## `daemon/class/` 兵器外功 `perform` 徒手崩溃修复（2026-11-19，KB 06 §7.246）

- 扩展 `scripts/lpc_fix_perform_weapon.py` 扫描 `daemon/class/`（同步修补 `! (ob = me->query_temp("weapon"))` 已检判定以消除误报），为本馆 `8` 个未判空直接解引用 `me->query_temp("weapon")` 的绝招补全 `if (!objectp(...)) return notify_fail(...)` 保护。
- 验证：全 `8` 文件 `HEAD` 与工作树差分 `lpcc` 载入零回归（全批 52 馆 1,368 文件 `PASS=1367 FAIL=1` 与 `HEAD` 一致，`regressions=0`），代表馆 `dtxywzxzb` `huohun` 与 `xbtxiii` `lastattack` 徒手实测由 `--head` `*Bad argument 1 to EFUN call_other()` 转为 `err=0`，`lpc_format_changed.py` 与 `scripts/lint.py --files` 均零错误零告警。

## `d/wiz`/`cmds/wiz` UTF-8 中文长度阈值与奇偶位字符校验修复（2026-11-19，KB 06 §7.362 / §7.363）

- 因历史修补脚本跳过含 `/wiz/` 路径而遗漏：修复 `/cmds/wiz/sm.lpc` `check_legal_name()` 中 `strlen(name) < 3 || strlen(name) > max_len`（拒绝合法 2 字法宝名却放行 5-8 字）与 `i % 2 == 0 && !is_chinese(name[i..<0])`（漏检奇数位 ASCII）改为 `< 2 || > max_len / 2` 与逐字 `!is_chinese(name[i..i])`。
- 验证：全 `42` 馆 / `62` 文件 `lpcc` 差分编译全部通过（`ok=62, regressions=0`）；代表 `lpcc_eval.py` 实测 `xyj2000` `sm`（`法宝` `0->1`、`金a棒` `1->0`、`一二三四五` `1->0`）、`mhxy` `comment`（`好` `0->1`、`好a` `1->0`）、`hxxtjqb` `huang`（`天龙` `0->1`、九字 `1->0`）、`hy2000`/`xjcq2000` 自创武功（`剑` `0->1`、`剑a` `1->0`、七字 `1->0`）均与预期一致；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。

## `call_out` / `input_to` / `add_action` 缺失回调与房间语法修复（2026-11-19，KB 06 §7.349）

- `/daemon/class/puti/qianjun-bang/leiting.lpc` 按同源实现补回 `call_out("remove_broken_weapon", ...)` 缺失的 `remove_broken_weapon(object ob)`，使断掉的 `no_get` 兵器可按时清理。
- 验证：全批 `32` 馆 / `34` 文件 `lpcc` 差分编译全部通过（`ok=34, regressions=0`）；代表 `lpcc_eval.py` 实测 `nitan6` `hai_end`（`no_exert` `30->0`）、`hxxtjqb` `remove_broken_weapon`（`w_after=0`）、`cctx` `neishi`（`*No program -> loaded` + `do_circle`）、`dtxyzjb` `qnbank1`（`*No program -> loaded` + `do_deposit`）；`lpc_format_changed.py`、`scripts/lint.py --files` 与 `10/10` 实库 `play_boot.sh`+`play_stop.sh` 均通过。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/adm/daemons/logind.lpc`、`/adm/daemons/logind2.lpc`、`/d/death/npc/yanluowang.lpc`、`/d/obj/fabao/huntian-ling.lpc`、`/d/obj/fabao/kunxian-suo.lpc` 等共 `9` 个文件 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/d/jjf/zuixing2.lpc`（共 `1` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-27 油葫芦 `do_drink()` 裸指令崩溃修复（KB 06 §7.418）

- 修复 `d/obj/food/youhulu.lpc` 的 `do_drink()` 在未判断 `arg` 前直接调用 `present(arg, who)`，导致携油葫芦输入裸 `drink` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (arg && me == present(arg, who) && ...)`，使无参调用安全回落至 `::do_drink(arg)`（`youhulu-do-drink-null-arg`）。

## 2026-11-27 物件编辑器 `do_mkobj()` 裸 `mkobj` 崩溃修复（KB 06 §7.422）

- 修复 `obj/objmaker.lpc` 的 `do_mkobj()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s", file)`，导致巫师输入裸 `mkobj` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s", file) != 1)`（与同文件 `do_rset`/`do_rrset` 一致，`objmaker-do-mkobj-null-arg`）。

## 2026-11-27 定时广播 `msgd.lpc` `do_delmsg()` 裸 `delmsg` 崩溃修复（KB 06 §7.423）

- 修复 `adm/daemons/msgd.lpc` 的 `do_delmsg()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%d", i)`，导致输入裸 `delmsg` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%d", i) != 1)`（`msgd-do-delmsg-null-arg`）。

## 2026-11-27 西游取经饮食道具 `do_eat()`/`do_drink()` 裸指令崩溃修复（KB 06 §7.424）

- 修复 `d/qujing/baoxiang/obj/dan.lpc`、`d/qujing/pansi/obj/doufu.lpc`、`d/qujing/wuji/obj/jing.lpc`、`d/qujing/wuji2/obj/jing.lpc` 在未判空 `arg` 前直接调用 `present(arg, ...)`，导致玩家输入裸 `eat`/`drink` 时抛出 `*Bad argument 1 to present()` 的问题：补齐 `arg ? present(arg, who) : 0` / `if (!arg || present(arg, me) != dan)` 判空保护（`qujing-food-drink-null-arg`）。

## 2026-11-28 西游取经容器 `do_put()`/`do_get()` 裸指令崩溃修复（KB 06 §7.425）

- 修复 `d/qujing/biqiu/obj/elong.lpc`、`d/qujing/chechi/obj/chantai.lpc`、`d/qujing/chechi/obj/guizi.lpc`、`d/qujing/chechi/obj/youguo.lpc` 的 `do_put()`/`do_get()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s in/from %s", item, id)`，导致玩家输入裸 `put`/`get` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, ...))`（`qujing-container-put-get-null-arg`）。

## 2026-11-28 将军府军械归还 `do_huan()` 裸 `huan` 崩溃修复（KB 06 §7.427）

- 修复 `d/jjf/npc/qinping.lpc` 的 `do_huan()` 在未判空 `arg` 前直接调用 `present(arg, me)`，导致玩家输入裸 `huan` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (!arg || !objectp(ob = present(arg, me)))`（`sender-qinping-do-huan-null-arg`）。

## 2026-11-28 开封比武场 `ground2.lpc` `do_debug()` 裸指令崩溃修复（KB 06 §7.429）

- 修复 `d/kaifeng/ground2.lpc` 的 `do_debug()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s %s %s", s0, s1, s2)`，导致输入裸 `@debug@` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s %s %s", s0, s1, s2) != 3)`（`kaifeng-ground2-do-debug-null-arg`）。

- **2026-11-28（KB 06 §7.432）**：修复 `/d/dntg/hell/wang.lpc`、`/d/dntg/hgs/npc/liuer-mihou.lpc` 中地府阎王 `do_kill(string arg)` 与六耳猕猴 `do_get(string arg)` 均未判空 `arg` 即调用 `present(arg, environment(...))`，裸 `kill`/`get` 触发 `*Bad argument 1 to present()` 崩溃，补齐 `!arg ||` 判空保护，使裸指令回落标准指令。

- **2026-11-28（KB 06 §7.438）**：修复 `/d/changan/bx.lpc` 蒙古大夫医馆 `do_bianxing(string arg)` 在 `if (arg)` 前误调 `present(arg, environment(me))` 且未判空 `ob` 导致的裸 `bianxing`/无效目标崩溃。

### 2026-11-29 指令运行期崩溃批量修复（§7.452）
- 修复 `/cmds/arch/cpu.lpc` 中的运行期报错（`cpu.lpc` `uptime()==0` 除零 / `xupdate.lpc` `foreach(0)` / `ban.lpc` `sprintf` 参数缺失）。

## 深度功能测试（2026-11-29 Readiness Pass Wave 17）

- 修复巫师指令编译缺陷：`cmds/wiz/block.lpc` 将未定义调用 `callouts(obj->query_temp("reply"))` 修正为 `obj->delete_temp("reply")`，`lpcc` 零告警（`cmds/adm/restore.lpc` 依赖库内未启用的 `backupd.bak`）。
- 复验通过：`play_survey --relogin` 新建角色登录/存盘/重登 `in/0err/relogin:in:0`，实机漫游 `11` 室 `30` 步 `0` 报错，可达房间加载 `294/294`、对象 `190/190`、`0` 死出口，全指令加载由 `111/113` 升至 `112/113`，裸指令 `0` 报错。

## 深度功能测试（2026-12-01，Readiness Pass 2 Wave 17 实机全指令与战斗巡检）

- 使用 `scripts/play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat` 巡检：130 个指令与实机战斗均 0 运行时错误。

### 深度功能测试（2026-12-01，Readiness Pass 3 Wave 2 跨馆巫师/拍卖指令总清扫）

- 同步修复 `cmds/wiz/mv.lpc` 缺失 `file_size(src) == -1` 检查导致 `rename(src, dst)` 抛出 `lstat failed` 的问题（KB 06 §7.466 / Rule #248 `mv-missing-src-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/wiz/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 12 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`239v/4err->0`）：fixed cmds/adm/restore.lpc undefined BACKUP_D/TEMP_DIR/DUMP_DIR/BACKUP_DIR + guard。

## 深度功能测试（2026-12-04，西游记2000 全流程实玩与跨馆修复）

- 修复 `adm/daemons/logind.lpc` 登录首屏 BIG5 乱码（`き絏` / `﹁村癘` 等 GB18030 误解码字节无损还原为正确繁体 UTF-8；永久 CI 规则 Rule #261 `logind-big5-mojibake`，KB 06 §7.479，全库 62 馆同步修复）。
- 修复 `d/wiz/init.lpc` `do_finish()` 新手完成天赋分配首次进城未穿新手衣物（补 `me->save_autoload(); me->restore_autoload();`，首次落地即穿戴 `粗布衣`/`skirt`+`shoes`，全库 25 馆同步修复）。
- 修复 `d/death/npc/pang.lpc` 还阳提示错别字（`满满地聚成了一个人的样子` → `慢慢地聚成了一个人的样子`，全库 38 馆同步修复）。

## 深度功能测试（2026-12-06，WASM 首屏登录去阻断优化）

- 调整 `adm/daemons/logind.lpc` `logon()` 直接调用编码回调的 `"gb"` 分支，跳过过时的首屏 `Select GB or BIG5` 编码选择，浏览器访客连线后直达游戏标题与登录提示。

## Readiness C2 Wave 12 深度复测（2026-12-20）

- `play_survey.py --relogin`：`in`（`10` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`20` 房间 / `50` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：`127` 行 / `129` 动词，`2` 项 `needed-escape`、`1` 项 `stuck-reconnect`（`bbs`）及 `1` 项 `connection-closed`（`quit2` 退出别名），`0` 运行期错误。
- `lpc_reach_census.py`：`294` 房间 / `190` 对象 / `0` 死出口（起点 `/d/city/kezhan`）。
- `lpc_warnings.py`：`6470` 编译通过 / `29` 失败，`0` 条警告。
- 结论：clean，无源码改动。
