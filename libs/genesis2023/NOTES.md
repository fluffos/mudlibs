# Genesis (2023) — FluffOS Port Notes

Ported from CD-driver LPC (`zizuph/genesis_mud` commit `14be2a8fb`) to FluffOS:

- **Engine baseline**: Reused 215 byte-identical ported engine files and 22 clean 3-way merges from `libs/genesis` (`secure/simul_efun.lpc`, `std/`, `cmd/`, `lib/`, `sys/`), plus FluffOS master hooks (`epilog()`, `valid_override()`, `valid_read()` `"include"` bypass, `author_file()`, `domain_file()`).
- **Mechanical CD-driver → FluffOS sweeps across all 17 domains**:
  - `.c` → `.lpc` source extension rename and `#include "*.c"` → `"*.lpc"` rewrite (skipped 3 Windows case-collision wizard help duplicates: `doc/help/wizard/{Ed,Goto,Tail}`).
  - `static` → `protected`/`nosave` (single-line and multiline), removing redundant `private/public protected`.
  - `foreach (T v : expr)` → `foreach (T v in expr)`.
  - Open-start slices `[..N]` → `[0..N]` and negative-index fixes in `secure/master.lpc` and `cmd/live/social.lpc`.
  - `add_action(ident, ...)` → `add_action("ident", ...)`.
  - CD-driver default parameter syntax (`type x = val`) → FluffOS `varargs` + `type x : (: val :)` (3,482 headers across 2,173 files).
  - CD-driver `&->method(...)` closures (2,889 across 1,516 files), `set_alarm(..., &func(...))` closures (15,652 across 5,393 files), and `&operator(...)` / `@` compositions (`scripts/lpc_cd_closures.py`).
  - `try { ... } catch (mixed ex) { ... }` → FluffOS `catch { ... }` in `std/player.lpc`, `d/Genesis/race/generic.lpc`, and `d/Genesis/specials/lib/item_recovery_lib.lpc`.
- **CD-driver compatibility simul_efuns** (`secure/simul_efun.lpc`):
  - Added `write_socket()`, `function_object()`, `function_name()`, `applyv()`, `not()`, `identity()`, `ftoa()`, `object_clones()`, 3-arg `crypt(key, method, salt_len)` delegating to `gensalt()`, `.c` → `.lpc` fallback in `file_size()`, and null-safe `map()`/`filter()`/`cat()`.
  - Fixed `export_uid()` to set the target object's `uid` (preserving `euid == 0`), matching CD-driver/MudOS semantics so `SECURITY->load_player()` and `save_player()` work for domain-owned player bodies.
- **World & gameplay fixes**:
  - Registered all 17 domains in `DEFAULT_DOMAINS` (`config/sys/local.h`) so domain objects can read/write their own `/d/<Domain>/` files on a fresh boot without a pre-existing `KEEPERS.o`.
  - Populated missing `/d/Genesis/login/attributes/{build,eyes,face,general,hair}` category files required by `d/Genesis/login/creation_menu.lpc` Phase 4/5.
  - Fixed `FILTER_CAN_SEE(x, l)` local capture (`$(l)`) in `sys/filter_funs.h`, `adj_desc` type (`mixed`) in `std/player/savevars_sec.lpc`, `wfail` type (`mixed`) in `std/weapon.lpc`, `sort_similar()` `mixed b` in `sys/global/composite.lpc`, null-coin guard in `sys/global/money.lpc`, and null-environment guard in `std/living/move.lpc` for auto-cloned NPCs.

## 2026-12-14 深度测试、登录兼容与启动延后报错清理（Wave 1）

- 登录机器人适配：在 `scripts/play_login.py` 为创角阶段 `Enter your two choices (e.g. "1 and 2"):` 补充 `"1 and 2"` 应答规则，`play_survey.py --relogin` 从原 `stuck`（`188` 条控制台错）转为 `17` 步顺利进入游戏世界。
- 清理启动延后 alarm 与魂魄加载期间的 `15` 份 CD-driver 残留编译错误（保留原 `LF` 行尾；ISO-8859-1 编码的 `item_database.lpc` 以二进制字节模式编辑）：
  - 重复继承 `inherit "/lib/keep";` 触发 `nomask` 冲突：移除 `d/Ansalon/balifor/flotsam/obj/weapon/moon_axe.lpc`、`d/Ansalon/common/wep/sword/{cutlass1,sabre}.lpc`、`d/Krynn/solamn/splains/obj/{bbattleaxe,bknife}.lpc`、`d/Rhovanion/common/weapons/club_low.lpc`、`d/Rhovanion/common/armours/shield_low.lpc`、`d/Raumdor/common/beach/bountiful/obj/damon_chest.lpc`（及重复 `/std/container` 改规范 `/std/receptacle`）共 `8` 份物件的冗余继承。
  - 其余源码修复：`d/Ansalon/balifor/flotsam/living/satania.lpc` `set_gender("G_MALE")` → `G_MALE`；`d/Emerald/telberin/telberin_street.lpc` 两处 `&check_exit_dest(...)` 改 `(: ... :)`；`d/Genesis/gsl_ships/control/pier_manager.lpc` 删除遮蔽 `foreach` 循环变量的 `mapping pier;`；`d/Genesis/lib/help.lpc:128` `val()` → `(string)evaluate(val)`；`d/Gondor/common/guild/boards/council_master.lpc:156` `remove_msg(what_msg)` → `"" + what_msg`。
  - 核心闭包与关键字端口：`d/Genesis/cmd/double.lpc:618,620` 转写 `&wde_for_itr`/`&wde_for_npc` 为 FluffOS `(: ... :)` 消除登录必现的 `Yikes, baaad soul: /d/Genesis/cmd/double`；`d/Genesis/ateam/aob/magic_hunter/item_database.lpc`（全档 `667` 行）将剩余 `&operator` / `@` / `reduce` / `&not() @ &->` 组合子与保留字冲突局部变量 `new` 全部转写为 FluffOS 闭包与 `is_new`/`new_items`，消除 `item_database_handler.lpc` 全馆启动级联 `Bad argument 1 to call_other()`。
- 验证：上述 `15` 份改动文件经 `lpcc` 逐一编译全部 `rc=0`；复测实机登录 `in`（控制台行 `3212 → 2146`，首登错误 `188 → 38`，重登错误 `64 → 11`），`combat`（`226 → 97`）与 `walk`（`204 → 77`）均 `0` 崩溃且 `item_database`/`bknife`/`double` 编译错清零。
- 遗留 backlog：`lpc_warnings` 全树（含 `d/Roke`、`d/Cirath` 等大量未移植 CDlib 历史领域）仍有 `44,833` 份文件待专项 CDlib 移植，本次暂缓全树清扫。
## 2026-12-15 缺失运行目录、CDlib 闭包与可选登录模块保护（Cycle 3）

- `scripts/wasm_keep_dirs.txt`：运行 `scripts/lpc_keep_log_dirs.py --apply genesis2023` 补全 `19` 个静态写入 `log/*` 目录，并补入实机预加载/登录缺失的 `8` 个目录（`d/Ansalon/guild/dragonarmy/log`、`d/Ansalon/guild/neidar/{data,log}`、`d/Gondor/common/mordor/log`、`d/Krynn/solamn/vin/knight/log`、`d/Sparkle/clubs/actors/var`、`d/Terel/dabaay/log`、`syslog/log/enter`），`genesis2023` 目录清单增至 `79` 条。
- CDlib 语法与闭包迁移（保留原 `LF` 行尾）：
  - `d/Genesis/lib/craftsman.lpc`：将 `&operator`/`@` 组合子与 `&craftsman_set_attribute(, ...)` 改写为 FluffOS `(: ... :)`，将 `set_alarm` 函数指针改用函数名字符串 `"craftsman_timeout_selection"` 消除无副作用告警，并将两处函数变量直接调用 `attrs(...)` 改为 `evaluate(attrs, ...)`。
  - `d/Genesis/obj/input_object.lpc`：同步将 `&process_input(, func)`、`(: timeout_input, func :)` 与 `func(...)` 改为 FluffOS `(: ... :)`、`"timeout_input"` 与 `evaluate(func, ...)`。
  - `d/Ansalon/taman_busuk/neraka/admin/admin.lpc`：`filter(users(), &tn_filter(,subdir,basedir))` 改写为 `(: tn_filter($1, $(subdir), $(basedir)) :)`。
- `d/Genesis/race/generic.lpc`：在 `WEBSTATS_CENTRAL->player_login()` 与 `(EVENT_DIR + "event_dispatcher")->player_login()` 前增加 `file_size(... + ".lpc") > 0` 保护，避免因归档未附带扩展模块在登录时刷屏报错。
- 验证：`lpcc --batch` 四文件全通过（0 错误）；`play_survey.py --relogin genesis2023`（`17` 步 `in`，`saved=1`）与 `walk`（`71` 房 / `62` 步 `done`）实测通过，原 `invited.o`、`knight/log/admin.o.tmp`、`neidar/log/admin.o.tmp`、`ENTER.*`、`craftsman.lpc`、`admin.lpc`、`webstats`、`event_dispatcher` 等错误均已清除。
