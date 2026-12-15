# PaoMUD (paomud) — porting notes

Source: `git clone https://github.com/dzpao/pao-mud` (commit
`f855715a97caa5171f3e7cf5696f5f68ae1a9f94`, “feat(GA): 进入副本时，去掉主站冗余的
GA”, 2022-12-14; converted 2026-09-05). Config name `PaoMUD`. Slug
`paomud`, number **972**, port **40281**.

This collection’s copy is a snapshot, not a live mirror.

Tiny from-scratch FluffOS learning lib (“LPC 练习场，从零开始写 MUD”).
Five LPC files: master, simul, user, unused login, and one `test`
command. No rooms, accounts, or combat. Not a duplicate of `scratch`
(rmanis three-file echo chamber) or `imud`. Do not onboard
`dzpao/pao-mud` again.

## 0. Layout

Repo root **is** the mudlib. Master `/single/master`, simul
`/single/simul_efun`, connect object `/clone/user` (`LOGIN_OB` is
defined but unused). `command/test` is loaded on demand by the `test`
verb. Archive `etc/config-fb` is a second instance on port 8000 for the
`fb` 副本 tunnel; this collection does not boot it. `raw/` is
gitignored.

## 1. Convert (2026-09-05)

`convert_lib.sh` UTF-8: `already_utf8=12 converted=0 lossy=0
skipped_binary=0`. 5 `.lpc`. No `.c"` rewrites. No `static`→`nosave`.

## 2. FluffOS port

The archive master was only `connect()` / uids / `valid_socket`.
FluffOS needs `valid_read`/`valid_write`/`valid_*` and an error
handler. `new(USER_OB)` failure is caught and returns 0 (does not
destruct the master). Original saved as `master_orig.lpc`.

`global include file` in the main archive config already quoted
`"/include/globals.h"`. `etc/config-fb` does not (questmud empty-include
trap) — unused here.

`prompt_on()` / `prompt_off()` in archive `fb()` are not efuns on this
driver (`Undefined function`; user object would not compile). Empty
simul stubs.

Echo-chamber catalog bar: added `look` / `score` (`l`/`sc` aliases) and
`enable_commands()` so `add_action` verbs run. Archive already had
`quit`/`exit`, `hello`, `test`, `fb`.

### Bugs fixed

- **`fb()` used `on_backend_close` as `socket_connect` write_callback.**
  STREAM connect-ready is the write callback. Combined with printing
  “已经进入副本” immediately on `socket_connect()==0` (async in
  progress), a refused `127.0.0.1:8000` printed success then immediately
  “已经离开副本”. Write callback is now `on_backend_connected`; success
  text only fires there. With nothing listening on 8000: “正在连接副本”
  then the close callback’s “已经离开副本”.

### Live-verified (native, port 40281)

No accounts. Connect → `欢迎！`; `look` / `score` / `hello` / `test`
(compiles `/command/test`, table + ANSI; `call_out` “hello world [20]”
after 3s) / `fb` (no listener on 8000) / `quit` (“再见！”). Cold-boot
after the `fb` fix still works.

WASM not verified. `unique_games` stays counting numbers `< 900`; 972
is still listed as a lib.

## 深度功能测试（§10.7，2026-09-13）

Practice yard only — the archive has no playable world (no rooms,
accounts, shop, or combat). Do not invent rooms. Source-complete bar
for a five-file learning lib.

Native boot (`~/src/fluffos/build-debug/src/driver config.fluffos`
from `libs/paomud`, port **40281**, PID owned by this session):

- Connect → `欢迎！`; `look` / `l` → 练习场; `score` / `sc` →
  访客（PaoMUD）, no stats; `hello` → HELLO/WORLD;
  `test` → `/command/test` compiles, ANSI table + `hello world [10]`,
  then `call_out` `hello world [20]` after ~3s;
  `fb` with nothing on `127.0.0.1:8000` → `正在连接副本……` then
  `已经离开副本。` (prior onboarding fix still correct);
  `quit`/`exit` → `再见！`; driver stayed up.
- Fresh reconnect → same `look` / `sc` / `quit` (no accounts /
  no persist).
- Shop / combat / guild / death: **N/A** (not in archive).

Logs this boot:

- Driver stdout: `Unable to open log file: "log/debug.log"` before
  chdir into `work/` (same §10.9 launch limitation as siblings); no
  LPC errors across play or quit. Expected boot warnings only
  (`domain_stats` / `author_stats`). `debug_message("CMD: test")`
  appeared on stdout.
- `/log/catch` (`work/log/catch`): empty across the clean
  playthrough; mtime matches this boot. Handler proven live with a
  one-shot `catch(error("catch-path-probe"))` in `hello` →
  `CAUGHT /clone/user.lpc:… *catch-path-probe`, then reverted. No
  code fixes this pass.

## 深度功能测试（§10.7，2026-11-10）— 重测

原生树手启（无 systemd user bus），端口 40281。无账号：连接即进练习场。

覆盖：`look`/`l`、`score`/`sc`、`hello`、`test`（命令热编译输出）、`fb`（本地 8000 副本连接失败后离开）、`quit`；二次连接同路径。

驱动 stdout：无 compile warning、无 runtime Error。无新编程缺陷。内容天花板仍为无房间练习场（档案本色）。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40281。`scripts/play_login.py` 注册/连线并验证入世界，驱动 stdout 与新增 `debug.log` 均 0 错误/警告。本轮无新编程缺陷。

## 2026-12-15 五轮深度联调与全量编译扫描（Wave 5，38/47）

- **实机联调**：`play_survey.py` 免登录直入练习场（`0` 步、`saved=0` 为预期无存盘架构）；`sweep` `0` 动词、`combat` `0` 候选、`walk` `1` 室 `0` 步均 `0` 异常。
- **编译复核**：`lpc_warnings.py` 扫描得 `6` 份可编 / `0` 份报错 / **`0` 条诊断**，`0` 处 `replace_program()`。本轮无需改码。
