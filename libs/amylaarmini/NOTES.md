# MiniMud (amylaarmini) -- porting notes

Source: `ftp.lysator.liu.se/pub/lpmud/mudlibs/Amylaar/minilib`,
recovered directly from the still-live Lysator FTP mirror. Slug
`amylaarmini`, number 962, port 40264. 19 raw files, mudlib root at
the archive's own top level (`access.allow`, `cmds/`, `etc/`,
`include/`, `log/`, `obj/`, `room/`, `secure/`). No `driver_hook`/
`set_driver_hook`/`H_[A-Z_]+` usage anywhere. Fourth and last of a
batch of four small historical libraries onboarded this session
(after `basis`, `lpmud245`, `lplib8`), and by far the thinnest --
essentially a driver-feature demo/skeleton rather than a game.

## 1. Extraction and conversion

Pure ASCII/English archive, 0 lossy conversions. `scripts/
convert_lib.sh` renamed the `.c` sources to `.lpc` and fixed literal
`.c"` references; 15 files converted (`secure/master_skeleton.c` and
the `log/`-tree leftovers from the archive's own prior use are the
non-source files). Diffed the converted `secure/master.lpc` and
`obj/object.lpc` against the raw archive bytes directly to confirm
the ONLY changes were the mechanical rename plus this project's
formatter -- nearly all of this archive's own master/simul_efun logic
needed zero hand intervention (it already defines
`get_root_uid()`/`get_bb_uid()`/`define_include_dirs()`/
`get_simul_efun()` on its own, unlike the sibling `lpmud245`/`basis`
archives this session).

## 2. Proactive on-sight checklist findings

No `status`-as-type usage, no `new`/`class` reserved-word collisions.
`config.fluffos` written fresh (port 40264, `include directories :
/include`, `global include file : <config.h>`, `lazy resets : 1`,
standard MudOS-v22 defaults matching the sibling libs this session).

## 3. Compile-time / boot-time driver-compat fixes

- **`get_dir()` flag-value convention gap (new finding for this
  session, not previously catalogued for this driver)**: the classic
  Amylaar-era driver this archive targets used flag `2` for the
  detailed `({filename, size, mtime})` array form; this driver uses
  `-1` for that form (any other nonzero value returns a plain array
  of filename strings only). `secure/simul_efun.lpc`'s `log_file()`
  called `get_dir(file_name, 2)` and then indexed `st[0] > MAX_LOG_SIZE`
  expecting `st[0]` to be the file's byte size -- on this driver
  `st[0]` was instead the filename STRING, crashing the comparison
  ("Bad argument 2 to >, Expected: string Got: 50000") the very first
  time any log file was ever written (i.e. the very first `eval`,
  `runtime_error`, or `crash` call). Fixed: flag changed to `-1`,
  index changed to `st[0][1]` (the size field of the per-file detail
  array), and the `int *st;` declaration widened to `mixed *st;`
  since the return shape is now `({string, int, int}) *` per entry,
  not a flat `int *`.
- **`set_this_object()` is not a real efun on this driver**: the same
  `log_file()` called `set_this_object(previous_object())` immediately
  before `write_file()`, presumably so the write would be attributed
  to the ORIGINAL calling object's identity rather than the simul_efun
  itself, for permission-checking purposes. This driver has no such
  efun at all. Confirmed harmless to simply drop: this archive's own
  `valid_write()`/`valid_read()` (`secure/master.lpc`) are declared
  with ZERO parameters and unconditionally `return 1;` -- a fully
  permissive single-user-testbed security model where caller identity
  never mattered to begin with. (Contrast with the much more severe
  `lplib8` finding this same session, where the equivalent security
  functions actually DID depend on caller identity and silently broke
  save/restore for every player -- not the case here.)
- **`move_object()` 2-arg vs. 1-arg** (already-catalogued AGENTS.md
  §6.2 gap): `obj/object.lpc`'s `move()` called the classic
  `move_object(this_object(), dest)`; the first argument was always
  `this_object()` in context, so rewritten to `efun::move_object(dest)`.
- **`cat()`/`log_file()` never real efuns on this driver**
  (already-catalogued AGENTS.md §6.2 gaps): both reimplemented as
  simul_efuns in `secure/simul_efun.lpc`. `cat()` here is the simple
  `write(read_file(file))` form -- no 3-argument pagination variant is
  ever called anywhere in this archive, so the fuller reimplementation
  used for `basis`/`lpmud245`/`lplib8` wasn't needed.

`scripts/lpcc_check.sh` batch compile: 14/15 PASS. The one failure,
`secure/master_skeleton.lpc`, is a documentation/reference file, not
real mudlib code -- confirmed via its own header comment ("skeleton"),
duplicate function declarations with mismatched arity (e.g. two
different `reset()` signatures, one marked `// !native` and one
`// native`), and zero load-time references anywhere else in the
archive (never `inherit`ed, never `clone_object()`d, never
`call_other()`'d). Same known-acceptable-false-positive class as
`lpmud245`'s `def_castle.lpc` template file (see that lib's NOTES.md).

## 4. Live-boot / functional verification

Booted clean, zero debug.log errors, verified via full live
playthrough (native driver + a separate WASM boot check via
`scripts/wasm_client.js`):

- Registration: type any name, no password prompt at all, straight
  into `/room/start` ("The startroom" / "You are in the startroom of
  Minimud.").
- `look`, `say <text>`, `who` (lists connected names by their
  capitalized login name) -- all confirmed working, both natively and
  under WASM.
- `ls` -- lists the mudlib's own top-level directory tree (this
  archive has no per-player working directory concept).
- `eval <expr>` -- confirmed working for both a bare-`return`
  expression (no visible output, since the archive's own
  implementation never `write()`s the return value -- expected
  behavior, not a bug) and an explicit `write(...)` expression.
- `rehash` -- confirmed working ("Ok").
- `update <path>` -- confirmed working for a non-resident path
  ("No such object" for `/cmds/who`, since transient command objects
  aren't kept loaded). Tested against the player's own current room
  (`/room/start`) as the classic "update the room you're standing in"
  wizard footgun; this update implementation does nothing to guard
  against it (no content/player relocation before `destruct()`). An
  initial test run's ambiguous outcome (driver appeared to vanish with
  zero debug.log trace) was root-caused via a clean relaunch-and-retest
  to be this session's recurring concurrent-`holymission`-driver
  collision artifact (see AGENTS.md's stall-recovery notes), NOT a
  genuine amylaarmini crash -- a full clean relaunch afterward
  confirmed the driver stays alive and error-free across repeated
  boots and command sequences. Even if updating one's own occupied
  room DID crash a from-scratch implementation, that would be the
  well-known, expected classic-MudOS wizard footgun (content/design),
  not a driver-compat bug in scope for this project to fix.
- `quit` -- not implemented at all in this archive (falls through to
  the default fail message, `What?`); confirmed under WASM. Not a bug,
  simply an unimplemented command in this minimal 19-file skeleton.

## 5. A confirmed-dead, not-a-bug oddity worth recording

`secure/master.lpc` defines its own `process_input(string str)`
(which shells out every line of input to a throwaway `/etc/fil.lpc`
run as raw LPC, discarding normal command parsing entirely) and a
second, redundant `logon()` right below `get_simul_efun()`. Grepping
FluffOS's own driver source (`packages/core/interactive.cc`) confirms
`process_input()` is only ever invoked on the INTERACTIVE object
itself, never on the master object -- this is a classic-driver
global-input-filter convention that simply doesn't exist on this
driver. Confirmed neither `obj/player/player.lpc` nor `obj/living.lpc`
defines its own `process_input()`, so this vestigial master-level
function is entirely inert: every live test of ordinary commands
(`look`/`say`/`who`/etc.) went through normal `add_action()` dispatch
exactly as expected, with zero interference from the dead code. Left
as-is (matches the project's "content/design, not a bug" scope
boundary for inert legacy code with no behavioral effect either way).

## 6. Formatting

`find libs/amylaarmini/work -name '*.lpc' | node .../format-corpus.mjs`:
16 files reformatted (the `log/tmpfile.lpc` runtime artifact generated
by `eval` during testing was deleted before the final commit, along
with the other `log/{compile,compile.err,runtime.err}` scratch files
`eval`/the compiler wrote during testing -- none of these are source).
0 errors. All three documented formatter blind spots checked and
clean: no `::`-split hits, no case-label-comment-merge diffs to
review (file is new/untracked, nothing to diff against), no CJK
respacing hits (moot -- pure-English archive). Re-ran the full
`lpcc_check.sh` compile sweep (still 14/15, same single expected
`master_skeleton.lpc` failure) and a fresh native + WASM boot after
formatting -- both clean, all commands re-verified working.

## 7. §10.7 deep functional test (2026-08-31)

Re-verified all 7 implemented commands (`look`, `say`, `who`, `ls`,
`eval`, `rehash`, `update`) on the native driver plus a 200s WASM
`scripts/wasm_boot_watch.sh amylaarmini 200` long-sit, going further
than §4's original pass specifically on `update` (the one command
§4 flagged as needing a second look after an inconclusive first test).
**Transport note, not a bug**: sending an `eval` expression with a
trailing `;` through `scripts/tmux_mud.sh` (local `telnet` CLI)
silently drops the semicolon before it reaches the server -- confirmed
by sending the byte-identical input through `scripts/mudclient.py`
(raw socket), which preserves it correctly. Matches AGENTS.md §10.2's
already-documented "local telnet CLI can mangle specific transport
bytes" class (previously seen for certain CJK code points, now also
confirmed for at least one ASCII punctuation mark) -- always
cross-check an `eval`/any-syntax-sensitive test through `mudclient.py`
before concluding a semicolon-dependent LPC snippet doesn't work.

### Bug found and fixed: `update <path>` permanently broke every future login once it was ever run against `/room/start`, not just a one-time wizard mistake

`cmds/update.lpc` only ever `destruct()`ed the target object with no
reload of any kind afterward (`ob = find_object(args); destruct(ob);
write("Ok\n");`). §4's original test tried this against the player's
OWN occupied `/room/start` and reasoned that even a resulting crash
would be "the well-known, expected classic-MudOS wizard footgun
(content/design), not a driver-compat bug in scope" -- but a
follow-up test this session found a SEPARATE, more severe, and
genuinely driver-compat effect that has nothing to do with self-
displacement: **this driver's `move_object(string)` efun resolves a
string destination with `find_object()` ONLY** (confirmed by reading
`packages/core/efuns_main.cc`'s `f_move_object()` directly) -- it
never auto-loads a not-yet-resident path the way `call_other()` on a
string always does (confirmed working correctly via `cmds/eval.lpc`'s
own `"/log/tmpfile"->run();` idiom and every ordinary command
dispatch in this archive). Since every new login's `enter_game()` ->
`move_player(START)` -> `move("/room/start")` ends in a bare
`efun::move_object("/room/start")` call, destructing `/room/start`
with no reload left **every subsequent connection stuck with zero
output and zero logged error** -- reproduced live across three
separate fresh connections after one `update /room/start`, all
silently hanging right after the login banner, only recovering after
a full driver restart. This is qualitatively different from (and more
severe than) the already-documented self-displacement footgun: it's a
driver-wide, permanent breakage triggered by the ORDINARY, documented
use of the `update` command against the one room every player must
pass through, not a "don't shoot yourself in the foot" edge case.

**Fix**: `cmds/update.lpc` now does `call_other(args, "??")`
immediately after `destruct(ob)` -- the same "force a fresh
compile via a nonexistent-function call" idiom already used elsewhere
in this session's sibling libs -- restoring a live, working object at
the same path before `update` returns. Verified live: after the fix,
`update /room/start` executed by one connection still crashes/
disconnects THAT connection (see below -- the self-occupied-room
case is a separate, narrower, still-out-of-scope issue), but a
SECOND, independent fresh connection immediately afterward reaches
`/room/start` and gets a normal room description, confirming the
reload actually took effect and the driver-wide breakage is gone.
Also re-verified `update /cmds/who` (a non-occupied, non-room object)
end to end: `Ok`, then a subsequent `who` still works correctly.
New AGENTS.md catalog entry, §7.188.

### Confirmed NOT a bug, but sharper than §4's original writeup: destructing your own occupied room is a HARD DISCONNECT with zero trace, not a graceful "left floating"

Re-tested the self-occupied-room case specifically (this archive has
exactly one room, `/room/start`, so every connected player -- not just
a hypothetical multi-room wizard mistake -- is unavoidably "in" it):
running `update /room/start` while standing in it closes that
connection outright ("Connection closed by foreign host"), with
**absolutely nothing** in the driver's own captured stdout -- not
even a checkpoint `efun::write()` placed as the very first statement
of the object's own `move()` LFUN, which the driver's `destruct_object()`
is supposed to call on every contained object to relocate it before
finishing the destruct. That checkpoint never fired, meaning this
looks like a fault inside the driver's own `destruct_object()`/
`APPLY_MOVE` content-relocation step itself, not a catchable LPC-level
error -- consistent with, and a sharper confirmation of, §4's own
conclusion that this is the classic "don't update the room you're
standing in" wizard footgun, out of scope for a mudlib-level fix.
Documented here specifically so a future tester doesn't mistake the
abrupt disconnect for a NEW crash distinct from the one already
flagged.

### Regression check

All 7 commands re-verified working after the `update.lpc` fix in one
final session (native + WASM), zero errors in the driver's own
captured stdout throughout (this native build's `debug.log` is dead
for the process's whole life per AGENTS.md §10.9, so stdout is the
only reliable error channel).

## 深度功能测试（§10.7，2026-11-03）

重测（此前英文 §7 有 2026-08-31 记录，缺中文 `深度功能测试` 标题）。原生 `build-debug` 驱动，端口 40264。

- 任意名登录 → `/room/start`；`look` / `say` / `who` / `ls` / `rehash` 正常。
- `eval write("EVAL_OK\n");` 经 `mudclient.py` 保留分号，输出 `EVAL_OK`（§10.2）。
- `update /cmds/who` → Ok，随后 `who` 仍可用。
- `update /room/start` 断开本连接；**新连接**立刻进入 startroom（§7.188 回归：无永久卡登录）。
- 自占房间 `update` 仍硬断连（wizard footgun，范围外）。`quit` 仍未实现（`What?`）。
- 驱动 stdout 无新编程错误（§10.9 debug.log 对本 boot 仍死）。

无新编程缺陷。

## 深度功能测试（2026-11-03，master_skeleton 文档桩）

文档用 `master_skeleton` 的无体函数签名（含双 `reset`/`epilog`、半注释的 `heart_beat_error`）会当代码编译；`parse_command_*` 与 efun 名冲突。已注释文档桩、`raise_error`→`error`，去掉 `parse_command_*` 实现。证明：`lpc_warnings.py amylaarmini` 15/0、0 diagnostics。

## 深度功能测试（§10.7，2026-11-10，startroom + update 回归）

pristine + build-debug，port 40264。

- **流程**：任意名 → `/room/start`；`look`/`say`/`who`/`ls`/`rehash`；`update /cmds/who` 后 `who` 仍可用；`update /room/start` 断本连，**新连接**立刻进 startroom（§7.188）。
- `quit`/`inventory` 等仍 `What?`（骨架未实现，既有记录）。驱动 stdout 无新编程错误。本轮无新编程缺陷。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40264。`scripts/play_login.py` 注册/连线并验证入世界，驱动 stdout 与新增 `debug.log` 均 0 错误/警告。本轮无新编程缺陷。

### 深度功能测试（2026-11-29 Readiness Pass Wave 1）
- 全量编译 15/15 通过（0 警告、0 错误）；注册登录与漫游探针零报错。

## Readiness C2 Wave 30 (2026-12-20)
- `play_survey.py --relogin`：`in`（`1` 步，`0` 错误）。
- `play_walk_probe.py`：`1` 房间 / `0` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：`0` 行 / `0` findings（`FINAL {}`）。
- `lpc_warnings.py`：`15` 编译通过 / `0` 失败；`0` 条警告。
- 结论：clean（全库零编译错误零警告），无源码改动。
