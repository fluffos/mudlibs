# Lil -- porting notes

Source: `lil_0.3.zip`, a maintained, already-FluffOS-adapted archive from
lpmuds.net (a now-defunct LPMud archive site). The live site is down; this
exact archive was recovered from the Wayback Machine
(<https://web.archive.org/web/20160306101015id_/http://lpmuds.net/files/lil_0.3.zip>)
and content-verified (valid zip, intact central directory, 1473 files,
non-corrupted) before this session started. Slug `lil`, number 179, port
40226. The zip bundles a FluffOS 2.9-ds2.09 driver source snapshot
(`fluffos-2.9-ds2.09/`), plus `bin/`, `win32/` build/install scaffolding --
all ignored, this project uses its own driver. The real mudlib root is the
zip's `lib/` directory.

Lil is, per lpmuds.net's own listing, "a fixed up version of the MudOS
testsuite lib with MudOS docs added" -- genuinely a from-scratch
bootstrapping base, not a game. Its own shipped `README` says it plainly:
"about as bare bones as it gets without coding 100% from scratch... For
the seriously leet only." There is no login/password system, no rooms, no
combat, no accounts. Connecting drops you straight into an anonymous
session (auto-named `stufN`) with ~10 primitive commands
(`dest`/`update`/`ed`/`eval`/`rm`/`say`/`who`/`quit`/`shutdown`) plus a
sizeable bundled efun/operator/compiler self-test suite under
`single/tests/`. This matches this session's `libs/genesis/` (engine-only,
no game-world content) and `libs/imud/`'s "thin surface is the real,
intentional scope" precedent (AGENTS.md \S2.3) far more than a normal game
mudlib -- treat the minimalism as the archive working as designed, not as
a conversion failure.

## 1. Conversion

Pure-ASCII English archive -- `scripts/convert_lib.sh` against
`raw/lil_0.3/lib` confirmed this: 889/894 files already valid UTF-8 (5
skipped as genuinely binary, e.g. `.o` byte-code artifacts under
`single/tests`), **zero** lossy conversions. 199 files renamed `.c`->
`.lpc`; 25 literal `.c"` references fixed; 1 local angle-bracket
`#include` converted to quotes; 7 files touched by the `static`->`nosave`
sweep. No manual `"static` (string-literal) or `#define nosave/protected
static` (macro-shim) collisions found -- the only files hit were real
`static` keyword usages, all safe to convert.

`include/globals.h`'s own compat shim (`#ifdef __SENSIBLE_MODIFIERS__
#define staticf protected / staticv nosave #else #define staticf static /
staticv static #endif`) is a near-miss of the known collision class
(AGENTS.md \S4.3) but not an actual instance of it: the macro *names* are
`staticf`/`staticv` (used throughout the codebase as `staticf void
foo()`), not `nosave`/`protected` themselves, so the blind `static`->
`nosave` sed correctly touched only the `#else` branch's raw `static`
token, which is exactly the right fix regardless of which branch is
live (this driver's `lpcc` boot dump confirmed `__SENSIBLE_MODIFIERS__`
*is* predefined here, so the `#ifdef` branch -- `protected`/`nosave` --
was already correct pre-sed and untouched by it).

## 2. Compile-time driver-compat fixes

Exactly **one** real fix was needed, and it's not from any of the eight
recurring bug classes flagged going in (`add_action`/`NO_ADD_ACTION`
mismatch, `ed_start`/old-`ed()` mismatch, `.c`->`.lpc` filename-slice
arithmetic, `ref` as an identifier, missing `get_root_uid()`/
`get_bb_uid()`/`creator_file()`, `SANE_EXPLODE_STRING` edge cases, stale
`get_config()` indices, old `TYPE array NAME` declarations -- checked all
eight, all clean):

- **`include/config.h` (the "global include file" every object gets for
  free) was an empty site-customization stub**, but ~all of the bundled
  self-test suite (130 files under `single/tests/efuns/` and
  `single/tests/operators/`) uses `ASSERT()`/`ASSERT2()`/`SAVETP`/
  `RESTORETP` from `include/tests.h` with **no `#include` of their own** --
  relying entirely on the global-include mechanism to supply those macros.
  The shipped `config.h` never did that (it's explicitly a "customize this
  yourself" placeholder, per its own comment), so 150/199 files in a first
  `lpcc_check.sh` pass failed with `Undefined function ASSERT` /
  `Undefined variable SAVETP`. Fixed by adding `#include "tests.h"` to
  `config.h` (guarded, safe against double-inclusion from files that also
  explicitly `#include <globals.h>`, which itself pulls in `tests.h`).
  Confirmed this is a real gap in the shipped archive, not something this
  port broke: neither `bin/mudos.cfg` nor `etc/config.test` differ in
  their `global include file` setting, and zero `single/tests/efuns/*.lpc`
  files have any `#include` line at all.
  - After this fix: `lpcc_check.sh` goes from 49/199 to 157/199 passing.
    Every one of the remaining 42 failures is either one of the 41 files
    under `single/tests/compiler/fail/` (deliberately-broken syntax --
    `command/tests.lpc`'s own test runner `catch()`s these and asserts
    they fail to load, by design, exactly like the driver's own compiler
    unit tests) or `single/tests/compiler/succeed.lpc` (see below) --
    confirmed by grepping the raw compile log for every non-`ASSERT`
    error message and checking each one is either an intentional-failure
    fixture or the one known dialect gap.

## 3. A genuine driver-dialect gap, not fixed (by design)

`single/tests/compiler/succeed.lpc` fails to compile on this driver:
`error: Illegal character '#'` on `int paste = X1##X2;` -- isolated with a
minimal standalone repro (`X1##X2` alone, nothing else in the file) that
reproduces the exact same error. This driver's preprocessor does not
implement C-style `##` token-pasting, a genuine MudOS-dialect feature this
file is specifically testing (the heredoc `@END .../@@END ...` string/
string-array syntax elsewhere in the same file, tested in isolation,
compiles fine on this driver -- the token-paste is the only failure).
This is a real driver/dialect incompatibility, not a mudlib logic bug, and
per this project's standing rule (fix compile errors/driver
incompatibilities, never invent/patch around content or test semantics)
it's left as-is and just documented here. Practical effect: the built-in
self-test runner (`master()->flag("test")`, or equivalently `"/command/
tests"->main("")`) walks the entire `single/tests/` tree successfully and
then dies uncaught the moment it reaches this one file, because
`command/tests.lpc`'s own recursion only wraps `fail/`-directory loads in
`catch()` -- everything else is assumed to compile. Individual efun tests
still run fine one at a time via `eval` (see \S5) -- confirmed e.g.
`"/single/tests/efuns/capitalize"->do_tests()` returns cleanly with no
assertion failure.

## 4. `efun <name>` command referenced but not shipped

Both the boot `motd` ("The only commands in this little mudlib are:
dest, update, ed, eval, efun, rm, say, who, quit, and shutdown.") and the
mudlib's own top-level `README` ("Currently the only way setup to invoke
the tests is to login to Lil and type 'efun efun_name' e.g. 'efun
capitalize'.") describe an `efun` command for running one self-test at a
time -- but there is no `command/efun.lpc` (or any file that would resolve
via `commandHook`'s `/command/`+verb dispatch) anywhere in the archive.
Live-verified: typing `efun capitalize` just gets the default fail message
(`What?`). This is a pre-existing gap in the archive as packaged by
lpmuds.net, not something this conversion introduced or broke -- per this
project's standing rule against inventing content, no `command/efun.lpc`
was written. The individual self-tests remain fully runnable as a
workaround via `eval`, e.g.:
```
eval "/single/tests/efuns/capitalize"->do_tests();
```
which correctly returns without error (an `ASSERT()` failure would
`error()` out with a Check-failed message instead).

## 5. Master applies / driver predefines actually in effect (verified via a real boot)

This driver's `lpcc`/boot startup dump (all `#define __X__` lines) shows,
among others: `__SENSIBLE_MODIFIERS__`, `__PACKAGE_UIDS__`, `__OLD_ED__`,
`MUDOS`, `FLUFFOS` all predefined; `__NO_ADD_ACTION__`, `__NO_WIZARDS__`,
`__NO_ENVIRONMENT__` all **not** defined. Concretely this means: the
codebase's native (non-`NO_ADD_ACTION`) `add_action("commandHook", "",
1)` dispatch path is live (bug class 1, checked, clean -- the code
correctly branches on this driver having real `add_action()` support);
old-style single-argument `ed(file)` is used rather than `ed_start()`/
`ed_cmd()` (bug class 2 -- also correctly branched, live-verified: `ed
<path>` enters ed mode with a `:` prompt and `q` exits cleanly back to the
main prompt); `get_root_uid()`/`get_bb_uid()`/`creator_file()` (bug class
5) were already present in the shipped `single/master.c`, so `PACKAGE_UIDS`
booted with zero master-apply errors on the first try. Every user
connecting also gets `enable_wizard()` unconditionally (`#ifndef
__NO_WIZARDS__`, and that macro is never defined here) -- there is no
account/wizard-rank system to speak of, every session already has wizard
powers by construction. This is the reference lib's actual design, not
something to lock down.

## 6. No accounts, so no admin-account seeding (N/A, like `imud`)

Same as this session's `libs/imud/` precedent (AGENTS.md \S2.3): there is
no account/wizard-rank persistence system to seed a `fluffos`/`Mud@2026`
admin identity into. Every connection is auto-named `stufN` (N = the
object's clone-id) and is already a wizard from `setup()`'s unconditional
`enable_wizard()`. `update <path>` (this project's canonical ACL/compile-
permission smoke test) works immediately for any connecting session --
live-verified against `/command/who`.

## 7. No Intermud / no outbound network at boot -- confirmed, not assumed

Per the sweep instructions: several sibling lpmuds.net-sourced libs this
session made real outbound Intermud-3 connections despite not clearly
advertising it. Checked specifically for Lil: `grep -rn
"dns_master|dns_d|intermud|socket_create|socket_connect|external_start"`
across the whole tree returns **zero** hits; `etc/` has no `preload` file
(only `config.test`/`motd`), so `master.lpc`'s `epilog()` (which reads
`CONFIG_DIR + "/preload"` and returns `({})` if the file is absent)
preloads nothing at all; `ss -tnp` against the live driver PID during
testing showed no outbound sockets; `log/debug.log` stayed empty across
every boot in this session. "No intermud" (the archive's own description)
is genuinely true here, not just advertised.

## 8. Verification performed

- `scripts/lpcc_check.sh`: 157/199 pass; all 42 failures accounted for
  (\S2/\S3 above).
- Booted the real driver (`~/src/fluffos/build-debug/src/driver
  config.fluffos`) repeatedly with zero fatal errors and an empty
  `log/debug.log` each time.
- Raw Python socket sessions (this project's preferred verification
  method) confirmed: connecting gets a banner + auto-assigned name; `who`
  lists the session correctly; `say`, `eval` (arithmetic + calling into
  `single/tests/efuns/*`), `rm`, `update`, `ed` (enter/exit), `dest`, and
  `quit` all produce correct output; `quit` is clean (`Bye.` + socket
  close, no error).
- Ran the bundled self-test suite live via `eval "/command/tests"->
  main("");` -- walks the entire `single/tests/` tree (efuns, operators,
  compiler-pass, compiler-fail) with all the fixture-only failures caught
  as designed, stopping only at the one genuine driver-dialect gap
  (\S3), which is outside `command/tests.lpc`'s own `catch()` coverage
  (only `fail/`-directory loads are wrapped).
- **WASM status update (2026-08-26, another session)**: promoted to
  `playable`. Booted clean with zero fixes needed, consistent with the
  earlier confirmation that this lib has no real sockets/Intermud
  dependency at all. Verified with a scripted WASM session: `who`
  (correct output), `eval return 1+1;` (`Result = 2`), and `quit`
  (clean `Bye.` disconnect).

## 9. Deep functional test (round two, 2026-08-27)

The standard §10.7 round-two checklist (register -> move -> score ->
combat -> sect/skill -> quit-reconnect) does not apply here for the
same reason given throughout this file: no accounts, no rooms, no
combat, no skills/sects. This pass re-applies the same underlying
principle -- actually exercise the lib live against a freshly booted
driver, rather than just re-reading source and assuming it still works
-- to everything this lib actually has: its ~10 primitive commands and
the bundled self-test suite.

- Fresh native boot (`~/src/fluffos/build-debug/src/driver
  config.fluffos`, launched the standard `cd libs/lil && ...` way):
  clean start, port 40226 listening, zero fatal errors.
- Raw socket session, single connection: banner + auto-assigned name
  (`stuf1`); `who` lists the session correctly; `eval return 1+1;` ->
  `Result = 2`; `eval return "abc"+"def";` -> `Result = "abcdef"`;
  `eval return sizeof((({1,2,3})));` -> `Result = 3`; `update
  /single/tests` (silently succeeds -- matches `command/update.lpc`'s
  own source, which never `write()`s on the success path); `quit` ->
  clean `Bye.`.
- Two simultaneous connections: `say` correctly broadcasts to the
  *other* session only, never echoing back to the speaker (the native
  `say()` efun's own designed behavior -- `command/say.lpc`'s
  `#ifdef __NO_ENVIRONMENT__ #define say(x) shout(x) #endif` branch
  never fires here since that macro isn't defined, per the boot
  predefine dump in \S5), and `quit` correctly announces "stufN leaves
  this reality." to the remaining session.
- `ed`/`dest`/`rm`, end to end, not just entering/exiting: `ed
  /tmp_ed_scratch.lpc` -> append mode (`a`) -> wrote a one-line
  function body -> `w` (driver echoed back "1 lines 25 bytes",
  confirming the write actually happened) -> `q`; then `eval return
  "/tmp_ed_scratch"->foo();` correctly compiled and ran the file just
  written through `ed` (`Result = 42`); `dest /tmp_ed_scratch`
  correctly destructed the clone (`find_object` back to `0`
  afterward); `rm /tmp_ed_scratch.lpc` correctly deleted the file
  (`file_size` back to `-1` afterward). This exercises \S5's
  `__OLD_ED__` old-style `ed(file)` branch genuinely end to end (write
  + load + call + destruct + delete), not merely confirming the branch
  compiles and opens a `:` prompt.
- Self-test suite, live, again: `eval "/command/tests"->main("");`
  walks the entire `single/tests/` tree and dies at exactly the same
  place documented in \S3 (`single/tests/compiler/succeed.lpc`'s `##`
  token-paste), with the identical compiler error text as the original
  conversion-time pass -- confirms the one known driver-dialect gap is
  still the only blocker and nothing has regressed since.
- `shutdown`: cleanly exits the whole driver process (port stops
  listening, process gone, no crash/traceback) -- the one primitive
  command not previously exercised live in \S8's list.

### Methodology finding: `work/log/debug.log` never receives new content for the rest of a native boot's life, root-caused

While re-testing, `work/log/debug.log` stayed byte-for-byte identical
(`git diff` empty) across this entire session -- including past the
self-test suite's own uncaught compiler-error crash above, which is
exactly the kind of event `debug.log` exists to catch. Root-caused by
reading the driver source (`~/src/fluffos/src/mainlib.cc` +
`src/base/internal/log.cc`): `init_main()` calls
`reset_debug_message_fp()` -- which `fopen()`s the config's `log
directory` value after stripping *every* leading `/` (so this lib's
`/log` becomes the bare relative path `log/debug.log`) -- **before**
it `chdir()`s into the mudlib's execution root, and never calls it
again afterward for the rest of that process's life. Launched the
standard way this whole project always uses (`cd libs/lil &&
.../driver config.fluffos`), the driver's cwd at that moment is
`libs/lil/` (the lib's top directory), not `libs/lil/work/` (the real
mudlib root) -- so `log/debug.log` resolves to `libs/lil/log/debug.log`,
a directory that has never existed (the real, tracked log lives at
`libs/lil/work/log/debug.log`). The `fopen()` fails, prints the
already-known-cosmetic line documented corpus-wide in AGENTS.md \S10.0
(`Unable to open log file: "log/debug.log", error: "No such file or
directory"`), and then -- the part not previously spelled out -- the
file handle stays null and is **never retried after the `chdir()`**,
so every subsequent `debug_message()` call (i.e. every uncaught
runtime error for the rest of that process's life) silently goes
nowhere durable. Confirmed empirically here: the self-test suite's
uncaught `##`-paste compiler error appeared verbatim in the driver's
own captured stdout but left zero trace in `work/log/debug.log`. Not a
`lil`-specific bug -- it's a genuine driver-level ordering bug
(`reset_debug_message_fp()` called pre-`chdir()` with no post-`chdir()`
retry) that affects every lib in this corpus booted the standard way,
described here because this is where it was root-caused; see AGENTS.md
\S10.9 for the corpus-wide methodology note and why it isn't patched
in-place this session.

### Result: clean pass, no new mudlib bugs

Every primitive command and the bundled self-test suite behave exactly
as documented in \S1-\S8 above, live, on a fresh driver, across two
concurrent sessions and a clean `shutdown` -- no crashes, no
unexpected stdout errors beyond the one already-documented
driver-dialect gap (\S3). Nothing to fix at the mudlib level; this
pass exists to confirm the original conversion-time findings are still
accurate under this project's round-two live-testing bar, and it
found one new (driver-level, not mudlib-level) methodology gap along
the way, documented above and cross-referenced into AGENTS.md.

## 深度功能测试（§10.7，2026-10-04）— compile warnings: 19 -> 0

`/command/speed.lpc`, the driver benchmark, timed expressions the compiler rightly calls pointless (`s1 + s2;`, `a1[3];`,
`if (x == 0) { }`): 17 `Expression has no side effects` and 2 `Value of conditional expression is unused`. Each timed
expression is stored in a new `mixed sink` and the empty `if` bodies assign it, so the benchmark still measures the
operation plus one assignment, so its absolute numbers are a little higher. The scan
(`--skip '^/single/tests/'`, the lib's own deliberately broken compiler tests) lists no diagnostic.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 2 line(s) in 1 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 0 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 6 个，只在 #if 分支用的声明移进分支 0 个文件；改动 5 个文件，HEAD 与工作树各载入一次无回退（5 objects; HEAD PASS 1, tree PASS 4; regress 0; newly loading 3），这些文件的警告 7 -> 1。

- 2026-10-10（续）：第二轮编译警告整理误改了 `tests/compiler/fail/` 下故意编译失败的测试文件（删掉了它们要测的重复/未用声明），已恢复原样；工具链已改为不处理测试目录。

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 1 sites in 1 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value). Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).
- 2026-10-14 (same rescan, by hand): `single/tests/efuns/call_stack.lpc` and `clone_object.lpc` (copies of the driver test suite) drop a local each test never used.

- 2026-10-14: 1 files did not compile with `Type of returned value doesn't match function return type ( int vs void )`: a function declared `void` (or with no type) returns a value, which the old driver passed to the caller. Functions whose value a caller reads (add_action handlers, commands, helpers) now carry the type they return: `foo()`. HEAD vs tree in fresh drivers: 1 objects, 1 newly loading, 0 regressions (`scripts/lpc_fix_void_return.py`, KB 04 §6.3).

- 2026-10-14: 1 file(s) declared a function `int` (or `void`) that returns a string or object (`int query_seal() { return "…"; }`), which the old driver passed to the caller; it now has the type it returns (`scripts/lpc_fix_void_return.py`) (KB 04 §6.1, §6.3). HEAD vs tree in fresh drivers: 1 objects, 1 newly loading, 0 regressions.

## sefun `cat()`: `write(0)` raises for a file that is not there (2026-10-20, KB 06 7.297)

`void cat(string file) { write(read_file(file)); }`: a file the archive does not ship (a welcome or notice file, a log only a running mud writes) makes `read_file()` answer 0, `write(0)` raises `Bad argument 1 to receive()` in this driver and aborts the caller (the login dialogue, the `cat` command); the old driver printed nothing. Now `write(read_file(file) || "");` (`scripts/lpc_fix_cat_unchecked.py`). Changed: `/single/simul_efun.lpc`.

## 深度功能测试（§10.7，2026-11-10）— 重测

原生树手启（无 systemd user bus），端口 40226。

覆盖：欢迎语 → `who` → `say` → `dest`/`update` 无参用法提示 → `eval return 1+1`（Result = 2）→
`look`/`help` 兜底 `What?`（设计如此）→ `quit` → 重连再 `who`/`quit`。

驱动 stdout：无 compile warning、无 runtime Error。无新编程缺陷。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40226。`scripts/play_login.py` 连线进入极简 shell（仅支持 `dest/update/ed/eval/efun/rm/say/who/quit/shutdown`），驱动 stdout 与 `debug.log` 均 0 错误/警告。本轮无新编程缺陷。
## `/command/tests.lpc` 递归扫描 `get_dir()` 判空兜底（2026-11-19，KB 06 §7.391）

- `recurse()` 第 8/10/15 行对 `get_dir(dir + "*.lpc")`、`get_dir(dir + "*", -1)` 与 `get_dir(dir + "fail/*.lpc")` 直接迭代或传入 `filter()`，若目录不存在或无权读取将抛出类型错误；已全部补全 `|| ({})` 兜底。
- 验证：`lpcc_eval.py` 调用 `recurse("/nosuch/")` `ZZT lil t=1 err=0` `PASS`，`play_boot.sh` + `play_stop.sh`（port 47346）零错误，`scripts/lint.py` 零告警。
## 深度功能测试（2026-11-29 Readiness Pass Wave 8）

- **启动与基础交互**：`play_survey.py --relogin` 洁净启动、0 启动错、0 游玩错（`lil` 为极简示范库，无内建 `look` 指令，输入后返回标准 `What?\n> ` 提示符）。本轮未发现新增代码缺陷。

### 2026-11-30 深度功能测试（Readiness Pass 2 Wave 8：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat` 实机扫测均 `0` 控制台/屏幕运行错误。

## Readiness C2 Wave 27 (2026-12-20)
- `play_survey.py --relogin`：`stuck`（`5` 步，`0` 错误，提示符 `What?
> `）。
- `lpc_warnings.py`：`162` 编译通过 / `37` 失败；`2` 条独立警告（`/command/tests.lpc:30,55` 未使用局部变量 `leaks`，保留原样）。
- 结论：clean（FluffOS 测试小库），无源码改动。

## Zero-Warning Cleanup (2026-12-21)
- `command/tests.lpc`：将两处 `leaks` 变量声明移入 `#if defined(__DEBUGMALLOC_EXTENSIONS__) && defined(__CHECK_MEMORY__)` 条件编译块内。
- `lpc_warnings.py` 复测：`162` 编译通过 / `37` 失败，`0` 条独立警告（较前 `2 -> 0`）。
