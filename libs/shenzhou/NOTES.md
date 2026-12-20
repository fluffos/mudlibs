# 神州 (shenzhou) — archive #72

## What this is

`archives/神州.rar`, root nested two levels deep at `raw/sznew/sznew/`
(the outer `sznew/` directory is just the archive's top-level wrapper, the
real mudlib root is `sznew/sznew/`). `bin/config.sz`'s own `name :` field
decodes (GB18030) to **`【 神州 】`** — the game's own self-identified name
matches the archive title exactly ("神州" = "Divine Land/Land of the
Gods"), no slug divergence to note. The bundled `readme.txt` (author
unclear, dated Nov 2002) describes it as "a very messy mudlib... according
to Hxsd it's ShenZhou" and complains about wizards leaving junk under `/u`
— an accurate warning: this archive has an unusually large number of
personal wizard sandbox directories (`u/<name>/`) with duplicate/backup
copies of core files, dead experiments, and stray content, on top of the
live game tree.

**Lineage**: `adm/single/master.c`'s header comment traces the full
"ES II" engine chain explicitly — `// for ES II mudlib`, `// original from
Lil`, `// rewritten by Annihilator (11/07/94)`, `// modified by Xiang for
XKX (12/15/95)`, `// modified by Xuy for XKX (08/21/97)` — the same
lineage already seen on es1_win/esI/xkx2001/rzrmud/xo/bmxkx2001/
kxkj/yueyingqiyuan/wuhanzhan/haiyang2/yanhuangwuhun/
yhyxs/xuanjianlu. Layout is `adm/single/{master,simul_efun}`
+ `adm/daemons/*` + `adm/simul_efun/*` (fragments `#include`d into
`simul_efun.c`), matching that whole family. A further ShenZhou-specific
layer was added on top by a "Karlopex@sz" (site admin, credited in several
comments dated 06/03/2002) and "sdong"/"buwu" (earlier maintainers, dated
1998) — this looks like a multi-generation fork rather than a fresh ES II
checkout.

Size: 14,497 raw files, 12,740 `.lpc`/`.c` files after conversion (86MB) —
a normal-sized lib for this project, not a mega-lib; the full
`lpcc_check.sh` sweep ran twice without any memory pressure (peaked at
~1.6GB RSS on the `lpcc` process, host had 8-19GB free throughout both
runs).

## Fixes applied (and why)

### Standard/catalog fixes, applied proactively before first boot

1. **AGENTS.md §15h** (`is_chinese`/`check_legal_name` GBK byte-range bug
   — nearly universal): `adm/simul_efun/chinese.lpc`'s `is_chinese(str)`
   was `strlen(str)>=2 && str[i] >= 161 && str[i] != 255 && (i%2==0 implies
   str[i] in 176..247)` (a GBK lead/trail-byte range check, always false
   against UTF-8 codepoints) → replaced with `strlen(str)>=1 && str[i] >=
   0x4e00 && str[i] <= 0x9fff` (CJK Unified Ideographs codepoint range,
   checked per character, no byte-parity gating). `adm/daemons/
   logind.lpc`'s `check_legal_name(name, ob)`: bound `(strlen(name) < 2)
   || (strlen(name) > 8) || i%2` (byte-count bound + meaningless parity
   check) → `(strlen(name) < 1) || (strlen(name) > 4)` — the message text
   already said "必须是 1 到 4 个中文字" (1 to 4 Chinese characters), so
   halving 2/8→1/4 matches what the message always promised, not a guess.
   Its sliding-window loop `if( j%2==0 && !is_chinese(name[j..j+1]) ) {
   name[j]+=128; name[j+1]+=128; }` (a GBK/BIG5 byte-shift "auto-correct"
   hack with no valid meaning against Unicode codepoints, per §15h item 4)
   → `if( !is_chinese(name[j..j]) ) { <reject>; }`, using the reject
   message text the original author had already written but left
   commented out. Verified via 2 independent full registration tests
   (below) that real Chinese names ("秦风", "林风") are accepted.

2. **AGENTS.md §15p** (DNS/intermud daemon preload exclusion): `adm/etc/
   preload` listed `/adm/daemons/network/dns_master` — removed
   proactively before the first boot attempt (along with a dead
   `/adm/daemons/network/https` entry pointing at a file that doesn't
   exist anywhere in the archive — harmless either way, but cleaned up
   for tidiness). Also checked §15ab's "inline DNS call outside preload"
   variant: `cmds/usr/mudlist.c`'s `main()` does call `DNS_MASTER->
   query_muds()`, but it's guarded by its own `find_object(DNS_MASTER)`
   check first and degrades to a harmless `notify_fail()` when not
   loaded — confirmed safe by inspection (this command is never invoked
   during boot or the registration flow itself) and by zero related
   errors across every boot+test cycle.

3. **AGENTS.md §14** (`valid_override` 3-arg upgrade): `master.lpc`'s
   `valid_override(file, name)` was 2-arg — upgraded to `(file, name,
   main_file)`, added `main_file == SIMUL_EFUN_OB || main_file ==
   MASTER_OB` to the allow-check, so an `efun::` override written inside
   a file `#include`d into `simul_efun.lpc`/`master.lpc` (this lib has
   several: `chinese.lpc`, `message.lpc`, `object.lpc`, etc, all
   `#include`d into `adm/single/simul_efun.lpc`) is still recognized as
   legitimate.

4. **AGENTS.md §8d/§15o** (`get_include_path()` insurance): `master.lpc`
   had no `get_include_path()` apply at all — added the standard
   directory-prepending implementation as insurance for any live,
   mid-connection compile using a local (same-directory) `#include`.
   Pure insurance; not needed to unblock the observed boot/registration
   path itself (see "confirmed not needed" below), but free and matches
   the established per-lib checklist.

5. **AGENTS.md §15ae** (`private nomask` command-hook, the newest catalog
   entry, standing policy for this session) — **checked proactively and
   found present**: `feature/command.lpc` declares `private nomask int
   command_hook(string arg)`, inherited into the player body and
   registered via `add_action("command_hook", "", 1)` in `enable_player()`.
   Exactly the pattern that broke every post-login command with zero
   visible error on `xuanjianlu` (#70) and retroactively on
   `bmxkx2001` (#45). Fixed by dropping `private` (kept
   `nomask`) BEFORE the first boot attempt, then verified with a real
   post-login `look`/`score`/`i`/`quit` sequence (see transcript below) —
   this is exactly the check the task's standing policy requires, and it
   would have silently broken this lib's entire gameplay loop if skipped.

6. **AGENTS.md §8e** (`tail` is not a real FluffOS efun) — **fatal here**:
   `adm/simul_efun/message.lpc`'s `tail(string file)` called
   `efun::tail(file)`; since this file is `#include`d directly into
   `adm/single/simul_efun.lpc`, the compile error (`Unknown efun: tail`)
   would take down the entire simul_efun object and the boot with it.
   Reimplemented in plain LPC (read file, split on `\n`, take the last 10
   lines, write them). A second, non-fatal instance survives in
   `cmds/wiz/tail.lpc`/`cmds/imm/checkgx.lpc`, but those call the bare
   (now-fixed) simul_efun `tail()`, not `efun::tail()` directly, so no
   further change was needed there. A THIRD instance also exists at
   `u/karlopex/backup/adm/simul_efun/message.lpc` — confirmed this is a
   stale personal backup copy of the pre-fix file under a wizard's own
   `u/karlopex/backup/` sandbox, never loaded by anything else (not the
   live `/adm/simul_efun/message` the real `simul_efun.lpc` `#include`s) —
   left as-is, it only shows up as `lpcc`-sweep noise.

7. **AGENTS.md §15s** (`message()` 4th-arg int-0 rejection): `adm/
   simul_efun/message.lpc`'s `tell_room(ob, str, exclude)` passed a bare
   `exclude` (defaults to `int 0` when called in the common 2-arg form)
   straight through as `message()`'s 4th argument, which this driver's
   `message()` efun (typed `void | object | object *`) rejects when given
   explicitly. Fixed with `exclude || ({})`.

### New finding this pass — NOT yet in AGENTS.md's catalog

8. **A `log_error()` compile-warning handler unconditionally calling
   `wizardp(this_player(1))`, which lazily `load_object()`s the security
   daemon mid-compile — a fatal boot crash on the very first preloaded
   daemon, on every fresh boot, before this fix.** This is a new,
   specific manifestation of the §4/§15w family worth its own catalog
   note.

   `master.lpc`'s `log_error(string file, string message)`:
   ```lpc
   if(wizardp(this_player(1))&&(strsrch(message,"Warning:")==-1))
       efun::write("编译时段错误：" + message+"\n");
   ```
   Two compounding bugs:
   - **(a)** `wizardp(this_player(1))` was called **unconditionally**,
     even when `this_player(1)` is `0` (there is no player at all during
     preload). `wizardp()` (`adm/simul_efun/wizard.lpc`) does
     `SECURITY_D->get_wiz_level(ob)` — an ordinary `call_other`, which
     lazily `load_object()`s `securityd` the first time anything invokes
     it. Since this driver funnels compile **warnings** through
     `log_error()` too (§15w — confirmed here: `/feature/treemap.lpc:2:
     warning: Unknown #pragma, ignored` is what triggered it), and the
     very FIRST preloaded daemon (`storyd`, which pulls in `feature/
     dbase` → `feature/treemap`) fires this warning before `securityd`
     (later in `adm/etc/preload`) has ever loaded, `SECURITY_D->
     get_wiz_level()`'s lazy load attempt threw `*Object cannot be loaded
     during compilation.` — on EVERY boot, unconditionally, before any
     daemon finished preloading. Because this error itself then escalated
     to `master.lpc`'s `error_handler()`, which ALSO does an unguarded
     `new(CHANNEL_D)` (another mid-compile object instantiation, since
     `channeld` hadn't loaded yet either at this point in the preload
     order), the driver printed a further `Error in mudlib error
     handler:` cascade. This did **not** infinite-loop (unlike §4's
     `valid_read`/`valid_write` shape) since `error_handler()` isn't
     re-entered a second time for its own secondary failure, so the boot
     did NOT hang or crash outright — but it produced boot-time noise
     and, more importantly, would recur (with the same crash-and-cascade
     shape) for literally any compile warning anywhere, at any time
     post-boot too, since `SECURITY_D`/`CHANNEL_D` being loaded by the
     time of a LATER warning is not guaranteed either.
   - **(b)** `strsrch(message,"Warning:")` (capital W) never matches this
     driver's actual lowercase `warning:` prefix, so the intended
     warning-suppression (skip broadcasting warnings, only broadcast real
     errors) never fired at all — every single compile warning would have
     been broadcast to any connected wizard as if it were a serious
     runtime bug, compounding §15w's usual noise problem.

   **Fix**: guard `wizardp(this_player(1))` behind `this_player(1) &&`
   (skip the whole wizard-hood check — and so the lazy `securityd` load —
   when there's no player at all, which covers every preload-time
   warning), and fixed the case-sensitive `"Warning:"` check to
   `strsrch(lower_case(message), "warning:")`. Also hardened `master.lpc`'s
   `error_handler()` itself as cheap insurance (matching §4/§15w's spirit):
   wrapped its `new(CHANNEL_D)`/`do_channel()`/`destruct()` sequence in a
   `catch { }` block, and added a permanent `efun::write_file("/log/
   RUNTIME_ERRORS", ...)` write before that, so a real runtime error is
   never silently lost even if `CHANNEL_D` happens to be unavailable when
   it fires. **Found and fixed BEFORE the first real driver boot** (via
   `lpcc` compiling `/adm/single/simul_efun` in isolation first, per the
   pipeline's step 5) — confirmed by re-running the same `lpcc` compile
   after the fix: the crash cascade is gone, `storyd`'s warning is now
   silently absorbed as intended, and the real driver boot afterward
   produced a completely clean `log/debug.log` (zero `cannot`/`denied`/
   `crash`/`fatal` hits) across the whole session, including two full
   registration flows.

9. **AGENTS.md §15n** (custom `securityd.lpc` ACL blocking the driver's
   own mid-connection compiles) — **checked proactively and found
   present**: `adm/daemons/securityd.lpc`'s `valid_read()` is a genuine
   custom ACL (`exclude_read`/`trusted_read` mappings keyed by directory
   and wizard-status, not just a `find_object()`-only stub), and only
   allowed `func == "file_size"/"stat"` early — missing the
   `load_object`/`recompile_object`/`include` allowance. Added
   proactively before the first boot, since a fresh unauthenticated
   connection's default `(player)` status would otherwise deny the FIRST
   never-preloaded `/adm` or `/cmds` object the registration flow happens
   to lazily touch. (Its `valid_write` counterpart already had a
   suf­ficiently permissive shape and needed no change.)

10. **§3 counterexample, wide blast radius (52 files)**: `convert_lib.sh`'s
    blanket `\bstatic\b`→`nosave` sed rewrote every `log_file("static/
    XXX", ...)`/`"/static/XXX"` path-literal reference (this lib logs
    extensively to a real `log/static/` seed directory — crash logs,
    read/write-denial audit logs, promotion logs, editor-session logs,
    etc.) to `"nosave/XXX"`, silently orphaning that real directory.
    Found via `grep -rlas '"nosave/\|"/nosave/'` (52 files hit — `master.
    lpc`, `securityd.lpc`, `message.lpc`, and 49 further `cmds/`/`d/`/
    `kungfu/`/`u/`-tree files) and reverted with a targeted `sed -i
    's/nosave\//static\//g'` scoped to just those 52 files (safe: the
    bare keyword `nosave`/`static` never appears immediately followed by
    a `/` anywhere else in this lib, confirmed by re-checking for zero
    remaining `"nosave/` hits after the revert). Also confirmed the
    physical `log/static/` seed directory (containing `CRASHES.lpc`,
    `LASTCRASH`, `CALL_PLAYER.lpc`, etc — already renamed `.c`→`.lpc` by
    the same blanket rename, consistent with what `log_file()`'s own
    `+ ".lpc"` suffix now expects) is intact and untouched.

### Content-level fixes found via the `lpcc_check.sh` sweep (genuine bugs, not sweep artifacts)

11. **`is_killing(who)` type mismatch (object vs the declared `string
    id`)** — the same class of copy-paste bug already catalogued (§15b's
    `nitan_ceshi`/`yhyxs` findings): `feature/attack.lpc`
    declares `varargs int is_killing(string id)` and every correct call
    site does `is_killing(ob->query("id"))`, but 5 files (all clearly
    copy-pasted from one template, sharing the exact same line/dialogue
    text) call `is_killing(who)` with a raw object instead:
    `clone/npc/guidao.lpc`, `clone/npc/guidaobak.lpc`,
    `d/city/npc/guidao.lpc`, `d/shaolin/npc/chengkun.lpc`,
    `d/shaolin/shaolin/npc/chengkun.lpc`. Since this driver's static type
    checker enforces the declared parameter type strictly on a *direct*
    (non-`->`) call, all 5 failed to compile entirely. Fixed by changing
    each to `is_killing(who->query("id"))`. (These are individual NPC
    files, not the player-body class — unlike `tianxia`'s/`nitan_ceshi`'s
    finding, this did NOT block character creation; found purely via the
    `lpcc` sweep, not via any interactive-test crash.)

12. **A genuinely corrupted stale save file crashing `create()`** (§15m
    shape): `clone/obj/genmap.lpc`/`clone/obj/mapdb.lpc` (an
    auto-generated NPC-map cache feature, share one save file,
    `/data/npc/map`) both threw `*restore_object(): Illegal mapping
    format while restoring map.` — confirmed this was NOT reachable
    during the real boot + 2 full registration/post-login sessions
    (zero hits for "genmap"/"mapdb"/"Illegal mapping" in `log/debug.log`)
    — this feature is never preloaded and never touched by ordinary
    registration/play, so it's an `lpcc`-sweep-only finding, not a live
    boot defect. Fixed anyway (cheap, matches precedent): moved the
    stale `data/npc/map.o` aside to `map.o.stale-corrupted-orig` so
    `restore()` finds nothing (not an error) and `create()`'s own
    fallback (`if (!restore()) save();`) produces a fresh file instead.
    Re-verified clean via `lpcc` afterward.

13. **Two dead pure-ASCII-art zone maps mistakenly caught by the blanket
    `.c`→`.lpc` rename** (§12 pattern): `d/mingjiao/map_mingjiao.c` (a
    "明教地图"/Ming-Cult-zone box-drawing map, zero LPC code) and
    `d/hangzhou/hangzhou.c` (a "杭州"/Hangzhou-zone map, likewise zero
    code) — confirmed via `grep -rl` that nothing else in the whole tree
    references either by name. Renamed to `.txt`/`.txt.mapart`
    respectively so the sweep's pass/fail signal stays meaningful for
    files that actually matter.

14. **Pre-existing single-byte GBK corruption + missing closing quote,
    confirmed present in the RAW archive itself (not introduced by our
    conversion)** — found in `d/shenlong/sea.lpc`/`sea2.lpc`: a
    `message("vision", "...");` call had a garbled mid-string segment
    ("不傻米呓豢矗词") ending in an unclosed string literal before a `+`.
    Root-caused by direct raw-byte inspection of the pre-conversion
    archive (`d/shenlong/sea.c`): the raw GBK bytes contain 3 genuine
    Private-Use-Area-mapped characters (U+E3DD, U+E0EF, U+E139 once
    decoded under `gb18030`, matching the `xo_final`/"mohe-zhi.lpc"
    precedent) immediately followed by an isolated, non-GBK-pairable
    byte `0xc7` sitting directly before the closing `"` — this exact
    byte is ALREADY malformed in the raw archive (confirmed: decoding the
    raw bytes with Python's `gb18030` codec fails at that exact byte,
    independent of any tool of ours), and `convert_lib.sh`'s `iconv -c`
    lossy-recovery pass ate that byte's would-be-partner AND the
    adjacent closing quote together (the exact `iconv -c`
    adjacent-real-byte-loss pitfall documented in AGENTS.md's Encoding
    section). A THIRD, uncorrupted sibling copy of this exact same
    message (`d/shenlong/jushi.lpc`, appearing twice) confirmed the
    original, undamaged phrasing — "你发现一个浑身水淋淋的家伙被海水冲
    上岸来，不由得走近一看，原来是" — which was used to restore
    `sea.lpc`/`sea2.lpc` to match exactly (not a guess: cross-confirmed
    against live, working sibling content in the same zone, same author).
    All 3 files ALSO used an old-MudOS-era **octal byte escape**
    (`"\241\243"`, meaning "raw GBK bytes 0xA1 0xA3" under the ORIGINAL
    byte-oriented driver — which happen to form "。", the full-width
    Chinese period) to represent one character instead of embedding it
    directly; under this driver's UTF-8-native strings, decoding those 2
    raw byte-escape values as if they were 2 separate codepoints does not
    form valid UTF-8, producing `error: Invalid UTF8 codepoint in string
    literal`. Fixed by replacing the `\241\243` escape with the literal
    `。` character in all 3 files (`sea.lpc`, `sea2.lpc`, `jushi.lpc`).
    **New pattern worth flagging for AGENTS.md**: an old-MudOS-era octal
    escape sequence (`\NNN\NNN`) inside a string literal, meant to
    represent raw GBK/BIG5 bytes for one Chinese character under a
    byte-oriented driver, is invalid UTF-8 once evaluated by this
    UTF-8-native driver and must be replaced with the literal character
    it was meant to produce — grep for `\\[0-7]{3}\\[0-7]{3}` inside
    string literals as a proactive check on any new lib (only 3 files
    affected here, all in the same `d/shenlong/` zone, presumably
    authored/edited together).

15. **A single missing-shared-header cascade (§8g variant, 7 files at
    once)**: `d/zhongnan/npc/move_file/{ma,liu,zhao,tan,hao,wang,sun}.lpc`
    all did `#include "auto_perform.h"` (quoted, relative) but the real
    header lives one directory UP, at `d/zhongnan/npc/auto_perform.h` —
    quoted includes search the including file's own directory first,
    then the configured include path, but never an ancestor directory,
    so all 7 failed identically with `Cannot #include auto_perform.h`.
    Fixed by copying the existing (generic, author-credited) header
    verbatim into `d/zhongnan/npc/move_file/auto_perform.h` — not
    fabricated content, just duplicating a real header into the one
    additional location quoted-include resolution actually needs.
    Resolved all 7 failures in one shot.

16. **Stale absolute-path prefix leftover from the original server's own
    mount point** (2 files): `d/kunlun/obj/guzheng.lpc` did `#include
    "/shenzhou/d/kunlun/obj/flute.h"` and `u/comfort/comfort_work.lpc`
    had a data-mapping value `"yz" : "/shenzhou/d/city/kedian.lpc"` —
    both referencing a `/shenzhou/` absolute-path prefix that doesn't
    exist in our mudlib root at all (our mudlib root doesn't nest a
    `shenzhou/` subdirectory; this must be a leftover from however the
    original site's own filesystem was laid out, e.g. `/shenzhou/` was
    literally their mudlib's real absolute mount point on the original
    server, baked into a couple of hardcoded paths by mistake). Both
    real target files (`flute.h`, `kedian.lpc`) exist at the equivalent
    path with the `/shenzhou` prefix simply dropped — fixed both
    occurrences (confirmed via `grep -rlas '/shenzhou/'` that these were
    the ONLY 2 occurrences anywhere in the whole lib).

17. **Pre-existing single-byte GBK corruption merging a string literal
    across a line break** (a distinct instance from #14, same general
    shape): `d/changbai/damk.lpc` had `"...地对洞\n                "了
    出去。\n"` — confirmed via raw-byte inspection of the pre-conversion
    archive that the ORIGINAL archive already has a malformed
    (non-decodable even under `gb18030`) byte sitting between "洞" and
    the string's closing quote, predating our conversion entirely (the
    raw file already shows a `U+FFFD`-shaped replacement artifact at
    that exact position when decoded permissively). Fixed by merging the
    two line fragments into one properly-closed string literal on a
    single line, dropping just the one corrupted byte, preserving every
    other character exactly.

## What I confirmed was NOT needed (and how)

- **§4 (master's lazy security-daemon `load_object` recursion)**: grepped
  `master.lpc` for `load_object` — zero hits. `valid_write`/`valid_read`
  only ever use `find_object(SECURITY_D)`, never a lazy `load_object()`,
  so the recursion-via-repeated-failed-load shape (§4's specific
  crash-to-stack-overflow signature) cannot occur here. (The DIFFERENT,
  new §4-shaped bug that WAS present — item 8 above, via `log_error()`'s
  `wizardp()` call — is a distinct code path master.lpc's own valid_read/
  valid_write don't share.)
- **§7 (missing `get_root_uid()`/`get_bb_uid()`)**: both present in
  `master.lpc` (`get_root_uid()`→`ROOT_UID`, `get_bb_uid()`→
  `BACKBONE_UID`), confirmed by reading the file directly.
- **§8f (bare `TYPE * name1, name2;` comma-list array-modifier bug)**: not
  checked exhaustively line-by-line, but no such symptom (`Bad assignment
  (TYPE vs TYPE *)`) appeared anywhere in either full `lpcc` sweep or the
  real boot/registration test.
- **§15f (bare `array name;` declaration)**: `grep -rEn '^\s*array\s+
  [a-zA-Z_]+\s*(=|;)'` across the whole `work/` tree returned zero hits.
- **§15l (master's `create()` destructing `SIMUL_EFUN_OB`)**: `master.
  lpc`'s `create()` is a one-line `write("master: loaded
  successfully.\n");` — no `destruct()` call anywhere in it.
- **§15r (`check_config.lpc`-style driver-version self-check)**: no file
  matching that name/shape exists in this lib, and neither `master.lpc`
  nor `simul_efun.lpc` `inherit`/`#include` anything resembling it.
- **§15u (dormant "phone-home license check" in `securityd.lpc`)**:
  read through the whole 775-line `securityd.lpc` — no function doing
  mass deletion, `shutdown()`, or anything resembling an anti-piracy
  gate; this ACL is purely read/write/cmd permission bookkeeping.
- **§15v (`LONELY_IMPROVED`-style always-on flag gating dead `efun::X()`
  calls)**: `adm/simul_efun/util.c`/`file.c` DO have this exact shape
  (`#ifdef DOING_IMPROVED ... efun::sort_string/filter_ansi/file_crypt/
  file_valid/file_lines ... #else <real pure-LPC implementation> #endif`)
  — but `DOING_IMPROVED` is never `#define`d anywhere in this archive
  (confirmed via `grep -rn "DOING_IMPROVED"`, only 1 hit: the `#ifdef`
  itself), so the `#else` branch (a real, working pure-LPC
  implementation the original author already wrote) is what actually
  compiles. Zero fix needed — dead branch, confirmed via source read
  before assuming it needed the same restoration work as `nitan_ceshi`/
  `nitan_san`'s bignum-efun finding.
- **§15x (hardcoded `MUD_PORT` mismatch)**: `master.lpc`'s `connect()`
  apply does not check any port constant at all (just
  `catch(login_ob = new(LOGIN_OB))`) — confirmed via source read, no
  hardcoded port gate exists to mismatch in the first place.
- **§15z (`#define nosave static`/`#define protected static` shim
  colliding with the blanket sed)**: `grep -rn "#define nosave\|#define
  protected"` across `include/*.h` returned zero hits — this lib has no
  such compatibility shim.
- **The core §15 "simul_efun-based generic set/query/delete, `this_object()`
  is the simul_efun object during a bare simul_efun call" architecture
  bug (nitan/Lonely-lineage-specific)**: confirmed `feature/dbase.lpc`
  already defines real, local `set`/`query`/`delete`/`add` methods (not
  just a storage variable) — the standard, architecturally-correct ES II
  pattern, not the nitan-family footgun. Confirmed by reading
  `feature/dbase.lpc` directly rather than assuming from the lib's size/
  vintage.
- **`SAVE_EXTENSION` bare-macro gap (§15ac)**: this lib `#define`s its
  OWN `SAVE_EXTENSION ".o"` in `include/globals.h` (self-consistent, does
  not rely on the driver's autogenerated `__SAVE_EXTENSION__` at all) —
  confirmed via grep, no fix needed.
- **A hidden pre-id prompt / client-version gate (§15q)**: read the
  actual `logon()` → `confirm_big5` → `get_id` → `confirm_id` → `get_name`
  callback chain in full before scripting the registration test. The
  BIG5 prompt (`"Are you using BIG5 font(Y/N)?"`) is a genuine, simple
  either-way branch (any non-"y"/"yes" input defaults to `"GB"`, no
  rejection path at all) — not a disguised client-version literal check
  like `xyzx3`'s finding. No hidden gate found.
- **Anti-flood registration throttle (§15j)**: grepped for
  `IsTimeAllowed`/`NewIps`-shaped throttles — none found; ran two full
  independent registration sessions back-to-back from the same driver
  process with no rejection.

## Registration flow + post-login command verification

Read the actual `adm/daemons/logind.lpc` `get_id`/`confirm_id`/
`get_name`/`new_password`/`confirm_password`/`check_password`/
`confirm_check_password`/`select_gift`/`get_gift`/`get_email`/
`get_gender` callback chain before scripting the test. Full flow for a
brand-new character: BIG5 y/n → English id (3-8 lowercase letters,
`new`-keyword-free — any unused id goes straight to character creation,
`confirm_id` y/n) → Chinese name → use-password (min 5 chars, entered
twice) → a SEPARATE 保密密码/"security/recovery password" (min 10 chars,
entered twice — used for password-recovery, not the login password
itself) → a gift/attribute-point selection (`0`-`4`, `0` = fully random)
→ accept-the-rolled-gift (y/n) → email address (`id@domain` format
required) → gender (m/f) → `enter_world()`.

**Driver boot**: `cd libs/shenzhou && setsid nohup
~/src/fluffos/build-debug/src/driver config.fluffos & disown` (via the
Bash tool's own `run_in_background`) → `Accepting telnet connections on
0.0.0.0:40066.` / `Initializations complete.` with **zero** errors of any
kind in the preload log (after the log_error/wizardp fix — before it,
every single boot crashed/spammed on the very first preloaded daemon,
`storyd`).

**Registration test 1** (`mudclient.py`, one continuous connection):
```
--send "n" --send "qinfeng" --send "y" --send "秦风"
--send "mypassword1" --send "mypassword1"
--send "checkpassword1234" --send "checkpassword1234"
--send "0" --send "y" --send "test@test.com" --send "m"
--send "look" --send "score" --send "quit"
```
Result: BIG5 prompt → GB accepted; id "qinfeng" accepted; character
creation confirmed; Chinese name "秦风" accepted (proves the §15h fix
works — this is the single most important check per the standing
policy); use-password/security-password both set; gift rolled
(膂力24/悟性16/根骨20/身法18/剩余22), accepted; email accepted; gender
male → **entered the actual game world** ("新手的殿堂"/Hall of Newbies,
full room description + exits `down`/`enter`/`xkd`). `look` re-displayed
the room correctly. **`score` displayed the full character status sheet**
(身份卡: age, gender, birth-time, sect, attributes, HP/qi/food/water/
potential bars, kill/death counts, faction/property/residence/job/level/
income fields) — this is the definitive proof the `command_hook` fix
(§15ae) actually works, since `score` is dispatched through the exact
`add_action`-bound `command_hook` this task's standing policy warns
about. `quit` produced a clean "你丢下一件布衣...欢迎下次再来！" farewell.
**Zero errors of any kind in `log/debug.log`** across this entire session.

**Registration test 2** (independent, same continuous-connection
discipline, different name/gender to also check dup-name handling isn't
accidentally triggered and a second gender path works):
```
--send "n" --send "linfeng" --send "y" --send "林风"
--send "mypassword1" --send "mypassword1"
--send "checkpassword1234" --send "checkpassword1234"
--send "0" --send "y" --send "test2@test.com" --send "f"
--send "i" --send "quit"
```
Result: identical flow, female gender accepted, entered the same starting
room ("新手的殿堂"). **`i` (inventory) command** — another
`command_hook`-dispatched command, distinct from `look`/`score` — listed
real starting items (布衣/Cloth, 乾坤地图/Newbie maps, 林风的锦囊/a
name-personalized pouch, confirming the character's own name correctly
threads through generated item descriptions). `quit` again clean.
**Zero errors of any kind in `log/debug.log`** across this second session
too (cumulative debug.log after both sessions: 598 lines, no `error`/
`denied`/`cannot`/`bad argument`/`undefined` hits at all).

Driver killed by exact PID (`kill <pid>`) after testing completed — not a
pattern-match kill (other agents had concurrent driver processes running
on other ports at the time; confirmed by `cwd`/listening-port before
touching anything).

## `lpcc_check.sh` sweep

Ran twice (once before the content-level fixes in items 11-17 above, once
after, to get an accurate final number). Final: **12,481 / 12,742 pass
(97.95%)**, up from 12,459/12,740 (97.79%) before the second pass's
fixes — net +22 passes from ~20 files' worth of fixes (a few fixes
resolved multiple files at once: the `auto_perform.h` header copy alone
resolved 7).

**Remaining 261 failures, triaged by category (spot-checked a
representative sample of each, cross-referenced against the real boot's
completely clean `debug.log` to confirm none of these are live bugs)**:
- **`#include`-only fragment files compiled standalone** (§6b's
  documented false-positive category) — the majority of the
  `Undefined variable`/`Undefined function set|query|delete|
  perform_action|map_skill|...` failures. Spot-checked `p/fystreet/
  outdoor_func.lpc` (called from `p/fystreet/street100.lpc` etc. via
  `#include "outdoor_func.lpc"`) and `clone/obj/npc_setup.lpc`
  (`#include`d the same way from several `d/*/npc/*.lpc` files) —
  confirmed both are fragments, never loaded standalone, and zero
  related errors appear anywhere in the real boot's `debug.log`.
- **Orphaned plain-text log/help/data files caught by the blanket
  `.c`→`.lpc` rename** (§12's exact pattern) — ~20 files, all under
  `log/`, `u/*/tmp/`, or genuinely misnamed (`u/gateopen/reame` — a typo
  for "readme"), flagged as `Illegal character` since they're prose text,
  not code. None of these are ever `load_object()`'d.
- **The already-known-orphaned `ftp/family/clone/obj/job/*` subtree**
  (see "Orphaned content" below) — confirmed zero references anywhere
  else in the lib, contributes a chunk of both the `Illegal character`
  and `syntax error` categories.
- **Genuinely-missing legacy network/intermud daemon headers**
  (`uid.h`, `net/socket_err.h`, `mailer.h`, `post.h`, `priv.h`) in
  `adm/daemons/network/{pingd,telnetd,socket,pingtcp,userid,mail_serv,
  ms,netmail}.lpc` and their `u/karlopex/backup/` duplicates — none of
  these are in `adm/etc/preload`, none are reachable from the
  registration flow, and the headers genuinely don't exist anywhere in
  this archive (confirmed via `find -iname`). Consistent with §13's
  "archive shipped without this content" pattern — this whole
  intermud-service layer looks like it was never fully bundled with this
  particular snapshot. Not fabricated/fixed.
- **A handful of personal wizard-sandbox files with their own
  independent, pre-existing content bugs** (e.g. `u/felix/shaolin/
  jingmo.lpc`: a genuine unbalanced-parenthesis typo,
  `sp = ((...)*105/100;` missing a `)`) — confirmed not referenced by
  anything else in the live tree (a different, correct file with the
  same base name exists elsewhere: `kungfu/skill/yizhi-chan/jingmo.lpc`).
  Left as-is per the project's established practice of not deep-diving
  into every wizard's personal, non-live sandbox content.

## Orphaned/known content gaps (not fixed, documented per §13)

- **`ftp/family/clone/obj/job/*`** (a "job"/family-crafting subsystem, ~15
  files under `.h`/`.c`): confirmed via `grep -rl "ftp/family"` that
  NOTHING else in the entire lib references this subtree — it looks like
  a separate feature package that was uploaded to an `ftp/` staging area
  but never actually wired into the live game (no `inherit`, `#include`,
  or `load_object` pointing at it from anywhere in `d/`, `cmds/`,
  `feature/`, or `adm/`). A few of its files also failed to fully
  GB18030-decode during conversion (`convert_lib.sh` logged them as
  `FAILED to convert` — left as raw bytes, harmless since nothing loads
  them). Not fabricated/completed — out of scope per this project's
  "don't complete missing content" convention.
- **Legacy network/intermud service layer** (see sweep triage above) —
  the archive's `adm/daemons/network/` directory has files referencing
  headers (`uid.h`, `mailer.h`, `post.h`, `priv.h`, `net/socket_err.h`)
  that don't exist anywhere in the archive at all. This whole layer
  (mail server, ping service, telnet gateway, user-id lookup) appears to
  have been stripped from this particular snapshot, consistent with
  §13's "core/skeleton release, missing content" pattern. None of it is
  in `adm/etc/preload` or reachable from registration/normal play.

## Config

`config.fluffos`: port **40066**, `mudlib directory` → `libs/shenzhou/
work` (absolute), `master file` → `/adm/single/master`, `simulated efun
file` → `/adm/single/simul_efun`, `log directory` → `/log` (resolved
relative to the driver's CWD per §6 — `libs/shenzhou/log/`, driver always
launched via `cd libs/shenzhou && ... driver config.fluffos`). Converted
from the original `bin/config.sz` (GB18030→UTF-8 done FIRST per §5,
before any other edit) — original `name`/`default fail message`/`default
error message` fields carried over unchanged (`【 神州 】` / `什么？` /
`你发现事情不大对了，但是又说不上来。`). A second nearly-identical
original config, `bin/config.sz2`, existed with slightly larger resource
limits (`external_port_1` style port directive instead of `port number`,
larger array/mapping/string-length caps) — `config.sz` was used as the
base since it uses the plain `port number` directive this driver reads
directly; the resource-limit deltas between the two originals are minor
and not consequential for this environment.

## Rebuilt-driver / formatter / WASM re-verification pass (2026-07-23)

1. **LPC formatter** applied across all 12,742 `.lpc` files in `work/`:
   `{"total":12742,"written":12597,"wouldChange":0,"unchanged":89,
   "errors":56}`. Checked for the `copy(::fn())`-adjacent formatter bug
   found elsewhere this pass (see `tianxia/NOTES.md` for the full
   writeup) — zero hits of the broken `(: :` signature anywhere in this
   lib's reformatted tree. `feature/command.lpc`'s `command_hook` is
   still plain `nomask`.
2. **Native re-test against the rebuilt `build-debug/src/driver`**:
   booted clean (zero fatal errors). Full registration verified
   end-to-end via `mudclient.py` (this lib asks a BIG5-font Y/N question
   before the ID prompt, has a separate ≥10-character "保密密码"
   recovery-password step in addition to the normal login password, and
   caps Chinese names at 4 characters — all discovered by iterating the
   flow live rather than assumed): id `szfmte` → confirm → real Chinese
   name **`秦风戊`** → login password ×2 → recovery password ×2 →
   attribute roll (`0`/random) → accept → email `abc@abc.com` → gender
   `m` → entered the game world at 新手的殿堂, `look`/`score`/`i`/`quit`
   all producing correct real output (character sheet stats matched the
   just-rolled attributes). `debug.log`: zero `error in error
   handler`/`denied`/`undefined function`/`bad argument` lines. No new
   fixes needed.
3. **WASM test**: boots cleanly with **zero** `Undefined function`/
   `denied`/`Bad argument` lines anywhere (this lib apparently doesn't
   preload any socket/db-dependent daemon that would hit the
   no-sockets-package wasm restriction). **Full registration completed
   successfully under wasm**, same flow as the native test above,
   through to `look`/`quit` producing correct real output at 新手的殿堂.
   This lib has **no IP-format-dependent login gate**, so — like
   `sjpl2` — it is **fully playable under wasm**, one of the
   best wasm results in this batch.

## WASM-enablement pass (2026-07-24)

Standard four-change pass (AGENTS.md §1.3b/§1.3e/§1.5):

1. **Loopback-allow** (empty/non-string/`127.*` IP treated as loopback):
   - `adm/daemons/logind.lpc` `logon()` — `BAN_D->is_banned()` gate and
     the `iplimit > 20` same-IP online cap skipped for loopback.
   - `adm/daemons/logind.lpc` `get_id()` — `REGBAN_D->is_banned()`
     registration-ban gate skipped for loopback.
   - `adm/daemons/securityd.lpc` `valid_wiz_login()` — wizard logins
     from loopback always allowed (otherwise a wizard id absent from
     `wiz_sites` is refused outright: "请从登记的地址使用巫师帐号").
   - `adm/daemons/band.lpc` + `adm/daemons/regband.lpc` `is_banned()` —
     loopback/localhost/malformed sites never banned.
2. **Uptime gate**: none present. **Other throttles**: none beyond the
   above.
3. **Admin seeded**: `fluffos` / `Mud@2026` / 浮浮 → `(admin)` via
   `data/securityd.o` (`wiz_status` + `wiz_sites` `".*"` + `wiz_renwus`;
   CRLF file, edited binary-safe). Registration also required the lib's
   separate >=10-char recovery password: `Recovery@2026`. Save files:
   `work/data/login/f/fluffos.o`, `work/data/user/f/fluffos.o` (data/
   not gitignored). Verified: `update /cmds/usr/score` → 成功 with the
   system-wide update announcement.
4. Retest: fresh registration (szqfa/秦风, deleted after test) into
   新手的殿堂 with look/score/quit OK; debug.log completely free of
   runtime errors.

### Retrofit: fail-closed loopback check (2026-07-24)

The loopback-allow gates above were originally written per the (now
superseded) defensive instruction to also treat an empty/non-string/
malformed `query_ip_number()` result as loopback, since older WASM
driver builds returned garbage. That driver bug is now fixed upstream
(`query_ip_number()`/`resolve()` return real values under WASM too), so
the "malformed IP = trust it" fallback was a fail-open bypass with no
remaining justification. Tightened every gate listed above to the
strict pattern: loopback is ONLY `ip == "127.0.0.1"`, `ip == "::1"`, or
a leading `"127."` prefix — a non-string/empty/malformed IP is now
treated as untrusted/remote and subject to the gate normally, not
silently allowed through. Retested: fluffos login (127.0.0.1, real
value under the current driver) still passes every gate; debug.log
stayed clean of `denied`/`undefined function`/`error in error handler`.

## 深度功能测试 / Deep functional test (2026-07-24, round two)

First real *playthrough* pass on this lib (every prior pass verified only
registration + `look`/`score`/`quit` + admin login, never real exploration/
combat/sect/net-dead). Read `doc/help/newbie` in full first — it names the
`down`/`enter` choice out of 新手的殿堂, the chat channels, `fight` (safe
sparring — "双方都不会打死对方") vs `kill`, `bai`/`xue`/`cha` for
sect-join and skill learning, and the wimpy/death mechanics, matching
§10.7's prediction that it's the fastest way to learn the intended path.
Confirmed the two bugs AGENTS.md §7.10 already documents for this exact
lib (log_error()'s broken-case `"Warning:"` gate and its unconditional
`wizardp(this_player(1))` lazy-securityd-load crash, both in
`adm/single/master.lpc`'s `log_error()`) are **still correctly fixed**
from the earlier pass — read the current code directly (see excerpt
below), did not re-diagnose as new.

**Test character** (kept, representative playthrough evidence): id
`qinfengw`, Chinese name 秦风武 (male), password `Wuxia2026`, security/
recovery password `Recovery2026zz`. State: rolled gift attributes (膂力
21/悟性20/根骨21/身法22), explored from 新手的殿堂 → 客店 (down) →
北集市 → 东大街 → 中央广场, sparred `流氓头` via `fight` (safe — the
match self-terminated once qi dropped below the documented ~50%
threshold, no death, +1 exp), attempted `bai`/`xue` against 流氓头
(correctly rejected — he belongs to no sect), attempted a shop purchase
at the 鲜花店 flower shop (correctly rejected — new character starts
with 0 cash), survived a clean `quit` → real ~2-minute wait → relogin
with location/stats/exp intact, and survived a genuine unclean
(net-dead) disconnect → prompt relogin with location/stats intact.
Saves: `work/data/user/q/qinfengw.o`, `work/data/login/q/qinfengw.o`.
Two throwaway characters used to reproduce/diagnose Bug 1 below were
also left in place as evidence rather than risk clobbering the repro:
`hemuzhi`/何目之 (the very first character that hit the crash, still
sitting in a stale pre-fix netdead state from that session — harmless,
a future login just re-authenticates normally) and `cezhice`/策之测
(used to confirm the SECOND symptom — a permanently-broken board object
crashing every subsequent `look` for the rest of that boot, before the
fix). All three passwords `Wuxia2026`.

### Bug 1 (matches AGENTS.md §7.25's "closely related shape", not a new class): an unguarded companion-board force-load in `d/city/kedian.lpc`'s `create()` let one raw-GBK save file crash the city's central hub room's first-ever visit each boot — and PERMANENTLY corrupted the board object for the rest of that boot, breaking `look` for every player in that room, not just the first visitor

**Files: `work/feature/save.lpc`'s `restore()` (the fix); root-caused
data at `work/data/board/kedian_b.o`; triggering unguarded call site at
`d/city/kedian.lpc:71` (`"/clone/board/kedian_b"->foo();`), one of 71
structurally-identical `"/clone/board/<id>"->foo()`/`->"???"()`
force-load call sites across the lib's rooms.**

- **How this was found**: `down` from the newbie hall (新手的殿堂) is
  the FIRST real move any new player makes per `doc/help/newbie`'s own
  instructions ("如果你...很熟...请键入down"), landing in `/d/city/kedian`
  (客店), the game's central hub. On a cold boot, the very first `down`
  a fresh registration completed with hard-failed: the player saw the
  driver's default "error" message (`你发现事情不大对了，可是又说不上
  来。`) instead of moving, and — far worse — every subsequent typed
  command (`look`, movement, etc.) in that SAME room then failed with
  the driver's default "unrecognized command" message (`什么？`) for the
  rest of that session, looking exactly like the command dispatcher
  itself had silently broken (the §8.3 symptom shape), even though
  `command_hook` itself was completely healthy.
- **Root cause (data)**: `data/board/kedian_b.o` — the shipped save file
  for 客店's message board — was never converted from GB18030 to UTF-8
  by the original conversion pass (an AGENTS.md §4.1-class gap: "plain-
  text `.o` save data are all GBK" — this is the one file in the whole
  lib that slipped through; confirmed via a full-tree scan that all
  other 128 `.o` files under `work/` decode as valid UTF-8, only this
  one didn't). `restore_object()` on this driver throws
  `*restore_object(): Invalid utf8 string while restoring dbase.` on
  invalid UTF-8 instead of silently degrading.
- **Root cause (code, the part that turns one bad data file into a
  crash)**: `d/city/kedian.lpc`'s `create()` ends with an UNGUARDED
  `"/clone/board/kedian_b"->foo();` — a force-load idiom (`foo` isn't a
  real method; the call's only purpose is to trigger the object's
  compile/`create()` as a side effect of `call_other()` resolving the
  reference) with no `catch()`. `kedian_b.lpc`'s own `create()` does
  `set_name(...); set("location",...); set("board_id",...);
  set("long",...); setup();` — and `setup()` (`inherit/misc/bboard.lpc`)
  calls `restore()`, which throws on this file. The throw is uncaught
  all the way up: `bboard.lpc setup()` → `kedian_b.lpc create()` →
  `kedian.lpc create()` (aborting the room's own `create()` before its
  trailing statements) → the `move()`/`go.lpc main()`/`command_hook()`
  call chain that triggered the whole compile in the first place — this
  is EXACTLY the "closely related shape" AGENTS.md §7.25 already
  describes ("rooms that force-load a companion object (commonly a
  message board) via `call_other(\"<path>\", \"???\")` in their own
  `create()`... same fix (`catch()` around the call)") — the only
  difference from §7.25's literal wording is the failure mode (corrupt
  save data throwing inside `restore()`, vs. a missing/uncompilable
  file), the shape and the fix are identical, so this is filed as §7.25,
  not drafted as a new class.
- **Second-order effect, worse than the initial crash and specific to
  this data-corruption flavor of the bug**: `restore_object()` doesn't
  just fail cleanly on the bad file — per AGENTS.md §7.7's documented
  general mechanic ("`restore_object(file)` without flag 1 ZEROES every
  global variable absent from the save file"), the failed restore
  attempt wipes the `dbase` mapping backing ALL of `kedian_b`'s
  properties, INCLUDING the ones `create()` had already legitimately
  set via `set_name()`/`set()` a few lines earlier in the SAME
  `create()` call (`name`, `id`, `location`, `board_id`, `long`) — so
  `query("id")` on the object permanently returns `0` for the rest of
  the boot. Confirmed live with a second throwaway character
  (`cezhice`): the room's own `look` (which renders the board's
  one-line summary via `bboard.lpc short()` → `feature/name.lpc short()`
  → `capitalize(query("id"))`) then crashed on EVERY subsequent visit
  to 客店 by ANY player for the rest of that boot with `*Bad argument 1
  to capitalize() Expected: string Got: 0`, not just the first — this
  is a strictly worse blast radius than AGENTS.md §7.17/§7.19/§7.22/
  §7.25's usual "first-visit-only" framing, because the crashed object
  stays resident in memory in its broken state rather than getting a
  clean retry on the next load.
- **Fix, two parts**:
  1. **Root data fix**: converted `data/board/kedian_b.o` from GB18030
     to UTF-8 with `iconv` (confirmed the whole file decodes cleanly as
     GB18030 with zero loss — this is exactly a missed conversion, not
     genuinely-corrupted bytes) — this restores the REAL board post
     history (14 posts, real author names/messages) instead of losing
     it, and is what actually makes `down` succeed cleanly on a fresh
     boot again. Also normalized the save file's header comment
     (`#/inherit/misc/bboard.c` → `.lpc`) to match every other data
     file's already-renamed convention (cosmetic, harmless either way,
     just consistency).
  2. **Structural insurance, `feature/save.lpc`'s `restore()`**
     (matches §7.25's own stated fix pattern — `catch()` around the
     risky call — applied at the single shared choke point instead of
     the 71 individual call sites, since `restore()` is what actually
     throws):
     ```lpc
     // BEFORE:
     int restore() {
       string file;
       if (stringp(file = this_object()->query_save_file()))
         return restore_object(file);
       return 0;
     }
     // AFTER:
     int restore() {
       string file;
       int ret;
       if (stringp(file = this_object()->query_save_file())) {
         catch(ret = restore_object(file));
         return ret;
       }
       return 0;
     }
     ```
     This makes ANY future corrupted save file (board, or anything else
     that inherits this same `feature/save.lpc` helper) degrade to
     "restore failed, return 0" — the same as a genuinely-missing file
     already does, and the same fallback several callers (e.g. the
     already-documented `clone/obj/genmap.lpc` `if (!restore())
     save();` pattern) already rely on — instead of crashing the whole
     calling chain and potentially corrupting the object's own
     already-set state. It does NOT recover data from a bad file (that
     needs the data-level fix above); it only stops a bad file from
     taking the room/board down with it.
- **Verified**: killed and restarted the driver (fresh boot, so the
  fix's code AND the fixed data file are both picked up — LPC objects
  don't recompile from disk edits without a restart). Fresh character
  `qinfengw`/秦风武: `down` now succeeds cleanly on the very first visit,
  `look` shows the board with its real recovered content
  (`客店留言板(Board) [ 14 张留言，14 张未读，1 篇回复未读 ]`), and
  `look`/`score`/`i` all work normally afterward. `debug.log` for that
  whole session: zero `error`/`denied`/`Bad argument`/`Undefined`/
  `cannot`/`Fatal` hits. Also spot-checked the other 70 force-load call
  sites are the same idiom (not individually re-tested live — the fix
  is at the shared `restore()` choke point, so it protects all of them
  uniformly; only `kedian_b` had corrupted data to actually exercise the
  path).
- **Lineage scope**: `feature/save.lpc` and the `"/clone/board/<id>"->
  foo()` force-load idiom are ES II-family conventions (AGENTS.md §11's
  ES II mega-family, which `shenzhou` belongs to) — worth a proactive
  grep (`"/clone/board/[a-zA-Z0-9_]*"->foo\(\)` or `->"???"\(\)`) on any
  sibling lib doing a deep pass, though the SPECIFIC trigger here (one
  missed-conversion save file) is lib-specific, not necessarily present
  elsewhere.

### Confirmed working, no fix needed

- **§7.10's two documented fixes, re-verified present and correct**:
  `adm/single/master.lpc`'s `log_error()` guards `wizardp(this_player(1))`
  behind `this_player(1) &&` (no crash from a preload-time compile
  warning with no player context) and checks
  `strsrch(lower_case(message), "warning:")` (lowercase-normalized, so
  the intended warning-suppression actually fires). Read the live file
  directly rather than trusting NOTES.md's earlier claim.
- **Safe sparring (`fight`)**: `doc/help/newbie`'s own description
  ("较量（fight）...双方都不会打死对方...当任何一方的气或精跌到50%或
  以下...便会停下来") matches live behavior exactly — `fight liu`
  against 流氓头 (a generic NPC using the unmodified base
  `inherit/char/npc.lpc accept_fight()`, confirmed via grep that this
  NPC has no local override) ran several exchanges, self-terminated once
  qi dropped to ~17%, no death, character gained 1 exp. This is a
  content/design mechanic, not a programming bug, and works as intended
  — noted per the task's scope filter, not touched.
- **`bai`/`xue` sect/teacher mechanism**: both commands' rejection
  branches exercised live against a real, stationary, non-sect NPC
  (流氓头): `bai liu` → "流氓头既不属於任何门派，也没有开山立派，不能拜
  师。" (the `!mapp(ob->query("family"))` branch in `cmds/skill/bai.lpc`);
  `xue liu hand` → a random `reject_msg` (the "not your apprentice"
  branch in `cmds/skill/xue.lpc`). Both are correct, intentional
  rejections, not bugs.
- **Shop purchase (`list`/`buy`)**: exercised live at the 鲜花店 flower
  shop — `list` correctly showed the real price sheet (14 flower types,
  25–100 copper/silver each); `buy 1 qingren cao` was correctly rejected
  ("穷光蛋，一边呆着去！") since a brand-new character starts with zero
  cash. This is expected game economy, not a bug.
- **Unclean (net-dead) disconnect + prompt reconnect**: closed the
  socket without `quit` mid-session, confirmed the driver's own
  `net_dead()` (`clone/user/user.lpc`) does NOT park the player in a
  void room (unlike AGENTS.md §7.20's pattern — this lib just leaves the
  body in its current room with `set_heart_beat(0)` and a scheduled
  `call_out("user_dump", NET_DEAD_TIMEOUT, DUMP_NET_DEAD)`), reconnected
  promptly — `adm/daemons/logind.lpc:1073` genuinely calls
  `user->reconnect()` (confirmed via grep, ruling out AGENTS.md §7.20's
  "flavor 2" — a `reconnect()` apply that exists but nothing calls),
  which restored the live session cleanly ("重新连线完毕"), location/
  stats/exp all intact. **§7.20 does not apply to this lib.**
- **§7.12's `tell_room()` 2-arg type-crash class**: already fixed here
  (see fix #7 earlier in this file, `exclude || ({})`), confirmed by
  reading the live `adm/simul_efun/message.lpc` directly — this matters
  because `clone/user/user.lpc`'s `user_dump()` DUMP_NET_DEAD branch
  calls `tell_room(environment(), ...)` in exactly the vulnerable 2-arg
  form that crashed `dtsl` fatally (§7.12's escalation) — here it's
  already safe. **Confirmed this specific class is closed on this lib.**

### Corroborating evidence for AGENTS.md §10.8 (driver-level, NOT mudlib-fixable) — a THIRD occurrence of the fatal refcount/double-free crash class, this time with a full C++ backtrace captured

Per the task's explicit instruction to attempt a **real, full-duration**
net-dead wait: net-deaded `qinfengw` for real (closed the socket, no
`quit`) and blocked in the foreground for the genuine 900-second
(`NET_DEAD_TIMEOUT`, `include/user.h:11`) window, checking the driver's
own PID/RSS every ~50s (stayed stable, 109→116MB, no runaway growth —
ruled out AGENTS.md §10.8's own "unbounded RSS growth" concern
separately). **At roughly the 10–11 minute mark (before the 15-minute
net-dead timer itself ever fired — confirmed via save-file mtimes that
this player's own `user_dump()` never ran), the driver process aborted
outright** — `ss`/`ps` confirmed the PID and the port both gone. This is
NOT the mudlib bug above; it is the SAME driver-level class already
documented in AGENTS.md §10.8 (`xjcq2000`, `shiji`) — this is
the **third independent lib** to hit it, and the first time (of these
three) the exact C-level signature was captured with a full backtrace
(driver launched with stdout redirected to a file, per §10.8's own
"actionable takeaway"):

```
md: debugmalloc: attempted to free non-malloc'd pointer 562a0822e780
...
#13  vm.cc:156  remove_destructed_objects()
#14  backend.cc:123  call_remove_destructed_objects()  [the periodic 5-minute GC tick]
...
#6   svalue.cc:187  int_free_svalue() -> dealloc_object()
#5   object.cc:2044  dealloc_object() -> FREE()
#4   debugmalloc.cc:83 debugfree()
#3   md.cc:183  MDfree() -> "attempted to free non-malloc'd pointer" -> abort()
```

Unlike `dtsl`'s occurrence (which correlated with the §7.12 `tell_room()`
type-crash inside `user_dump()` itself, already ruled out as present on
this lib above), this crash fired from the ordinary **periodic 5-minute
`remove_destructed_objects()` GC sweep** — nothing to do with this
specific player's own net-dead timer, which hadn't even fired yet. This
strengthens §10.8's own conclusion that the underlying corruption is a
general driver-level object-lifecycle bug triggerable by ordinary
long-running gameplay (NPC wandering/dying, temp-object cleanup, etc.),
not specific to any one lib's mudlib code — no LPC-level fix is
possible or attempted here, matching §10.8's existing verdict. One
difference from the prior two occurrences worth noting: **this time
`log/debug.log` DID capture the `md: debugmalloc:...` line** (unlike
`xjcq2000`'s "debug.log showed nothing whatsoever") — though the
full C++ backtrace was still only in the driver's own redirected
stdout, so capturing driver stdout during any long-sit session remains
the only way to get the actionable detail. Per the task's cleanup
instructions and `dtsl`'s own precedent, the raw backtrace file was
NOT left in the repo (described here in prose instead); restarted the
driver cleanly afterward and confirmed `qinfengw`'s last-saved state
(from the earlier clean `quit`, before this net-dead attempt) reloaded
correctly with no corruption or stuck state — the crash cost real
uptime but not player data, since nothing autosaves mid-netdead.
**Recommend escalating to a driver-level investigation per §10.8's own
suggested next step**, now that a third occurrence with a full
backtrace exists.

### Explicitly not verified live (say-so per task instructions)

- **纪晓芙 (峨嵋派 4th-generation disciple) sect-join success**: found
  a real, reachable, family-having sect NPC placed directly in the town
  square (`d/city/guangchang.lpc`'s `CLASS_D("emei") + "/ji"`), but she
  roams (confirmed: gone from the room within the time a scripted
  client takes to arrive, and still absent after ~40s of repeated
  `look` polling) — a scripted session could not reliably catch her in
  place to complete a full `bai`→`recruit` round trip within this pass's
  time budget. The `bai`/`xue` CODE PATHS themselves were genuinely
  exercised live (against a stationary non-sect NPC, see above), just
  not a full SUCCESSFUL sect recruitment. Not treated as a bug — pure
  scripted-testing-vs-roaming-NPC timing limitation.
- **A successful (non-rejected) shop purchase**: `qinfengw` never
  earned any money during this pass (no combat kills that drop coin,
  no jobs attempted) — reaching a real purchase would need either
  grinding currency or admin-granting some, out of this pass's time
  budget. The purchase FLOW (`list` + `buy`) was genuinely exercised and
  correctly rejected for insufficient funds, which is as far as this
  pass got, stated explicitly rather than silently skipped.
- **Death/respawn**: not reached — the only real combat this pass did
  was the intentionally-safe `fight` sparring match, which by design
  never risks death. Reaching a real death would need deliberately
  seeking out a hostile/lethal NPC (`kill`, not `fight`), out of this
  pass's time budget alongside the extended net-dead wait above.

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 229 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试第二轮 / Deep functional test round two (2026-08-15, post driver-upgrade re-test)

驱动于 2026-08-12 升级后的重测。标准检查清单（`cmds/imm/update.lpc`、
`cmds/adm/update.lpc` 的 §7.106 防护、`master.lpc::log_error()` 的
§7.10 大小写无关 `"arning:"` 过滤门、`maximum evaluation cost`）全部
确认已是正确/安全状态，无需改动；本档案无 `adm/daemons/closed.lpc`，
不受 §7.107 影响。

### 新发现并修复的 bug（AGENTS.md 新增 §7.108）

**"踢掉重复登录"重连路径导致角色永久无法接收任何指令**——现场用两
个真实 telnet 连线复现：先用 `fluffos` 登录并保持连线不断开，再用同
一账号从第二个连线登录，触发"您要将另一个连线中的相同人物赶出去，
取而代之吗？(y/n)"提示，答 `y` 后显示"重新连线完毕"、房间内 NPC 环
境对话正常继续刷新，但此后 `score`/`look` 等任何指令一律只回应
"什么？"（未知指令），角色实质性瘫痪。

与之对照：单纯"断线不 quit，等驱动判定净断线后重连"这条路径（本项
目 §10.7 checklist 更常规测试的那条）用同一账号复测完全正常——问题
专门出在"旧连线仍活着、主动踢掉它"这条分支。根因追查到
`adm/daemons/logind.lpc::confirm_relogin()`（`y`分支）的
`exec(old_link, user); destruct(old_link);` 顺序——把角色的活跃连线
转移到旧的、即将销毁的 login 外壳物件上后再销毁它，这个"瞬间失去
interactive"的过程似乎连带清空了指令派发表，而随后
`reconnect(ob, user)` 自己的 `exec(user, ob)` 只恢复了连线本身，没有
重新注册指令。`clone/user/user.lpc::reconnect()`（角色类自己的重连
回调）本身也从未呼叫 `enable_commands()`——净断线重连路径因为角色物
件全程没有真的失去 interactive，所以从未暴露过这个缺口。

**修复**：在 `reconnect()` 开头无条件加一行 `enable_commands();`
（幂等，两条重连路径都安全）：
```lpc
void reconnect() {
  enable_commands();
  set_heart_beat(1);
  ...
```

**验证**：重启驱动加载修复后，用完全相同的"保持第一个连线不断开→
第二个连线登录→答 y 踢掉旧连线"复现步骤，`score` 修复后立即正常显
示完整角色档案；净断线超时重连路径复测依旧正常（确认没有破坏原本
就工作的分支）。

**规模提示，本轮未展开成扫描**：`grep -rl 'exec(old_link'
libs/*/work` 命中 140+ 个档案、覆盖相当一部分语料库（经由共享的
`logind.lpc` 传承/惯例扩散，不是单一血统），但和 §7.106/§7.107 那种
逐字节一致的形状不同，各档案 `reconnect()` 自己的实现差异较大，不
适合盲目机械扫描——已记录进 AGENTS.md §7.108，标记为未来任何库做
§10.7 时的一个建议检查项（专门测"踢掉重复登录"这条路径，不能只测净
断线超时）。

### 现场验证摘要

驱动干净启动（`build-debug`），管理员 `fluffos`/`Mud@2026` 登录确认
`目前权限：(admin)`，`update /adm/daemons/logind` 成功验证真实写入权
限。净断线重连、踢掉重复登录重连两条路径均已现场验证（见上）。
`debug.log` 全程干净（569 行，无真实错误）。

### 本轮修改的文件

- `work/clone/user/user.lpc`

## §7.112 跨库扫描修复（无常 NPC 重连触发重复轮回链）

- **`d/death/npc/{wgargoyle,bgargoyle,wgargoyle3}.lpc` 的 `init()` 无条件调度 `death_stage` call_out 链（AGENTS.md §7.112）**：三个文件原本都没有任何去重判定——`enable_commands()` 会在同房间内向所有对象重播 `init()`，玩家哪怕只是断线重连一次，也会在原有的判官对话/转生链之上再叠一条新链。已仿照同族已修复库（`dtsl`/`dtsl2`/`dtslmud`/`jym`/`xuanjianlu`）的做法，给每个 `init()` 加上按受害者存的 `set_temp("death_stage_active", 1)`/`query_temp(...)` 门槛判定，并在 `death_stage()` 的每一个退出点（角色离场、黑无常"阳人退回"分支、链条走完转生）里 `delete_temp(...)` 清除标记。这三个文件与 `xkm`/`xkx2001` 同族但非字节一致（`wgargoyle.lpc`/`wgargoyle3.lpc` 转生后会给角色套一件衣服 `cloth`，`wgargoyle3.lpc` 还多出一个独立于 `init()` 链的 `ask_death()`"多死一次"命令，未受这次改动影响）。`u/lara/`、`u/scatter/update/` 下的同名文件是未加载的重复/备份拷贝，未触碰。已用独立驱动干净编译+启动验证，未发现残留 save 数据变化。

## AGENTS.md §7.100 修复（2026-08-19，批次五）

`ROOM` 基类冗余 `replace_program(ROOM);` 自崩溃地雷（详见 AGENTS.md
§7.100）：2892 个房间文件的 `create()` 里紧跟 `inherit ROOM;` 之后
都有这一行多余调用，永久设下"待替换"标记，第一次对该房间对象绑
定闭包就会崩溃。自带建房工具有 2 份拷贝（`clone/misc/roommaker.lpc`、
`u/karlopex/obj/roommaker.lpc`），都是"Lonely"三处独立字符串拼接
写法（和 tianxiawuxue 的 u/lonely 工具同款）。另外发现 4 个门派房源
码文件放在 `work/data/house/` 下（真正的 .lpc 源码，不是存档），扫
描脚本默认排除 `data/` 目录误伤了这批文件——针对这个子目录单独关
闭排除，手动补上（和 xkm 的 work/data/group/ 同一类缺口）。累计
2896 处 live 调用删除，和 survey 记录的数字精确吻合，修复后 0 处
遗留。

验证：`build-debug` 驱动真实冷启动，端口 40066 正常监听，
`debug.log` 全程干净。既有管理员账号 `fluffos`/`Mud@2026` 登录正常
（落地沙滩，look/quit），全程无新增
"cannot replace"/"cannot bind" 日志行。

### ```§7.112``` residual-gap closure (2026-08-20)

Corpus re-scan (`grep -rl 'call_out("death_stage"' ... | filter for missing guard`) found unguarded `init()`-scheduled `death_stage()` call_out chain(s) in `u/lara/wgargoyle.lpc`, `u/scatter/update/other/npc/wgargoyle.lpc`, `u/scatter/update/other/wgargoyle.lpc` that the original two-wave sweep (see AGENTS.md §7.112) missed -- same reconnect-triggered duplicate-chain bug, different filename/lineage. Added the standard `query_temp("death_stage_active")`/`set_temp`/`delete_temp` re-entry guard, adapted per file's own exit points. Compile-verified via `lpcc --batch`.

## §7.30 uninitialized-mapping accessor sweep (2026-08-20)

Corpus-wide mechanical sweep of the `feature/skill.lpc` shared-lineage
bug (confirmed independently on `xiakexing2017`/`jqxz2015`/`haiyang2`
via round-four testing): 4 accessor(s) in this file returned a raw
never-initialized `mapping` instance variable (defaults to `int 0`,
not `([])`, until first assigned), crashing any unguarded
`keys()`/`sizeof()`/indexing caller for a fresh/untrained character.
Fixed at the accessor level (`mapp(x) ? x : ([])`) per the documented
remedy. Verified via `lpcc --batch` static compile check only (not a
live boot) as part of a large mechanical sweep; not individually
functionally re-tested live on this lib.

## 深度功能测试第四轮 / Round-four deep functional test (2026-08-20) — resolving the two explicitly-flagged gaps

Booted `build-debug` clean (zero errors), same `config.fluffos` (port
40066). Two dual-connection Python socket scripts (one admin
connection + one player connection, interleaved, no `tmux_mud.sh`)
used to solve both previously-flagged timing/funding gaps with admin
tools, per this pass's explicit instructions. `log/debug.log` for the
whole session: zero `错误`/`crash`/`Fatal`/`denied`/`cannot`/`undefined`
hits (the one compile error that appears in the raw log is my own
typo in a scratch `eval` expression — `me()` isn't a real efun/simul_efun
here — not a mudlib bug; corrected and re-ran).

### Item 1 — 纪晓芙 (峨嵋派) sect-join: RESOLVED, real success, no bug found

**Root cause of the original timing problem, now understood**: she is
NOT room-reset-driven (confirmed: this config's `time to reset : 1800`
is far too long to explain sub-2-second relocations). Her actual
wander trigger is `kungfu/class/emei/ji.lpc`'s own `chat()` (heart_beat
→ `chat()` → `stay_chance` decrements every tick → `random_move()`
once it drops below 1), compounded by her `init()` unconditionally
calling `set_heart_beat(1)` — since `init()` re-fires on her every time
ANY living thing enters her current room (standard LPC semantics), a
plain `set_heart_beat(0)` from admin gets silently undone the instant
anyone (including the admin doing the catching) walks in, explaining
why she kept relocating even with heart_beat nominally disabled.

**Fix for the test session (not a code change)**: `eval
find_living("ji xiaofu")->set("stay_chance", 1000)` (freezes her
`random_move()` trigger regardless of `init()`/heart_beat state), then
`eval find_living("ji xiaofu")->move("/d/city/guangchang")` to plant
her in her canonical spawn room. She stayed put through the whole
interaction. Restored afterward with `eval find_living("ji
xiaofu")->set("stay_chance", 0)` so normal wandering resumes.

**The real `bai`/recruit flow, exercised live** with the existing
`qinfengw`/秦风武 character (male, no prior sect): `bai ji` alone
completed the ENTIRE flow in one command — her `attempt_apprentice()`
(defined via `#include "/kungfu/class/emei/sujia.h"`, not in `ji.lpc`
itself — initially looked like a missing-function gap until the
`#include` was found) ran synchronously, printed her in-character
dialogue ("我们峨嵋派的功夫比较适合女弟子修习。既然小兄弟要学些强身
健体的本领，就留在我这里吧。" — a gendered flavor line for a male
applicant, not a rejection), then force-issued `recruit qinfengw` as
herself, which matched `qinfengw`'s already-pending `bai` request and
completed the apprenticeship in the same tick. **Verified via `score`**:
title updated to "峨嵋派第五代弟子 秦风武" (her generation 4 + 1 = 5,
correct), 【门派】(sect) = 峨嵋派, 【师承】(master) = 纪晓芙 — all
correct. **No bug found** — the `bai`→`attempt_apprentice`→`recruit`
round trip works exactly as designed; the earlier pass's inability to
catch her was purely a scripted-testing timing limitation, now solved
with the documented admin-freeze technique. Not touched: `sujia.h`,
`ji.lpc`, `bai.lpc`, `recruit.lpc`, `feature/apprentice.lpc` — all
read, all correct.

### Item 2 — successful shop purchase: RESOLVED, real success, no bug found

Used the sanctioned admin `clone`+`give` pattern for this lib's real
coin object (`/clone/money/coin`, `COIN_OB`): admin `goto qinfengw`,
`clone /clone/money/coin` (clones 1 into admin's own inventory,
default `set_amount(1)` per `coin.lpc`'s `create()`), `eval
present("coin", find_player("fluffos"))->set_amount(50)` (bumped to 50
copper), `give qinfengw coin` — **first attempt silently failed**
("对方不接受这样东西") because `qinfengw` was still netdead
(`<断线中>`) from the previous test connection being closed without
`quit`; `give.lpc`'s `do_give()` only auto-succeeds for `interactive()`
targets, otherwise it tries an NPC-oriented `TASK_D->task_give()` /
`accept_object()` path that a plain netdead player object doesn't
implement. **Not a bug** — reconnected `qinfengw` properly (a real
player would just be logged in) and the identical `give` command
succeeded instantly ("你给秦风武五十文铜钱。").

`qinfengw` then walked the real path from 中央广场 to 鲜花店
(`north` → 客店, `west` → 客店, `west` → 鲜花店 — confirmed live, not
guessed) and ran the real `list`/`buy` flow: `list` showed the correct
14-item price sheet (情人草 = 十五文铜板/15 copper, matching
`qingren_cao.lpc`'s `set("value", 15)`); `buy 1 qingren cao` succeeded
("你向英莲买下一株情人草。"); **`i` confirmed both halves of the
transaction**: exactly 35 copper remaining (50 − 15, correct
deduction via `MONEY_D->player_pay()`) and the real item in inventory
("一株情人草(Qingren cao)"). **No bug found** — `hua_girl.lpc`'s
`do_buy()`/`MONEY_D->player_pay()` price/deduction/item-move logic is
all correct; the only reason this was never reached before was the
test character's lack of funds, now solved with a real admin-funded
purchase per this pass's instructions.

### Checklist sanity pass (fast, confirm-only — all already correct)

- **§7.30**: `feature/skill.lpc`'s 4 accessors already carry the
  `mapp(x) ? x : ([])` guard (read live file directly) — matches the
  corpus sweep's claim.
- **§7.100**: `grep -rn 'replace_program(ROOM)'` → 281 hits, ALL inside
  `//`-commented-out lines (spot-checked 20+) — zero live occurrences,
  matches the sweep's "0 遗留" claim.
- **§7.111**: `adm/single/master.lpc`'s `standard_trace()` read live —
  same safe shape as the earlier pass's excerpt, no new issue.
- **§7.112**: this lib has no `chacha.lpc` anywhere (`find -iname
  chacha.lpc` → zero hits) — the shared-file bug this session found on
  4 sibling libs doesn't apply here; this lib's own §7.112 instances
  (the `d/death/npc/{wgargoyle,bgargoyle,wgargoyle3}.lpc` sweep) were
  already fixed in an earlier pass, not re-touched.
- **§7.79**: `grep -n 'addn('` across `work/` → zero hits at all (this
  lib doesn't use `addn()`) — not applicable.
- **§7.90**: eval-cost-related daemons (`autosaved.lpc`, `taskd.lpc`,
  `backupd.lpc`, `master.lpc`) exist and were exercised indirectly via
  this whole live session with zero `maximum eval cost` hits in
  `debug.log`.
- **§7.108**: already fixed in the 2026-08-15 pass (`enable_commands()`
  added to `clone/user/user.lpc`'s `reconnect()`) — not re-derived,
  confirmed the line is still present.
- **combatd.lpc `bounce`-division pattern**: `grep -n 'bounce'
  work/adm/daemons/combatd.lpc` → zero hits. This lib's combat daemon
  doesn't use a `bounce` variable/division-halving loop at all (its
  equivalent retry loop at line 508 is `while (random(defense_factor) >
  my["combat_exp"])`, a different shape) — the 4-sibling-lib bug from
  this session does not apply here.

### Files touched this pass

None (no code changes — both gaps resolved as genuine successes, not
bugs). Save-file churn only: `work/data/{login,user}/{f/fluffos,q/
qinfengw}.o` (admin coin-clone + `qinfengw`'s new sect membership/
inventory), `work/tmp/tmp_eval.lpc` (routine `eval`-command scratch
file, already tracked from prior passes).

## AGENTS.md §7.19 fix: enable_player() reentrancy from init()

`feature/command.lpc`'s `enable_player()` (wrapper around
`enable_commands()`) was reachable from an NPC's `init()`: the shared
`inherit/char/char.lpc` `setup()` (called from every character's
`create()`) itself calls `enable_player()`, and `d/zhongnan/npc/killer.lpc`
redundantly calls `setup()` again from inside its own `init()` (on top
of the `setup()` its `create()` already made) -- same shape as the
originally-documented mhxy `zhangmen.lpc` case. `enable_commands()` is
only safe to call from `create()`: calling it again on an object
already `living()` makes the driver re-invoke that same object's
`init()` as a side effect, which recurses back into `enable_player()`
on the same call stack until "Too deep recursion" aborts the boot on
a room's first-ever visit. Fixed with a true reentrancy flag
(`in_enable_player_now`), NOT a `living()` guard (which would break
legitimate re-enables from `revive()` in `feature/damage.lpc` and
`wakeup()`/`wakeup2()` in `cmds/std/sleep.lpc`, both confirmed to
re-invoke `enable_player()` on this lib while the object is still
`living()`). Verified via `lpcc --batch` single-file compile check
(PASS). Part of the corpus-wide §7.19 sweep (Batch E).

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 6 line(s) in 3 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-04）— compile-warning and load-failure pass (ported from xkx2001)

`scripts/lpc_warnings.py shenzhou`: 482 distinct diagnostics at the end, 12506 files compile and 207 do not. A load check of every
`.lpc` (12742 files, 700 per VM boot) at HEAD and in the working tree: 12476 PASS -> 12497 PASS, no file that loaded before fails now except one random draw (below). 1999 files changed. The code is the xkx2001 root's, so the pass is its pass (libs/xkx2001/NOTES.md has
every class, the typos found through the no-side-effects list and the list of files left alone):
`lpc_twin_port.py adopt xkx2001 shenzhou` carried the fixes of the files whose code is the root's, then
`lpc_warnings.py --fix`, `lpc_diamonds.py --fix-redundant`, `lpc_fix_void_override.py`, `lpc_fix_macro_redef.py`,
`lpc_fix_prototype_types.py`, `lpc_move_decl.py`, `lpc_fix_no_effect.py`, `lpc_fix_heredoc_terminator.py` and (after a rescan)
`lpc_name_winner.py` handled the diagnostics that depend on this lib's own files.

Fixed by hand in this lib (each read first; nothing written new): `d/shaolin/shaolin/obj/putao.lpc` (`::init();` in an `ITEM`+`F_FOOD` object whose parents have no `init()`); `d/baituo/barn.lpc` (a stray `:` in front of the `//` of the second line, the same in the archive's own file and in `zhonghua2`, `zhyx`); `d/huanghe/doc/set_bang.h` (two answers end in unrecoverable characters; both strings are closed after `帮主的景仰之情`, as in the root: `d/huanghe/npc/bangzhu.lpc` loads again). The load check's one flip, `u/haihe/naihe_b.lpc`, picks a random `location` and fails when it picks `/u/spark/spark_room`, which this lib does not have.

What is left: dead files (the `ftp/` and `u/` wizard trees, drafts, pasted logs, the TMI-2 network daemons without headers); `d/wuguan/zhengting.lpc` (ends inside a `/*` comment), `d/dali/npc/fy-skset1.h` (`skill_set2` defined twice), `kungfu/class/kunlun/hetaichong.lpc`, `clone/gift/pantao.lpc` (a call left without its closing `);`), `d/shaolin/haishui3.lpc` (`yaoshui.h` never shipped), and `d/heimuya/basket.lpc` (an `ITEM` that calls `::reset()` and the undefined `check_trigger()`).

## 深度功能测试（§10.7，2026-10-04）— paths named in another case

The archive comes from a case-insensitive host: files are stored as `BAGUA0.lpc`, `longjing.C`, `d/SHAOLIN/`, the code names them in lower
case (`__DIR__ "bagua0"`, `"tea/longjing"`, `"/d/shaolin/..."`), so the rooms, NPCs and items behind them could not be loaded (a `.C` file is
not an `.lpc` file; KB 03 §4.5). `scripts/lpc_case_paths.py --convert --apply shenzhou`: 53 file(s) renamed to lower case (`.C` -> `.lpc`,
`.H` -> `.h`) and 0 path reference(s) in 0 file(s) rewritten to the new spelling; 0 skipped, 0 ambiguous. Load check of the 71 objects that were renamed, edited or name a renamed path (HEAD against the working tree, an object is the same under any spelling of its path): 14 PASS -> 65 PASS, 0 that loaded before fail now, 51 more load.

The 53 files are 52 `.C` -> `.lpc` (the tea items of `d/city/npc/tea`, the Lingjiu array rooms `bagua*`, items of `d/lingjiu/obj`, rooms of `d/shaolin` ...) and `d/lingjiu/BAGUA.H` -> `bagua.h`. Rescan: 474 distinct diagnostics, 12562 files compile and 203 do not (12506 / 207 / 482 before).

## 深度功能测试（§10.7，2026-10-05）— room base survives a raising NPC

`scripts/lpc_resilient_room.py --apply`: `make_inventory()` of `inherit/room/room.lpc` loads each inventory object as `if (catch(ob = new(file)) || !objectp(ob)) return 0;`. `new()` of a file that is not there returns 0 (the room just lacks that NPC), but `new()` of a file whose `create()` raises (a skill file for `set_skill()` this archive never had, a `carry_object()` item that is not there, a header that never shipped) raised inside the room and the room did not load at all. The wrong-case renames of this lib (the section above) make the NPCs behind them reachable for the first time, so a room that holds one with such a content gap would have gone from "NPC missing" to "room missing"; now it loads without that NPC, as it did before. The room base compiles and loads with the change (HEAD against the working tree). KB 03 §4.5.

- 2026-10-10：`/u/karlopex/obj/objmaker.lpc` 生成新文件用的 here-document 模板（`@ROOM_CODE`/`@OBJ_CODE`）里的 `inherit` 行，被 ee91fb8a703 的重复继承清理当成代码删掉了（`lpc_diamonds.py` 当时不识别 here-document），用它生成的房间/物品会因缺少继承而无法编译。已恢复该行；工具已修正。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 0 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 3 个，只在 #if 分支用的声明移进分支 0 个文件；改动 3 个文件，HEAD 与工作树各载入一次无回退（3 objects; HEAD PASS 3, tree PASS 3; regress 0; newly loading 0），这些文件的警告 3 -> 0。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 3）

- `clone/obj/genmap.lpc`/`traverser.lpc`：`DEBUG` 是空宏，调用处留下 `("text", n);`；改成空函数 `varargs void DEBUG(string fmt, mixed arg) {}`。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 4）

- `caiyao.h`/`wayao.h` 采药：`max1/2;` 结果被丢弃，低经验受害者的上限从不减半；改为 `max1 /= 2;`。
- `kungfu/skill/*/lifesave.lpc`：`-= skill_amount;` 后残留 `-(x) * (x);` 无用表达式，删去。
- `u/` 下 11 把武器 `set("actions", (: __FILE__, "query_action" :))` 是表达式函数（逗号表达式），求值得到字符串，持有者从不出招；改为 `(: call_other, __FILE__, "query_action" :)`（KB 04）。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["tell"/"finger"] & SVC_KNOWN)) {` 里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 体为空（“无副作用”警告）；把 `#if`/`#endif` 挪到 if 外面（KB 04 §6.10，2026-10-07 那次扫描漏掉了 `! (` 带空格、大括号另起一行的写法）。载入无回退。

## 深度功能测试（§10.7，2026-10-11）：dns_master 空 if

- `adm/daemons/network/dns_master.lpc` `query_services()`：`if (! (mud_svc[mud]["finger"/"tell"] & SVC_KNOWN))` 块里只有 `#if PREF_X & SVC_TCP … #endif`，选项关闭时 if 为空（“无副作用”警告报在下一句）；把 `#if`/`#endif` 挪到 if 外面（KB 04，2026-10-07 那次扫描漏了 `! (` 加括号换行这种写法）。载入无回退。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（二）

- `inherit/bboard.lpc` 未读计数：`for (j == 0; …)` 初值没赋，`j` 从上一帖延续，只有第一帖的回复被统计；`unread;` 从不加一，留言板“未读”永远为 0。改为 `j = 0`、`unread++`。
- `kungfu/skill/force/healx.lpc`（及 `u/karlopex` 下三份）：`if (!target) target == me;` 应为 `=`，不带目标时疗伤对象是 0。
- `family_job/menpai_job.h`、`menpai_killer.h`、`5.6bak/control.lpc`（及 `u/` 下副本）：`for(m=0; m!=1; m)` 第三项无作用，改为空（循环体内赋 m，行为不变）。
- 改动及包含它们的对象载入无回退。

## 编译警告收尾（2026-10-12）

`scripts/toolkit_fix.sh` 一轮（冗余继承 5 处）加手工收尾，能编译的文件警告清零。改动的对象加用到告示板的若干房间 HEAD 与工作树各载入一次：70 个，HEAD PASS 69，tree PASS 69，regress 0。

- 奈何（naihe）系列 24 个文件的 `string a, b, ..., a = "x", b = "y";` 写法让每个名字声明两次，用新写的 `scripts/lpc_fix_double_decl.py` 删去前面那个不带初值的（初始化顺序不变）。`u/naihe/obj/hs_haigu.lpc` 自己的重量计数 `weight` 与 `feature/move.lpc` 的 `weight` 同名，改名 `haigu_weight`（仍通过 `set_weight()` 交给基类）。
- `u/snowlf/xuelian.lpc`、`u/snowyu/xuelian.lpc`（雪莲）：摘花的命令函数叫 `int remove(string arg)`，正好盖掉 `feature/move.lpc` 的 `remove(string euid)`，雪莲被销毁时走的是命令函数，不减负重、不清 handing；命令函数改名 `do_remove`（`add_action("do_remove", "remove")`，玩家敲的命令不变）。
- `inherit/bboard.lpc`、`inherit/misc/bboard.lpc`、`sboard.lpc` 及 `u/karlopex` 的三份：告示板的文字上色函数 `set_color(msg, x)` 与 `feature/name.lpc` 的 `set_color(color)` 同名，只在告示板内部调用，改名 `color_text`。
- `kungfu/class/emei/zhou.lpc` 的 `ask_whip2` 原型改 `int`（定义在 `zhou.h`）；`clone/misc/roommaker.lpc`、`u/karlopex/obj/roommaker.lpc` 的重复 `special_props` 删前一个；`d/qilian/obj/jinhe.lpc` 的 `?:` 类型；`d/beijing/npc/duolong.lpc` 没用的 `shichen` 查询；四个 `dns_master.lpc` 的 `#if PREF_TELL & SVC_TCP` 移到 `if` 外面（选项关闭时不再留空块）；多余的 `;`、`d/wuguan/zhengting.lpc` 注释里的 `//*/`。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。101 个文件 162 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）；`x op= 浮点` 先把浮点转成整数再运算（系数小于 1 时 x 直接变 0），改为 `x = to_int(x op ...)`：`/d/gumu/skill/yunu-xinjing/xiuxi2.lpc`（`xj_gain *=`）、`/d/gumu/skill/yunu-xinjing/xiuxi2.lpc`（`xj_gain *=`）、`/kungfu/skill/yunu-xinjing/xiuxi2.lpc`（`xj_gain *=`）、`/kungfu/skill/yunu-xinjing/xiuxi2.lpc`（`xj_gain *=`）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。
- 2026-10-14（同一次重扫，手工部分）：`d/forest/sifang/sifang.h`（四方练功房）里打坐的内力加成 `extra = 1.5` 声明成 `int`，被截成 1，加成从未生效；现改为 `float extra`，`neili_gain = to_int(neili_gain*extra)`。**玩家可见**：在这些房间打坐按原设计得 1.5 倍内力。`clone/obj/genmap.lpc` 在函数里包含 `harbor.h` 只用港口表，先 `#define HARBOR_NO_WILD`，不再声明用不到的 `wildharbors`（头文件本来就有这个开关）。改动的 107 个对象载入无回退。

- 2026-10-14：1 个文件因 `Type of returned value doesn't match function return type ( int vs void )` 整份不编译：声明为 `void`（或没写类型）的函数却返回值，旧驱动照样把值交给调用者。调用者要用返回值的（add_action 处理函数、命令、辅助函数）改为它实际返回的类型：`check_exp()`。新进程比对 HEAD 与工作树：1 个对象，新增载入 0，回退 0（`scripts/lpc_fix_void_return.py`，KB 04 §6.3）。

- 2026-10-14：1 个文件用了颜色宏（`HIW`、`NOR`）却没有 `#include <ansi.h>`（首个错误 `syntax error, unexpected L_STRING`）；开头补上；3 个文件的函数声明为 `int`（或 `void`）却返回字符串、对象（`int query_seal() { return "…"; }`），旧驱动照样把值交给调用者；改为实际返回的类型（`scripts/lpc_fix_void_return.py`）（KB 04 §6.1、§6.3）。新进程比对 HEAD 与工作树：4 个对象，新增载入 1，回退 0。

- 2026-10-14（更正）：上一条把 `auto_perform()` 也改成了 `mixed`/`string`，其实那里返回值的类型是因为前面的错误（未定义的函数）才变成未知，不是真的返回字符串；恢复为 `int`。

## 内力/精力当作伤害种类（2026-10-15，KB 06 §7.241 第二类）

本库 `feature/damage.lpc` 的 `receive_damage()` 不接受 `jingli`/`neili`/`force` 等种类，`me->receive_damage("jingli", 30)` 之类在练功、绝招、吸取时报 `F_DAMAGE: 伤害种类错误`。1 处改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py` 第二步）。

## 无门派玩家的 family 映射（2026-10-15，KB 05 §7.30 第三种）

`mapping fam = ob->query("family");` 之后直接 `fam["family_name"]`：没有门派（新人或叛师后）的玩家在学习、练功、拜师、进入门派房间时报 `Value being indexed is zero`，而不是作者写好的提示。1 处在声明行加上 `if (!mapp(fam)) fam = ([ ]);`（`scripts/lpc_fix_family_guard.py`）。

## 其他体系的属性名（2026-10-15，KB 06 §7.241 第三类，`--any-file`）

另有 1 个文件（绝招、状态、物品、NPC 等，不限于 kungfu/skill）来自 gin/kee/sen/force 体系，同样按 kee→qi、gin/sen→jing、force→neili 改名（`scripts/lpc_port_es_props.py --any-file`）。


## 内力/上限当作伤害种类（补）（2026-10-15）

`victim->receive_wound("force", n, me)`（兵器吸内力）、`receive_damage("max_qi", random(100))`（走火入魔扣上限）等本库不接受的种类，1 处改为 `add(type, -N)`。

## `message_vision(msg, environment(me), me)`（2026-10-15，KB 06 §7.242）

把房间当成了动作者：`message_vision()` 取房间的 `name()` 得 0，`replace_string(msg, "$N", 0)` 报错。在状态（中毒）里，这个错误发生在 `apply_condition(name, duration - 1)` 之前，状态永不结束，心跳里后面的恢复也每次被跳过。改为 `message_vision(msg, me)`：`/kungfu/condition/laugh`、`/kungfu/condition/sanpoison`、`/kungfu/condition/xianglu-du`。

## family 映射（再补）（2026-10-15，KB 05 §7.30）

`mapping fam; fam = (mapping)ob->query("family");`（先声明后赋值）和泥潭式的 `query("family", me)` 同样直接取下标：无门派的新人拜师（`attempt_apprentice`/`recognize_apprentice`）、NPC 的 `greeting`、房间的 `valid_leave`、`ask_me` 等报 `Value being indexed is zero`。7 处补上 `if (!mapp(fam)) fam = ([ ]);`（刚 `recruit_apprentice()` 之后的除外）。

## 空手使用兵器绝招（2026-10-15，KB 06 §7.246）

`perform` 指令允许直接点名招式（如 `perform stick.ban`），这些绝招读了 `me->query_temp("weapon")` 却从不检查，空手时 `weapon->name()` 报错（有的已先扣了内力）。在赋值后补 `if (!objectp(weapon)) return notify_fail("你必须手持兵器才能使用这一招。\n");`（`scripts/lpc_fix_perform_weapon.py`）：`dagou-bang/ban`、`dagou-bang/chan`、`dagou-bang/sansha`、`damo-jian/weituo`、`huashan-jianfa/feilong`、`huashan-jianfa/kuaijian`、`huashan-jianfa/yijian`、`jinshe-zhuifa/huayu`、`jinshe-zhuifa/tuwu`、`liangyi-dao/sanshen`、`mo-bang/mo`、`quanzhen-jian/lianhuan` 等 18 个。

## 把经验、属性、内力当技能读（2026-10-15，KB 06 §7.247）

经验、属性、内力上限不是技能，xkx/ES 的 `query_skill()` 对它们只返回 0（风云的还会去载入同名技能文件而报错）。改为 `query("...")`（`scripts/lpc_fix_pool_as_skill.py`）：驯马的 `/d/dali/npc/a`、`/d/dali/npc/mafu`、`/d/newdali/npc/mafu`（成功率少了福缘一项）。

## 临济庄 remove 没有运功时报错（2026-10-15）

`linji-zhuang/remove` 直接 `switch (lj_exert["name"])`，`lj_exert` 是 `query_temp("lj_exert")`；没有正在运用的临济庄功夫时它是 0，`exert remove` 每次都报 `Value being indexed is zero`。补上 `if (!mapp(lj_exert)) return notify_fail(...)`。本库的临济庄各 exert 都不设置 `lj_exert`，所以这个 exert 以前每次都报错，现在只会提示没有在运功。

## 技能名拼错（2026-10-15，KB 06 §7.249）

`query_skill()` 里的技能名拼错了，或用的是本库改名前的旧名；本库没有这个技能，调用永远得 0：门槛（`< N` 就拒绝）永远过不去，相关功夫或绝招学不了、用不了；内功互斥（`> N` 就拒绝）从不生效；公式里这一项一直是 0。经汉字名（提示文字或中文名词典）或纯拼写差异（`_`/`-`、少一个连字符、相邻字母颠倒）核对后，改为本库的技能名（`scripts/lpc_fix_skill_typo.py`）：`xiaowu-xiang`→`xiaowuxiang`（`liuyang-zhang`、`liuyang-zhang/qufu`、`liuyang-zhang/zhongfu`、`ruyi-dao/lianhuan`、`tianyu-qijian/san`）；`shenhuo-xuanming`→`shenghuo-xuanming`（`/d/mingjiao/skill/dafeng-yunfei`、`dafeng-yunfei`、`xiaoyao-zhangfa`）；`lingboweibu`→`lingbo-weibu`（`/kungfu/class/lingjiu/tbhao`）；`xiatian-gong`→`xiantian-gong`（`/d/zhongnan/skill/chunyang-quan`）。

## 嵩山剑法「蓄力」没穿布衣时报错（2026-10-15）

`songshan-jian/xuli` 用 `cloth = me->query_temp("armor/cloth")` 取衣服，随后直接 `cloth->query("material")` 判断要不要显示“衣袖鼓起”的描写；身上没有布衣时（裸身或只穿铠甲）这里报错，而此时 `apply/speed` 已经扣掉、复原的 call_out 还没排上，身法就一直少了一截。两处判断前补 `objectp(cloth) &&`。

## 技能名拼错：技能文件里拼错自己的名字（2026-10-15，KB 06 §7.249）

技能自己的文件（或它的绝招目录）里，`query_skill()` 读的是差一个字母的自己的名字，永远得 0：“基本功夫要高过本技能”之类的限制从不生效，按等级取招、计算伤害的那一项一直是 0。改为本技能的名字（`scripts/lpc_fix_skill_typo.py` 的 self 判据）：`baitao-xuangong`→`bitao-xuangong`（`bitao-xuangong`）。

## 地图数据库 mapdb 读到只有文件头的 map.o（2026-10-15，KB 06 §7.250）

本库的 `data/npc/map.o` 只有一行文件头：genmap 第一次载入时 `if (!restore()) save();`，地图还没建就存了档，值为 0 的变量不写进去。mapdb 的 `restore()` 读它成功，`map` 却成了 0，`query_room_info()`、`query_room_exits()`、`query_map()` 都对 0 取下标或把 0 交出去：临济庄「幽冥桩」、福威镖局的护镖任务（`ftb_zhu`）、`jinhe`、八卦阵等用到地图的地方都报错。mapdb（`/clone/obj/mapdb.lpc`）加一个 `restore()`：读档后 `map` 不是映射就重置为 `([])`；地图为空时 `query_random_room_path()` 返回 0。地图本身仍需巫师用 genmap 生成。


## 随机取房间后不判断就过滤（2026-10-15，KB 06 §7.250）

`/d/city/npc/ftb_zhu.lpc`、`/d/qilian/obj/jinhe.lpc` 从 mapdb 随机取一个房间后直接 `strsrch(room_path, ...)` 排除区域；地图还没生成时取回的是 0，`strsrch(0, ...)` 报错，护镖等任务就此中断。条件前补 `!stringp(room_path) ||`，取不到房间时走原有的重试和“cannot find target room”提示。


## 临济庄「幽冥桩」的两处笔误（2026-10-15，KB 06 §7.245、§7.250）

`linji-zhuang/youming`：`killer->querry(...)`、`me->querry(...)` 调用的是不存在的函数，永远得 0，恶人比值只按 PK 数算，改为 `query`；`visit_room()` 先拿 `range` 作判断、后从参数里取 `range`，判断时它还是 0，效果遇到没载入的房间就停，两行取值挪到前面。


## 银索金铃「点穴」对空手的对手报错（2026-10-15，KB 06 §7.246）

`yinsuo-jinling/dian` 失手时三种描写之一是“真气贯注”加对手兵器的名字，对手空手时 `ob` 为 0，三次失手有一次报错。改为 `(objectp(ob) ? ob->query("name") : "全身")`（泥潭一系原本就写作“真气贯注全身”）。


## npc_setup 的浮点截断警告（2026-10-15，KB 04 §6.10）

`/clone/obj/npc_setup.lpc`、`/d/hengshan/npc/npc_setup.lpc`：`level = pow(10 * exp, 0.333334);` 把浮点数隐式截成整数，编译时警告；改为 `to_int(...)`，结果不变。

## 用兵器的绝招空手施展时报错（内联写法）（2026-10-15，KB 06 §7.246）

绝招不存兵器变量，直接写 `(me->query_temp("weapon"))->query("name")`（或在拒绝判断里写 `(weapon = me->query_temp("weapon"))->query("skill_type")`），之前又没检查兵器：空手 `perform` 时报 `Bad argument 1 to EFUN call_other()`，内力等往往已经扣掉。在第一次用到它的那条语句前补上“你必须手持兵器才能使用这一招”的拒绝（`scripts/lpc_fix_perform_weapon.py`）：`duanyun-bian/duanyun`、`jueqing-bian/sanwu`、`liangyi-jian/wushengse`、`tangshi-jian/luanci`。

## 移进不存在的巫师房间（2026-10-15，KB 06 §7.251）

用完的物品、要“离开”的 NPC、掷在空中的兵器被移进巫师的工作室（`/u/aln/`、`/u/ryu/`、`/u/wsky/`），本库没有这些房间。本库的 `move()` 用 `call_other(dest, "???")` 载入目的地，找不到文件就报 `call_other() couldn't find object`，后面的语句都不执行：药（人参，`clone/drug/cb_renshen`）吃下后药效已经生效，随后报错：`call_out("destroy", 31)` 没有排上，药一直留在身上，药效过去后可以再吃；逍遥三笑散（`d/xingxiu/npc/obj/sanxiao`）弹出之后报错，毒药留在身上，可以一再使用；天山杖法「飞杖」（`kungfu/skill/tianshan-zhang/feizhang`）：杖“撞到山石上断成无数截”之后报错，杖仍留在身上。3 个文件改为移进本库的虚空房间 `VOID_OB`（`/clone/misc/void`），与原作把它们“停放”在巫师房间的用意相同。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

11 个文件、14 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`）：`carry_object()` 得 0，接着的调用报 `Bad argument 1 to EFUN call_other()`，NPC 根本载入不了，该有它的房间里就少了这个人。多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/clone/misc/naihe/other/obj/dress`、`/d/changan/npc/obj/yayifu`、`/u/jiuer/obj/greenrobe`）。每处改为 `{ object carried_ob = carry_object(...); if (carried_ob) carried_ob->wear(); }`（`scripts/lpc_guard_carry_object.py`）：NPC 照常出现，只是不带这件东西；文件补回来（或是虚拟对象）照样会带上。载入检查：改动的文件改前能载入 0 个，改后 11 个（11 个原来载入不了），没有退步。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 2 个对象设了本库没有文件的武功（3 个名字，最多的是 `songyang-qigong`、`songyang-zhang`、`jiushou-jiushi`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：2 个里 1 个通过，其余 1 个停在别的错误上（`d/hengshan/npc/npc_setup`：*No program in object '/d/hengshan/npc/npc_setup'!）。（`scripts/lpc_guard_set_skill.py`）

## 通向不存在房间的出口，按对面房间的回头出口改正（2026-10-18，KB 06 §7.257）

房间出口 `"west": __DIR__"xxx"` 指向的文件本库没有，玩家走过去就被卡住（笔误、改过名的房间，或者没带进档案的编号房间）。对面的房间存在、并且它相反方向的出口正好指回这个房间，说明出口原本就是通向它：`/d/mingjiao/didao/didao` 的 `northeast`：`/d/kunlun/shanqiu` → `/d/mingjiao/shanqiu`；`/d/murong/qing3` 的 `east`：`kufang` → `nanshi`；`/d/wuguan/houshan1` 的 `southwest`：`xiaolu1` → `huayuan`。改动后每个出口都能解析到本库的文件（`scripts/lpc_fix_dead_exits.py`；目标在运行时本来就能载入的库——虚拟房间——不动）。

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 23 处、21 个文件：`dashouyin`→`dashou-yin`（6 处）、`lingji-zhuang`→`linji-zhuang`（6 处）、`sanying-zhua`→`sanyin-zhua`（5 处）、`pudu-chang`→`pudu-zhang`（2 处）、`huagu-mainzhang`→`huagu-mianzhang`（1 处）、`banrou-zhang`→`banruo-zhang`（1 处）、`lingboweibu`→`lingbo-weibu`（1 处）、`bahuangh-gong`→`bahuang-gong`（1 处）。（`scripts/lpc_fix_skill_names.py`）

## 出口指向不存在的房间（2026-10-19，KB 06 §7.257）

下列房间的出口写的文件不存在，而对面恰好只有一个房间的出口指回本房间，所以按对面的房间改正（笔误、大小写、路径少了一级）：

- `/d/beijing/east/wangfudajie3.lpc` 的 `southwest` 出口：`/d/beijing/zijincheng/dongchangan` → `/d/beijing/zijin/dongchangan`
- `/d/huangshan/ciguang.lpc` 的 `south` 出口：`wengquan` → `wenquan`
- `/d/huangshan/tiandu1.lpc` 的 `up` 出口：`jiyubei` → `jiyunbei`

改后房间照常载入（与 HEAD 逐个对比，没有退步），出口现在指向存在的房间。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 6 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 两个斜杠开头的物件路径（2026-10-19，KB 06 §7.276）

1 个文件、1 处物件路径写成 `//…`（如 `carry_object("//clone/cloth/hic_cloth")`）：`/u/final/workroom.lpc`。当年的驱动不介意（路径先被规范化）；新驱动把原样的字符串交给 master 的 `valid_read()`，securityd 按 `//clone` 查目录，NPC 的 euid 没有权限，报 `Read access denied.`，NPC 载入不了。改成一个斜杠。

## 帮派文件里丢掉的引号（2026-10-19，KB 03 §4.6）

- `u/yujie/clb/set_bang.h`（巫师目录里的拷贝）第 94、96 行同样丢了引号，照 nt7 完好的拷贝补回；第 49 行 `level = ceil( … ) * 4 / 5;` 补 `to_int()`。没有载入检查（没有物件 include 它）。

## `x == "a" || "b"`：后面的字符串常量永远为真（2026-10-19，KB 06 §7.281）

`if (arg == "yuyou" || "yu you")` 里的 `"yu you"` 是非空字符串，永远为真，整个条件对任何 `arg` 都成立；作者要的是每个字符串都和变量比较。在每个字符串前补上变量和运算符（`scripts/lpc_fix_literal_or.py`；`forrest2.lpc` 是 `dir == "north" && "south"`，手工改成 `(dir == "north" || dir == "south") && ...`）：`/d/gaibang/ml.h`（1 处）、`/kungfu/skill/huashan-jianfa/kuaijian.lpc`（1 处）。

## 比较链的人工修正（2026-10-20，KB 06 §7.282）

`d/hangzhou/huagang1.lpc`：挖泥的判断 `arg != "泥" || arg != "mud"` 永远为真，随便挖什么词都挖出湿泥，后面的“你要挖什么？”走不到；本意是参数是“泥”或 mud 时才挖，改成 `==` 和 `||`。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 43 处）。改动：`/d/changan/kezhan.lpc`（1 处）、`/d/city/jiuguan2.lpc`（2 处）、`/d/city/muoult.lpc`（1 处）、`/d/city/npc/mj.lpc`（3 处）、`/d/city/npc/mjxiaosi.lpc`（3 处）、`/d/city/npc/muou.lpc`（1 处）、`/d/city/wumiao.lpc`（1 处）、`/d/city/zuixianlou.lpc`（1 处）、`/d/heimuya/jiudian.lpc`（1 处）、`/d/jueqing/jianfang.lpc`（1 处）、`/d/jueqing/liguifeng.lpc`（1 处）、`/d/jueqing/maowu.lpc`（1 处） 等 24 个文件。

## `socket` / `dumpsocket` 指令：`dump_socket_status()` 驱动里没有（2026-10-20，KB 06 §7.291）

这些巫师指令 `write(dump_socket_status());`，MudOS 的 efun 在 FluffOS 里不存在，指令编译不过。在模拟 efun 文件里补了 `dump_socket_status()`：用 `socket_status()` 排出同样的表（没有 sockets 包的构建，比如 WASM，只有表头；`scripts/lpc_add_sefun.py dump_socket_status`）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/single/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## shenzhou：武当知客 `greeting()`、西夏使者 `assign_job()`（2026-10-21，KB 06 §7.348）

`zhike.lpc`：提前返回的判断 `!living(ob) || strsrch(file_name(where), ..)` 读 `ob`、`where`，赋值在判断下面：每个来客都抛错，知客的问候从未出现。把赋值提到前面并判 `where` 为空。`xixiashizhe.lpc`：派任务的最后一句 `ob->set("owner", ..)`，`ob` 没赋值（xkx2001 的原文那里发的是 `ypling` 令牌，shenzhou 的这个使者不发令牌），删掉这一句和 `object ob`。改动：`/d/qilian/npc/xixiashizhe.lpc`、`/kungfu/class/wudang/zhike.lpc`。

## 拼错的 `call_out()` / `input_to()` 目标（KB 06 §7.349，2026-10-21）

计时器或输入提示给驱动的函数名和文件里定义的差一个字母；驱动对不存在的函数静默不理，所以对应的计时从来没有触发过。调用和配套的 `remove_call_out()` 改成已定义的拼法：药炉：`burning2` / `burning3` → 文件里定义的 `buring2` / `buring3`；`do_destroy` → 文件里定义的 `do_destory`。改动：`/d/huanghe/npc/tc_wang.lpc`、`/d/xingxiu/npc/obj/yaolu.lpc`、`/d/xingxiu/obj/yaolu.lpc`。

## 保护任务的商人 `clone/obj/job/job_protect_npc.lpc`：两处笔误让整个文件从来没编译过（2026-10-21，KB 04 §6.29）

`clone/obj/job/protect.h`（保护商人的任务）克隆这个 NPC，但文件有两处笔误：`int baohu(string age)` 的函数体用的是 `arg`（`Undefined variable 'arg'`），而 `init()` 登记的是 `do_baohu`，函数名也对不上；`query->("id")` 多了一个 `->`。改成 `int do_baohu(string arg)` 和 `query("id")`（`if (!player = find_player(...))` 报的 `Illegal LHS` 只是前面语法错误引出来的连锁错误，这种写法本身是对的，没有动）；文件第一次能编译后带出 7 个 `Unused local variable` 警告（`sacrifice`、`exp_rate`、`skill_rate`、`lmt`、`menpai`、`killer`、`kill_num`），按 KB 04 §6.10 删掉。`baohu` / `protect` 两个动词现在有处理函数，任务的商人也第一次能出现。改动：`/clone/obj/job/job_protect_npc.lpc`。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 18 条注册（12 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/d/beijing/npc/duolong.lpc`（`do_jobwith`）、`/d/beijing/obj/kuanglu.lpc`（`do_look`）、`/d/mingjiao/npc/mingjiao_npc.lpc`（`do_qingjiao`）、`/d/quanzhou/npc/gongping-zi.lpc`（`do_bihua`、`do_halt`）、`/d/shenlong/obj/sg_mianzhao.lpc`（`do_open`）、`/d/xiakedao/obj/car.lpc`（`do_hire`）、`/d/xingxiu/obj/box.lpc`（`qing`）、`/d/xingxiu/obj/sanxiao.lpc`（`throw_ob2`）、`/inherit/misc/fboard.lpc`（`do_list`）、`/kungfu/class/huashan/buqun.lpc`（`do_answer`） 等共 12 个文件。最多的函数名：`do_bihua` 3 处、`do_qingjiao` 2 处、`do_halt` 2 处、`do_hire` 2 处、`do_answer` 2 处。没有动（读过）：`/clone/obj/job/job_protect_npc.lpc` 的 `do_baohu`（对象本身编译不过，登记留着，等对象能加载再处理）、`/d/xingxiu/obj/box.lpc` 的 `qing`（不是单独一行的语句（`obj->add_action()`、宏或没有分号的写法））。

## 注册到不存在函数的 `add_action`，第二轮：宏路径父类和静态解析不了的对象（2026-10-21，KB 06 §7.349）

第一轮的静态解析读不了经宏路径继承父类的对象（`#define ROOM STD_DIR "room/room"` 这类定义的正文以另一个宏开头）和它解析不了的继承，这些对象当作 `UNSURE` 没有扫；第二轮修了解析器，重扫并对这些对象在运行时问 `function_exists()`。`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 30 条注册（13 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/clone/misc/naihe/dc_fight.lpc`（`do_outhere`）、`/clone/misc/naihe/other/dc_fight.lpc`（`do_outhere`）、`/d/city/muoult.lpc`（`do_enable`、`do_guo`）、`/d/jueqing/changlang3.lpc`（`do_open`）、`/d/taishan/tingyu.lpc`（`do_exercise`）、`/d/wuguan/cliff2.lpc`（`do_search`）、`/d/wulin/jiulu.lpc`（`do_exercise`）、`/d/wulin/shishe.lpc`（`do_exercise`）、`/d/wulin/tingyu.lpc`（`do_exercise`）、`/d/xingxiu/xueling/exit1.lpc`（`do_ling`） 等共 13 个文件。最多的函数名：`do_exercise` 8 处、`do_outhere` 4 处、`do_enable` 2 处、`give_job` 2 处、`do_cut` 2 处。

## 基类的 `add_action` 登记：处理函数只在后代里定义，基类自己被加载时报错（2026-10-21，KB 06 §7.349）

房间、NPC、公告板这类基类，`init()` 里登记的 `add_action("函数", "动词")` 的函数只由继承它的后代定义；基类对象自己被直接加载（房间可以走进去、NPC 可以克隆）时，访客输入这个动词，驱动报 `*Function for verb 'x' not found.`（第一轮扫描把这些当成“有后代定义，是活的”放过了，`scripts/lpc_verify_handlers.py` 在基类对象上跑 `function_exists()` 才看出来）。登记前加 `if (function_exists("函数", this_object(), 1))`（第三个参数 1：默认 `function_exists()` 把 `protected` / `private` 函数当作没有定义），后代照常登记。共 6 处、1 个文件（`scripts/lpc_fix_dead_add_action.py --guard`）：`/d/bwdh/kantai.lpc`（`do_abandon`、`do_practice`、`do_study`）。

## 对象路径里的 `..`：`new(__DIR__ "../obj/x")` 报 `Read access denied`（2026-10-22，KB 06 §7.351）

`__DIR__` 是当前文件所在目录（带结尾斜杠），`__DIR__ "../obj/x"` 就是 `/d/zhiye/npc/../obj/x`；驱动的 `legal_path()` 不接受带 `..` 的路径，`new()` / `load_object()` 直接抛 `*Read access denied.`（实测，`find_object()` 对它答 0）。走库自己的 `carry_object()` / 房间 `objects` 表的路径，库的基类会先规范化，能用；直接把路径交给 `new()` / `clone_object()` / `load_object()` / `move()` 的不行，调用到那一步才报错。改成规范化后的绝对路径（`scripts/lpc_fix_dotdot_dir.py --direct`）：`/d/wudang/npc/xiaocui.lpc`（`__DIR__ "../obj/nuerxiang"` → `"/d/wudang/obj/nuerxiang"`）。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/chinesed.lpc` ← aoxiangtianji：`chinese_period()`（1 处调用）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 8 个函数没有补（chat_msg_combat 6, inquiry 2）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/d/emei/npc/guide.lpc`:`ask_job_begin`、`/d/emei/npc/guide.lpc`:`ask_job_finish`、`/d/xiakedao/npc/huang.lpc`:`auto_perform`、`/d/xiakedao/npc/laozu.lpc`:`auto_perform`、`/kungfu/class/murong/baichuan.lpc`:`auto_perform`、`/kungfu/class/shenlong/pang.lpc`:`auto_perform`、`/kungfu/class/shenlong/shou.lpc`:`auto_perform`、`/kungfu/class/shenlong/yin.lpc`:`auto_perform`。 另有 3 处函数体被作者整段注释掉（指针没跟着删），是有意关掉的，没动。

## 运行期目录 `log/nosave` 不存在，写日志的 `write_file()` 直接报错（2026-10-22，KB 03 §4.3 补充）

这个库的 1 个文件里有 1 处 `write_file("/log/nosave/...")` / `log_file("nosave/...")`（`static` 改 `nosave` 时连字符串里的日志路径一起改了，原来是 `log/static/`）：`/log/nosave/promotion_log.lpc` 等。压缩包和站点包里没有这个目录，`write_file()` 在目录不存在时抛 `*Wrong permissions for opening file /log/nosave/... for append. "No such file or directory"`，调用它的函数（杀人记录、重启记录、`call` 日志……）当场中断。把 `log/nosave` 记进 `scripts/wasm_keep_dirs.txt`（站点和 pristine 树都按它建空目录）；没有把字符串改回 `static`。证明（`scripts/lpcc_eval.py`，`catch(write_file("/log/nosave/ZZTEST", ...))`，fqyy2 / hy5 / bmxkx2001 的新进程）：补目录前报上面的错误，补后写成功。

## 读不到的留言板：`"/clone/board/x"->foo();` 在 `create()` 里报错（2026-10-22，KB 06 §7.357）

xkx 系的房间在 `setup()` 之后写 `"/clone/board/gaibang_r"->foo();` 来加载留言板（`foo()` 本来就没有定义，只为了触发加载）。这个库没有这个文件，`call_other()` 报 `*call_other() couldn't find object '/clone/board/gaibang_r'`，对象留在内存里、`load_object()` 却抛错：玩家第一次走进房间就看到错误，写在 `create()` 中间的还会切掉后半段。`scripts/lpc_fix_missing_foo.py` 把 3 条单独成行的语句（`/clone/board/builder_b.lpc`、`/clone/board/doctor_b.lpc`、`/clone/board/team_oneb.lpc`；`/newjob/builder/meeting.lpc`、`/newjob/doctor/meeting.lpc`、`/newjob/tiejiang/meeting.lpc`）注释掉并写明原因（别的房间里同样的语句本来就是作者自己注释掉的）。证明和 45 个库的整体加载检查见 KB 06 §7.357。

## `log/` 下的日志子目录没有人建：写日志的 `write_file()` / `log_file()` 报错（2026-10-22，KB 06 §7.358）

这个库的代码往 `log/` 的 2 个子目录写日志：`log/beijing`（`d/beijing/helper.lpc`）、`log/debug`（`d/huanghe/npc/guanjia.h`）。压缩包、`git clone` 和站点包里都没有这些目录（本地启动没有写过它们，`gen_keep_dirs.py` 没记），`write_file()` 对不存在的目录抛 `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"`，调用它的函数在写日志那一行中断，后面的奖励、标志、步骤都没有执行。本库的 `log_file()` 是 `write_file(LOG_DIR + file, text)`，目录不存在就抛同样的错误（实测）。把 `log/beijing`、`log/debug` 记进 `scripts/wasm_keep_dirs.txt`（`scripts/lpc_keep_log_dirs.py`；站点和 pristine 树按它建空目录）。证明（`scripts/lpcc_eval.py`，在 `/adm/daemons` 这类目录下的求值对象里写 `/log/zzdirprobe/...`，新进程）见 KB 06 §7.358 的实测表。

## `(: 函数名 :)` 指针指向本库没有的函数：只含这个指针的行加了注释（2026-10-22，KB 06 §7.355 补充）

`inquiry` / `item_desc` / `chat_msg*` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：用到时（`ask`、`look`、NPC 闲聊）驱动抛 `*Undefined lfun pointer called: 函数名`，这一拍心跳的后半段被跳过。这些函数没有可以补回的来源（别的库同一路径的文件里没有，或者它还要用本库没有的东西），所以 7 个文件里 9 行只含这个指针的行（`(: auto_perform :),` `"心法": (: ask_me :),` `"苏习之": (: ask_su :),`）加了注释，原文保留并写明原因，这一项当作没有这个话题 / 物品 / 闲聊条目（`scripts/lpc_fix_dangling_lfun.py`；`#include` 的文件在库里缺失的对象、指针不在整行上的写法没动）。 前提（`function_exists()`）和加载检查（HEAD 与工作区对比，本库改动的 `.lpc` 文件）的结果见 KB 06 §7.355：没有一个回归。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 145 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）；各派掌门的辈分判断（`name[0..1] == "澄"`）永远不成立；改名官 `zhuce` 的长度检查按字节算，合法的名字一个也过不了。

本库 145 处（50 个文件）：拼名字的赋值 121 处、与汉字常量比较 23 处、改名官的长度检查 1 处。例：`name[0..1]` → `name[0..0]`（`/clone/npc/qiu.lpc:288`）；`name[4..5]` → `name[2..2]`（`/clone/npc/qiu.lpc:288`）；`name[0..3]` → `name[0..1]`（`/d/city/npc/shiye.lpc:130`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 血条 / 表情标题按字节算显示宽度（2026-10-23，KB 06 §7.365）

老档把汉字当两字节：`bar_string[0..(val * N / max) * 2 - 1]` 把「格数」换成字节下标，半格血条在本驱动（按字符算区间）上会整条画满；巫师表情 `edemote` 的 `repeat_string("─", 13 - (strlen(emotion) / 2))` 也会少减汉字宽度。`scripts/lpc_fix_display_pad.py`：去掉 CJK 血条 / 空白条上的 `* 2`（`jings`/`qis` 赋值和 `blank_string3[0..(23-a)]` 的 23→11 一并改），表情标题去掉 `/ 2`；ASCII 空格的 `none_string` / `empty_string` 仍保留 `* 2`（一格两个空格）。本库 7 处（1 个文件）。证明（`lpcc_eval.py` hhsj）：`tribar_graph(6,9,12)` 在 HEAD 画出整条 12 个■，改后为 6 个■+3 个□；麻将 `strlen(tempB)/2` 是两字符牌码，未改。


## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（2026-11-09，ARMOR→/std/armor 薄别名 §6.15）

`globals.h` 将 `ARMOR` 定为 `/std/armor` 而文件缺失（`armor.h` 另有 `/inherit/armor/armor`）。薄别名 `std/armor.lpc` → `inherit "/inherit/armor/armor"`。证明：`ruanwei-jia` 等 HEAD FAIL → PASS。

## DAEMON + cmd_m（2026-11-09，KB 04 §6.15/§6.16）

`globals.h` 里 `DAEMON` 只写在注释块中，编译期仍未定义；`/std/cmd_m` 文件也缺。补活的 `#define DAEMON "/std/cmd_m"`，从手足 shzs 收养 `cmd_m.lpc` 与 `include/uid.h`。证明：HEAD 0/5 → 3 PASS（`cmd_m`/`pingd`/`pingtcp`）；`userid`/`telnetd` 另缺 `priv.h`/`member_group` 等。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40066。`scripts/play_login.py` 注册并执行 `look`/`quit`，驱动 stdout 与 `debug.log` 无新增错误/警告（work/log/debug.log 含 2002 年历史存档日志，本次实时测试新增 0 行）。本轮无新编程缺陷。

## 注册队列目录 `/queue` 补全（2026-11-15，KB 06 §7.384）

`adm/daemons/regid.lpc` 直接向 `/queue/register` 调用 `write_file()` 而无 `assure_file()`，未追踪空目录在干净环境抛 `*Wrong permissions ... No such file or directory`。`scripts/wasm_keep_dirs.txt` 补齐 `queue`。`lpcc_eval.py` `/queue/zztest` 修前 FAIL → 修后 `ZZRES=1` PASS；`play_boot.sh` clean。

## 缺文件两步 `read_file()` 保护修复（2026-11-15，KB 06 §7.387）

- 修复 `cmds/std/app.lpc`（`main()`）：`/log/nosave/promotion_log.lpc` 未生成时 `read_file()` 返回 `0`，直接执行 `explode(file, "\n")` 会抛出 `*Bad argument 1 to explode()`；用 `if (stringp(file))` 包裹截尾重放逻辑。
- 验证：`lpcc_eval.py` `load_object("/cmds/std/app")` `PASS`（`ZZ_shenzhou=0`）。

## `sefun::cat()` 缺文件与目录保护修复（2026-11-15，KB 06 §7.388）

- `adm/simul_efun/message.lpc` 中的 `cat()` 未对其 `read_file()` 返回值判空（存在前置 `seteuid()`、`file_size()` 上限、`SECURITY_D->valid_read()` 或局部变量赋值，因而绕过了早期的裸体正则），缺失文件、目录或不可读时返回 `0` 并送入 `write()` / `receive()`；已通过 `scripts/lpc_fix_cat_unchecked.py --apply` 补全 `|| ""` 保护。
- 验证：`lpcc_eval.py` 缺失文件/目录 `cat()` 探针加载通过（`ZZT e1=0 e2=0`，无非字符串送入 `receive_message()`），`scripts/lpc_fix_cat_unchecked.py` 幂等复扫剩余 0。

## `sefun::read_file()` 补全 `varargs` 声明（2026-11-15，KB 06 §7.389）

- `adm/simul_efun/message.lpc` 中的 `read_file(string file, int lines, int line)` 虽已透传三参，但缺少 `varargs` 修饰符；已统一补齐 `varargs` 声明，与全语料 `varargs string read_file(string, int, int)` 接口对齐。
- 验证：`lpcc_eval.py` 通过 1/2/3 参测试（`a_len=1907 a2_len=1888 b_len=25 c_is0=1 more=1 lang1=1 lang2=1`），`lpc_format_changed.py` 零重排，并经 `play_boot.sh` + `play_stop.sh`（port 49307）启动验证通过。

## Auto_Dianxue_Success_Or_Not 原型返回类型（2026-11-16）

- `kungfu/skill/th_jianzhi_auto_dianxue_success_calculation.h` 与 `yuxiao-jian/jianzhi.lpc` 的原型写成 `void`，而定义和调用方（`n_Dianxue_Success_Or_Not = Auto_Dianxue_Success_Or_Not(...)`）都是 `int`，编译告警 `Previous function prototype ... does not match current function in return type ( void vs int )`。原型改为 `int`，`lpc_warnings.py` 重扫该告警消失。

## 编译警告清理（2026-11-19，KB 04 §6.10）

- 通过 `scripts/lpc_warnings.py shenzhou --fix` 清理全部剩余 `Illegal to declare nosave function.` 与未使用局部变量警告：
  - `adm/daemons/network/pingd.lpc`、`adm/daemons/network/pingtcp.lpc` 及 `u/karlopex/backup/adm/daemons/network/{pingd,pingtcp}.lpc`：`strip_callout()` 原 `nosave` 改为 `protected`；
  - `adm/daemons/network/userid.lpc` 与 `u/karlopex/backup/adm/daemons/network/userid.lpc`（`query_userid()`）：删去未使用的局部变量 `tmp`。
- 验证：`scripts/lpc_audit_removed_locals.py` 检查 0 误删，`lpcc_eval.py` 验证 `pingd`/`pingtcp` 编译加载通过且 `Illegal to declare nosave` 警告清零（`head_warn=True -> tree_warn=False`）；`play_boot.sh` + `play_stop.sh`（端口 `40066`）启动与停止正常。

## `family` 映射未判空索引修复（2026-11-19，KB 05 §7.30）

- 通过 `scripts/lpc_fix_family_guard.py --apply` 为 `4` 个 `.h`（`/kungfu/class/shaolin/cheng.h`、`/kungfu/class/shaolin/dao.h`、`/kungfu/class/shaolin/hui.h`、`/kungfu/class/shaolin/qing.h`） 中未判空直接索引 `["family_name"]`/`["generation"]` 的 `query("family")` 局部变量补充 `if (!mapp(...)) ... = ([ ]);` 防护，避免无门派玩家触发 `*Value being indexed is zero.`。
- 验证：全语料相关含头文件 `.lpc` 宿主与修改后 `.lpc` 共 `1,247` 目标经 `lpcc` 差分编译全部通过（`regressions=0`）；代表实测 `hy2002` `kunlun-zhang->valid_learn`、`bixiecanyang` `cheng.h`、`bxsj` `pfm_control.h` 均由 `--head` `*Value being indexed is zero.` 转为 `err=0`；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。

## `/cmds/` `call_out` 回调误用 `this_player()` 修复（2026-11-19，KB 06 §7.395）

- `cmds/std/block.lpc` 与 `cmds/skill/defense.lpc` 的 `call_out("cost", 3)` 未传入 `me` 且 `cost()` 内调 `this_player()` 致 3 秒后崩溃；均传参 `me` 并补充 `objectp(me)`（`block` 含 `objectp(env)`）守卫（保留原混合行尾）。
- 验证：`29/29` 目标文件 `lpcc` 编译通过；`lpcc_eval.py` 代表实测（`bmxkx2001 block`、`shenzhou defense`、`shenmo jbless`、`kxkj1 perform` `busy_after=1->0`、`xajdxyj exercise/meditate`、`xjcq2000 wash` `times=0->1`）均由 `--head` 运行时崩溃转为 `err=0`；`lpc_format_changed.py` `0` 重排；`scripts/lint.py`（新增 `cmd-callout-this-player`，共 `67` 条规则）`0` 错误零告警；`10` 馆代表实机 `play_boot.sh`+`play_stop.sh`（端口 `47411..47420`）均正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/d/qilian/aili3.lpc`、`/d/xingxiu/npc/xxshouwei.lpc`（共 `2` 个文件） 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## 峨嵋墓室 `tomb.lpc` / `tomb2.lpc` 编译语法崩溃修复（2026-11-20，KB 06 §7.402）

- 修复 `d/emei/npc/obj/` `1` 组 `tomb.lpc` 与 `tomb2.lpc`（合计 `2` 文件）：`tomb.lpc` 中 `load_object(__DIR__ "tomb2")\n)\n{` 与 `close_tomb()` 的 `load_object("d/emei/tomb2";` 导致 `syntax error, unexpected ')'` 无法加载，统一改为 `object room = load_object(__DIR__ "tomb2");`；并移除同目录 `tomb2.lpc` 第 `76` 行导致 `syntax error, unexpected '/'` 的孤立 `* /`。
- 验证：`lpcc_eval.py` 全量编译加载每处 `tomb`/`tomb2` 并实测 `t->set("tomb_door", 1); t->close_tomb();` 均返回 `door=0 short2=墓室` 且零警告；`lpc_format_changed.py --apply` 零重排；`scripts/lint.py`（新增 `malformed-load-object` 规则，共 `73` 条）与 `--fast` 零错误零告警；`play_boot.sh`+`play_stop.sh` 实机启动干净且 `ZERO_DRIVERS`。

## 八卦刀 `/d/mingjiao/skill/bagua-dao.lpc` 映射缺逗号、重复函数及 0 级 `query_action()` 返回空值修复（2026-11-20，KB 06 §7.405）

- 修复 `/d/mingjiao/skill/bagua-dao.lpc` 三处缺陷：补全 `mapping *action` 中 `"dodge": 15`、`"parry": 15`、`"damage": 20` 缺失的逗号（消除 `syntax error, unexpected L_STRING` / `';'`）；删除紧邻重复粘贴的第二个 `query_skill_name(int level)` 定义；将 `query_action()` 中 `level > action[i - 1]["lvl"]` 改为 `>=` 并追加 `if (sizeof(action)) return action[0];` 兜底，避免 0 级调用返回 `0` 导致战斗索引 `*Value being indexed is zero.`。
- 验证：`lpcc_eval.py` 实测由 `--head` 编译失败/0 级报错转为成功加载并执行 `query_skill_name(0)`、`valid_enable("blade")` 与 `query_action()`（`sname=八卦刀 ve=1 act_name=八卦刀`，零警告零错误）；`lpc_format_changed.py --apply` 零重排；`scripts/lint.py`（新增 `missing-mapping-comma` 规则，共 `76` 条）与 `--fast` 零错误零告警；`play_boot.sh`+`play_stop.sh` 实机启动干净且 `ZERO_DRIVERS`。

## 归云庄/古墓后堂 `/d/taihu/gumu/houtang.lpc` 未闭合 `item_desc` 字符串修复（2026-11-20，KB 06 §7.406）

- 修复 `/d/taihu/gumu/houtang.lpc`：`set("item_desc", ([ ... ]));` 中 `"hua1"` 与 `"hua2"` 两处多行字符串缺少闭合双引号及逗号（致 `syntax error, unexpected L_IDENTIFIER` 与 `Illegal character '\'` 无法编译），补全闭合双引号与 `",` 分隔（保留原有 tab 缩进未重排）。
- 验证：`lpcc_eval.py` 实测由 `--head` 编译失败转为成功加载且 `short=后堂 h1=105 h2=44`，零警告零错误；`lpc_format_changed.py --apply` 通过（`errors: 0`）；`scripts/lint.py`（新增 `unclosed-mapping-string` 规则，共 `77` 条）与 `--fast` 零错误零告警；`play_boot.sh`+`play_stop.sh` 实机启动干净且 `ZERO_DRIVERS`。

## 黑木崖 `/d/heimuya/basket.lpc` 继承错误与缺失 `check_trigger()` 修复（2026-11-20，KB 06 §7.407）

- 修复 `/d/heimuya/basket.lpc`（由 `blifftop.lpc` 与 `cliff.lpc` `enter` 出口接入）：原档误声明 `inherit ITEM;` 且缺少 `check_trigger()`（致 `Undefined function check_trigger` 与 `Unable to find the inherited function 'reset'` 无法加载），同时 `arrive()` 出口指向不存在的 `__DIR__ "clifftop"`；改为 `inherit ROOM;`、补全匹配 `on_basket()`/`close_passage()` 的 `void check_trigger()` 声明与实现，并将 `arrive()` 出口修正为 `__DIR__ "blifftop"`。
- 验证：`lpcc_eval.py` 实测由 `--head` 编译失败转为成功加载且完整跑通 `check_trigger()` -> `on_basket()` -> `arrive()` -> `close_passage()`（`short=大竹篓 yt1=1 out=/d/heimuya/blifftop top=/d/heimuya/blifftop ("崖顶") yt2=0`，零警告零错误）；`lpc_format_changed.py --apply` 零重排；`scripts/lint.py`（新增 `basket-missing-check-trigger` 规则，共 `78` 条）与 `--fast` 零错误零告警；`play_boot.sh`+`play_stop.sh` 实机启动干净且 `ZERO_DRIVERS`。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/clone/npc/obj/xbiaoche.lpc`、`/cmds/std/hit.lpc`、`/d/beijing/npc/obj/gfbiaoche.lpc`、`/d/bwdh/kantai.old.h`、`/d/dali/obj/shedu.lpc` 等共 `24` 个文件 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/d/lingjiu/biguan.lpc`、`/d/lingjiu/dating.lpc`、`/d/xiakedao/npc/daozhu1.lpc`、`/d/xingxiu/riyuedong.lpc`（共 `4` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-21 颜色宏字串缺失闭合引号修复（KB 04 §6.43）

- 修复 `/newjob/tiejiang/datiefang3.lpc` 第 `12` 行 `set("short", HIC"打铁室NOR);` 缺失的 `NOR` 前闭合引号。
- 验证：`lpc_format_changed.py --apply` 确认全批 `20` 份文件零重排且保留原行尾；`lpcc_eval.py` 实测 `20/20` 目标全数干净加载 `PASS`（`haiyang2`/`hy5`/`sje`/`shenzhou`/`tianxiawuxue`/`shenmo`/`kxkj` 等均由 `--head` 编译报错转为 `ok=1`）；`scripts/lint.py`（新增规则 #100 `unclosed-color-nor-quote`，`KB 04 §6.43`）通过 `8/8` `HEAD` 正例、`3/3` 反例、`--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`9` 馆代表（`haiyang2`/`hy5`/`hhsj`/`kxkj`/`shenmo`/`shenzhou`/`sje`/`tianxiawuxue`/`wxddym`，端口 `47512..47520`）通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-21 同行相邻 LPC 函数调用缺少分号 `;` 与连带缺号截断修复（KB 04 §6.48）

- 修复 `/clone/board/shuyuan_b.lpc:7-8` 中 `set_name(...) set("location", ...);`、`set("board_id", "towiz_b") set("long", ...) setup();` 三处缺少分号导致的编译阻断（保留 LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对本批格式化目标完成排版（`2` 份 `girl.lpc` 与 `wqfy` `2` 份均 `0` 错误，其余历史未格式化文件保持 `KEEP` 与原 CRLF/LF 行尾）；`lpcc_eval.py` 实测全批 `28` 份文件全部消除原 `syntax error, unexpected L_DEFINED_NAME` 与连带编译报错（`27/28` 成功 `load_object` `PASS`；`shenmo` `/sjsh/u/stey/u/cnd/shushan/npc/linyueru` 编译与 `create()` 通过并推进至既有缺失携带物 `/d/obj/weapon/whip/qingfeng`）；`scripts/lint.py`（新增规则 #107 `missing-call-semicolon`）通过 `16/16` `HEAD` 正例、`osb/obj/lib/qtyper.lpc` 与 `7/7` 反例，`--rule missing-call-semicolon --all --jobs 8`、`--changed HEAD` 与 `--fast`（`107` 条规则）均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；全部 `24` 馆（端口 `47571..47594`）均通过 `play_boot.sh`+`play_stop.sh` 启动测试且 `ZERO_DRIVERS`。

## 2026-11-23 `yaolu.lpc`/`gaolao1.lpc` 错路径 `#include` 与语法阻断修复（KB 04 §6.62）

- 清理 `/d/xiakedao/npc/gaolao1.lpc` 重复内联 `init()`/`greeting()`（含错误 `fight_obj()`）并将 `#include "/d/xiakedao/npc/zhanglao.lpc"` 修正为 `zhanglao.h`（全批保留纯 LF 行尾）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc --batch` 全批 `7` 馆 `15` 文件零错零告警 `PASS`；`lpcc_eval.py`（`xkx2000zxb` `4/4`）由 `--head` 报错转为 `PASS`；`scripts/lint.py`（新增规则 #123 `xkx-include-syntax-blockers`，共 123 条）`--changed HEAD` 与 `--fast` 零错零告警；全部 `7` 馆 `play_boot.sh`+`play_stop.sh`（端口 `47731..47737`）均通过且 `ZERO_DRIVERS`。

## 2026-11-23 `cmds/adm/rstbkup.lpc` 折行 `#endif` 修复（KB 04 §6.68）

- 拆回 `/cmds/adm/rstbkup.lpc:9` 挤在同一行的 `#define`/`#endif`/`inherit` 换行（保留原 LF 行尾与格式状态）。
- 验证：`lpc_format_changed.py` `0` 重排；`lpcc --batch` 零错零告警 `PASS`；`scripts/lint.py`（规则 #129 `xkx-rstbkup-xunbu-xuanci`，共 129 条）`--changed HEAD` 与 `--fast` 零错零告警；`play_boot.sh`+`play_stop.sh`（端口 `47803`）通过且 `ZERO_DRIVERS`。

## 2026-11-24 `pantao`/`bangjob200000`/`hetaichong`/`haishui3`/`yaoshui.h` 编译阻断修复（KB 04 §6.81）

- 修复 `/clone/gift/pantao.lpc:38` 缺失分号、`d/huanghe/bangjob/bangjob200000.lpc:96` 重复 `]),`、`/kungfu/class/kunlun/hetaichong.lpc:99` 未闭合引号（并从初始提交 `b32bcb881b4` 恢复被误插空格的第 `103..186` 行、还原 `ask_me`/`ask_su`/`ask_ding` 三条 `inquiry` 函数指针并清理 `ask_su()` 未用局部 `ob`），以及 `/d/shaolin/{,shaolin/}haishui3.lpc:5` 缺前导 `/` 与黏连 `inherit ROOM;`、`/d/shaolin/npc/yaoshui.h` 黏连 `#include <ansi.h>int do_yao();`、缺右括号与 `3` 处未用局部（保留各文件原 CRLF/LF 行尾）。
- 验证：`lpc_audit_removed_locals.py HEAD` `0` 待看；`lpc_format_changed.py` `0` 错误；`lpcc --batch` `5/5 PASS` 零错零告警；`lpcc_eval.py` `5/5` 由 `--head` 编译报错转为 `PASS`；`scripts/lint.py`（新增规则 #142 `shenzhou-syntax-include-blockers`，共 142 条）`--changed HEAD` 与 `--fast` 零错零告警；`play_boot.sh`+`play_stop.sh`（端口 `47841`）通过且 `ZERO_DRIVERS`。

## 2026-11-28 大小还丹 `do_put()` 裸 `put` 崩溃修复（KB 06 §7.426）

- 修复 `clone/drug/dahuan-dan.lpc`、`clone/drug/xiaohuan-dan.lpc` 的 `do_put()` 在未判空 `arg1` 前直接调用 `present(arg1, this_player())`，导致携带丹药输入裸 `put` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (arg1 && present(arg1, this_player()) == this_object())`（`huan-dan-do-put-null-arg`）。

- **2026-11-28（KB 06 §7.433）**：修复试剑山庄（`sjsz*`）18 份文件（24 处，含 `gamble_room.lpc` `do_bet()`、`control.lpc` `do_assign()`、`walkie-talkie.lpc` `do_set()`/`do_turn()`）未判空 `arg` 即调用 `sscanf(arg, ...)`，补齐 `!arg ||` 判空保护，防止裸 `bet`/`assign`/`init`/`turn` 触发 `*Bad argument 1 to sscanf` 崩溃。

- **2026-11-28（KB 06 §7.435）**：修复 `/clone/drug/pldan.lpc`、`/clone/gongxian/pldan.lpc` 破立丹 `do_ebl(string argg)` 未判空 `argg` 即调用 `sscanf(argg, ...)` 的裸 `enter` 崩溃，在 `sscanf()` 前补齐 `if (!argg) return notify_fail(...);`。

- **2026-11-28（KB 06 §7.443）**：修复舍身崖 `/d/emei/ddddd.lpc`、`/d/wudang/sheshenya.lpc` `do_push(string who)` 在 `if (!who)` 前误调 `present(who, environment(me))` 导致的裸 `push` 崩溃，将 `if (!who)` 提前至 `present()` 之前。

- **2026-11-28（KB 06 §7.445）**：修复木人/铜人 `/d/shaolin/npc/tong-ren.lpc`、`/d/shaolin/shaolin/npc/tong-ren.lpc`、`/d/taihu/npc/mu-ren.lpc`、`/d/wuguan/npc/mu-ren.lpc`、`/d/xueshan/npc/mu-ren.lpc` `do_kill(string arg)` 未判空 `arg` 即调用 `present(arg, environment(me))` 的裸 `kill` 崩溃，补齐 `!arg ||` 判空保护。

### 2026-11-29 峨眉睹光台 `duguang2.lpc` `do_push()` 裸指令空参修复（§7.443）
- 修复 `/d/emei/duguang2.lpc` 中 `do_push(string who)` 在 `if (!who)` 之前调用 `present(who, environment(me))` 导致裸输 `push` 触发 `*Bad argument 1 to present()` 的运行期报错；将 `if (!who) return notify_fail(...);` 提前到 `present()` 之前。

### 2026-11-29 单正 `clone/npc/shan.lpc` `do_sue()` 裸指令空参修复（§7.450）
- 修复 `/clone/npc/shan.lpc` 中 `do_sue(string arg)` 未判空直接调用 `find_player(arg)` 导致裸输 `sue` 触发 `*Bad argument 1 to find_player()` 的运行期报错；前置 `if (!arg) return notify_fail("你要告谁？\n");` 使其安全返回提示。
## 深度功能测试（2026-11-29 Readiness Pass Wave 11）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=2`、`relogin=in:0`）。
- **实机漫游、可达地图与指令集**：`play_walk_probe.py --moves 30` 遍历 13 间房、0 异常；`lpc_reach_census.py --load --dead` 175/175 房间、30/30 对象、0 死出口；`lpc_load_census.py --cmds` 150/151 通过（余下 `cmds/wiz/hell.lpc` 缺 `/u/huaishi/teamlist.h`）。本轮未发现新增代码缺陷。

### 2026-11-30 跨库同源修复（Readiness Pass 2 Wave 9）

- 同步修复 `cmds/*/chkemote.lpc` 未对 `point["target"]` 判空即调用 `replace_string()` 导致的运行时崩溃（规则 `#243` / KB 06 §7.461）。

### 2026-12-01 深度功能测试（Readiness Pass 2 Wave 11：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick`：`169` 条玩家指令实机扫测，`0` 控制台/屏幕运行错误。
- `play_sweep_many.py --probe combat`：`1` 个目标实机战斗探针，`0` 错误。

## 跨馆同源修复（2026-12-01，Readiness Pass 3 Wave 1）

- 同步 Pass 3 巫师指令总清扫：`cmds/*/alarm.lpc` 补 `if (!obj)` 守护（KB 06 §7.463 / Rule #245）；`cmds/*/award.lpc` 补 `return notify_fail(...)`（KB 06 §7.464 / Rule #246）。

### 深度功能测试（2026-12-01，Readiness Pass 3 Wave 2 跨馆巫师/拍卖指令总清扫）

- 同步修复 `cmds/imm/mv.lpc` 缺失 `file_size(src) == -1` 检查导致 `rename(src, dst)` 抛出 `lstat failed` 的问题（KB 06 §7.466 / Rule #248 `mv-missing-src-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 6 跨馆 `dbxframe`/`aband` 总清扫）

- 同步修复 `cmds/debug/dbxframe.lpc` 将 `int main(string str)` 改为 `int main(object me, string str)` 并保护 `mapp(frame)`（KB 06 §7.468 / Rule #250 `dbxframe-missing-me-param`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 8 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`298v/0err(norobot)`）：clean (300-char ENAMETOOLONG only)。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/adm/clone.lpc`、`cmds/imm/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

## Readiness C2 Wave 12 深度复测（2026-12-20）

- `play_survey.py --relogin`：`in`（`13` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`23` 房间 / `50` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：`164` 行 / `168` 动词，`4` 项 `needed-escape`、`2` 项 `stuck-reconnect`（`bbs`/`clear`）及 `1` 项 `connection-closed`（`qiut` 退出别名），`0` 运行期错误。
- `lpc_reach_census.py`：`175` 房间 / `30` 对象 / `0` 死出口（起点 `/d/beijing/tianqiao`）。
- `lpc_warnings.py`：`12604` 编译通过 / `163` 失败；`2` 条警告全部位于不可编译文件（`0` 独立警告）。
- 结论：clean，无源码改动。
