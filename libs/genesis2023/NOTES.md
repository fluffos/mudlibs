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
## 2026-12-15 运行期报错与 CDlib 语法修复（Cycle 4）

- 修复三份导致登录/预加载期报错与 `area_handler`/`armourer` 无法编译的问题（保留原 `LF` 行尾）：
  - `std/act/action.lpc`：`monster_act`/`monster_cact`/`monster_act_left`/`monster_cact_left`、`query_act()`/`query_cact()` 与 `monster_do_act()` 内局部 `act` 由 `string*`/`string` 改为 `mixed*`/`mixed`，支持以函数指针作为 VBFC 动作而不触发 `*Trying to put function in string`。
  - `d/Emerald/telberin/mercantile/armoury/armourer.lpc`：将 `add_ask()` 中 `4` 处 CDlib `&command("say ...")` 与第 `100` 行 `add_act(do_act, 0)` 改写为 FluffOS `(: ... :)` 函数指针。
  - `d/Krynn/common/area/area_handler.lpc`：将 `enter_map()` 与 `create_room()` 中与保留字冲突的局部变量 `*new` 重命名为 `*new_coords`，并拆分第 `273` 行 `string *str1 = 0, *str2 = 0;` 以兼容 FluffOS 指针变量声明语法。
- 验证：`lpcc --batch` 3/3 编译 `PASS`；`play_survey.py --relogin genesis2023`（`17` 步 `in`，`saved=1`）与 `walk`（`85/85` 房、`52` 步 `done`）实测确认 `armourer.lpc`、`area_handler.lpc` 编译错与 `*Trying to put function in string` 均已消除；下游新露出的 `/d/Avenir/smis/smis_room.lpc` 待后续轮次处理。
## 2026-12-15 登录/移动运行期报错清扫、SMIS 编译恢复与运行目录补齐（Cycle 5）

- 补全缺失运行目录：`scripts/wasm_keep_dirs.txt` 为 `genesis2023` 块新增 `5` 个实机/编译验证触发的缺失目录（`d/Avenir/smisdata`、`d/Avenir/smisdata/statserv`、`d/Genesis/gsl_ships/log`、`d/Krynn/solamn/hctower/spur/tree`、`d/Sparkle/area/city/auction/data`，清单增至 `84` 条），消除 `pier_log`（`29` 次/次启动）、`sponsor_tree`、`auctionsettings.o` 与 `statserv/current.o` 写入失败。
- 核心登录与移动期运行错修复（保留原 `LF` 行尾；ISO-8859-1 编码的 `item_database.lpc` 以二进制字节模式编辑）：
  - `std/living/move.lpc`：在 `msgout`/`msgin` 与队形跟随判断中改用 `this_object()->query_name()`/`query_nonmet_name()`/`query_prop()`，避免 NPC 在预加载/alarm 无 `this_player()` 时触发 `~25` 次 `*Bad argument 1 to EFUN call_other()`。
  - `d/Genesis/ateam/aob/magic_hunter/item_database.lpc`：`investigate()` 第 `559`/`567` 行改为 `mixed check = f[0];` 与 `evaluate(check, ob);`，消除 `39` 次 `*Trying to put int in function`。
  - `d/Genesis/login/ghost_player.lpc:675`：补 `if (this_object()) destruct();` 守卫，消除新玩家进入游戏时的 `*Bad argument 1 to destruct()`。
  - `d/Genesis/sys/global/unique.lpc:122`：补 `this_interactive() &&` 空指针守卫，消除预加载无交互玩家时的 `2` 次 `call_other()` 报错。
- `/d/Avenir/` 编译阻断与权限报错修复（保留原 `LF` 行尾）：
  - `d/Avenir/common/outpath/mon/merchant.lpc:30,73`：补 `private void make_bearer();` 前向原型并将 `set_alarm(..., "make_bearer")` 改为 `(: make_bearer :)`，消除 `apply() with insufficient permission`。
  - `d/Avenir/smis/manip.lpc`：将与 FluffOS `ref` 关键字冲突的参数重命名为 `mod_ref`。
  - `d/Avenir/smis/module.lpc`：将 CDlib `>>()`/`<<()` 改写为 `public void create()`/`remove_object()`（补 `destruct();`），并将第 `317` 行 `SMIS_MANIP->find_smis_module_available` 改写为类型安全的 `filter(map(..., (: ... :)), (: objectp($1) :))`，一并打通 `statserv.lpc`、`placer_mod.lpc` 与 `quest_mod.lpc`。
  - `d/Avenir/smis/smis_room.lpc`：改写 `&transport_command(...)` 与 `&operator(!=)` 为 FluffOS `(: ... :)` 闭包。
  - `d/Avenir/smis/modules/statserv.lpc:354-355`：修复残缺闭包 `(: (WIZ_MORTAL) != (SECURITY($1)) :)->query_wiz_rank` 为 `mail_receivers = filter(mail_receivers, (: SECURITY->query_wiz_rank($1) != WIZ_MORTAL :));`。
- 验证：在带完整目录表的干净临时树上 `lpcc --batch` 编译 `11/11` 全部 `PASS`；`play_survey.py --relogin genesis2023` 启动控制台行由 `2117 -> 1783`（`item_database:559` `39->0`、`pier_log` `29->0`、`move.lpc` `~25->0`、`ghost_player` `1->0`、`unique` `2->0`、`smis_room`/`merchant make_bearer`/`statserv` 均清零），`walk`（`107/107` 房、`57` 步）与 `combat`（`5` 目标、`150` 行、`75` 步）均 `done` 零崩溃；下游新露出的 `quest_handler.lpc`、`axe_low.lpc`、`sponsor_tree.lpc:39` 与 `trigaction.lpc:111` 留待下轮清理。

## 2026-12-15 `.c`/加载、`previous_object(-n)` 兼容、`/lib/keep` 清扫与运行期清零（Cycle 6）

- **核心 `master` / `simul_efun` 与运行目录修复**：
  - `secure/master.h:21` & `secure/master.lpc:723-755`：将 `valid_read()` 返回类型改为 `mixed` 并新增 `func == "load_object"` 分支——在保留 `binaries`/`data` 权限控制前提下允许 `preload_boot()` 降权加载，并将已更名为 `.lpc` 的显式 `".c"` 加载路径通过 `efun::file_size()` 透明重定向至 `.lpc`，一并消除 `3` 处 `*Read access denied.` 与 `huntclub_joinrm`/`east_pier2`/全库显式 `.c` 载入失败。
  - `secure/simul_efun.lpc:1907-1915, 2637-2678`：为 `present()` 补 `!stringp(str) && !objectp(str)` 守卫；修复 `calling_object()` 并于文件末尾新增 `previous_object(int depth)` 覆盖，按 CD-driver 语义将负索引 `-n` 映射为 `efun::previous_object(1 + n)`（经 EOF 放置保持内部 `previous_object()` 不偏移），消除实测中由 `horowitz` 触发的 `183` 次 `/std/living/description.lpc:318` `*Trying to put array in object`。
  - `scripts/wasm_keep_dirs.txt`：`genesis2023` 新增 `d/Avenir/log/misc`（`84 -> 85` 项），消除 Avenir 多柄神兵 `create()` 写日志权限阻断。
- **定向编译阻断与 `/lib/keep` 冗余继承清扫**：
  - 修复 `d/Emerald/quest_handler/quest_handler.lpc`（CDlib `&` 偏闭包与裸 `capitalize` 改 FluffOS `(: ... :)`）、`d/Sparkle/area/city/auction/npc/auctioneer.lpc`（`case` 块作用域与 `try/catch`）、`d/Gondor/guilds/rangers/soul/{collect,emotes,mark,obscure,rhear}.lpc`（打通 `rangers_soul.lpc`）、`d/Krynn/guilds/sohm/souls/common_spell_soul.lpc`（保留字 `in -> heap_n`）、`sys/global/cmdparse.lpc:354`、`d/Genesis/specials/examples/std_magic_lib.lpc`、`d/Shire/common/lib/stringfuns.lpc`（关键字 `in -> str` 与 `smart_replace` 可变参）、`d/Gondor/common/obj/herbpouch.lpc` 及 `d/Avenir/inherit/weapon.lpc:521-548`。
  - 对全树含 `inherit "/lib/keep"` 的物件进行批扫并清理 `nomask` 重复继承（逐档复验淘汰 `26` 个尚存预存/缺失父类错误的条目后保留 **`1,121` 份 `lpcc` 全通过文件**，含 `/std/bow.lpc`、`d/Rhovanion/common/weapons/{axe_low,pole_low}.lpc` 与 `d/Ansalon/balifor/flotsam/obj/weapon/long_dagger.lpc`）。
- **高频运行期报错清零（`26` 份源码，全部保持原 `LF` / `UTF-8`）**：
  - 修复 `sponsor_tree.lpc:39`（`12->0`）、`std/act/trigaction.lpc:88`（`4->0`）、`d/Genesis/lib/commodity.lpc:91`（`4->0` 并解锁 8 份 Krynn 装备）、`d/Krynn/std/room.lpc:110`（`3->0`）、`d/Raumdor/std/room.lpc:37`（`2->0`）、`std/room/description.lpc:158`（`2->0`）、`std/armour.lpc:189`（`2->0`）、`rat.lpc:202`（`2->0`）、`clock.lpc:86`（`2->0`）、`admin.lpc`（`2->0`）、`coffin.lpc`（`prev_count--` -> `prev_count++` 与 `TP` 守卫）、`idleness.lpc:11`、`alley.lpc`、`new_outside_base.lpc:40`、`std/heap.lpc:315`、`mirkwood/master.lpc:487`、`cabinet.lpc:105,116`、`arch_room.lpc`、`aod/obj/master.lpc:818`、`loaf.lpc:21-23`、`jadestone_holm.lpc:583`、`boat.lpc:142-145`、`da_monster.lpc`、`database.lpc` & `item_recovery_lib.lpc` 及 `stable_master.lpc:324,369`。
- **验证**：`lpcc --batch` 验证 `37/37` 核心/修补对象（`description.lpc` 经宿主 `/std/room.lpc` 编译）与 `1,121/1,121` 清理后 `/lib/keep` 文件 **`0 FAIL`**；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1736`、`play_errors=35`、`saved=1`、**`relogin=in:1`**（`0` 运行期错，仅 `1` 条 `#pragma` 告警），总控制台行 `7,556`、未捕获运行期错仅剩 `15` 条且定向错全部清零）；`walk`（`111` 发现、`61` 步、`done` 零报错）与 `combat`（`5` 目标、`62` 发现、`79` 步、`done` 零战斗报错）均顺利完赛。剩余 `/d/Genesis/obj/deposit.lpc`、`/lib/wearable_item.lpc:336`、`/d/Genesis/sys/global/unique.lpc:76` 及 `/d/Terel/std/monster.lpc` 留待 Cycle 7。

## 2026-12-16 Cycle 6 遗留编译阻断与运行期报错清零（Cycle 7）

- **编译阻断与 CDlib 语法修复（`12` 份源码，保留原 `LF` / `UTF-8`）**：
  - `d/Genesis/sys/gem.h:37` & `d/Genesis/obj/deposit.lpc:150-151,919`：改写 `FILTER_GEMS` 与 `deposit` 闭包为 FluffOS `(: ... :)` 并消除 `foreach (string gem_file ...)` 重复局部声明，`deposit.lpc` 编过且在 `combat` 探针彻底清零。
  - `d/Genesis/specials/guilds/souls/spell_manager_soul.lpc:476-477,498`：改写 `&` 闭包为 `(: $1->query_spell_effect_name() == $(effect_name) :)`。
  - `d/Genesis/specials/new/data/data_handler.lpc:16,42,53,74,104`：修正 `[-1]` -> `[<1]` 与 `public status` -> `public int`。
  - `secure/report_central.lpc:106,770,772,925`：修正 `[-1]` -> `[<1]` 与 `foreach` 重复变量声明。
  - `d/Gondor/common/guild/council.lpc:205-245`：为 6 个 getter 补全 `string` 返回类型（打通 `rtoken.lpc`）。
  - `d/Avenir/union/obj/band.lpc:15,252`：移除冗余 `inherit "/lib/keep";` 并改 `container::long` -> `::long`（打通 `case.lpc`）。
  - `d/Terel/include/log_asks.lpc:12-33`：以 `#if 0` 包裹未实现的 `log_asks`，打通 `d/Terel/std/monster.lpc` 与 `d/Terel/silver/caravan/wagon_base.lpc`。
  - `d/Ansalon/goodlund/nethosak/city/npc/rat.lpc:14`：移除冗余 `inherit "/std/combat/unarmed";`（打通 `pier2.lpc`）。
  - `d/Shire/common/obj/{herb_list,herb_pouch}.lpc` & `d/Faerun/obj/herb_list.lpc`：改写 `&check_herb` 闭包、补全 `;` 并移除 `herb_pouch.lpc` 冗余 `/lib/keep`。
- **运行期与尾索引修复（`9` 份源码）**：
  - `lib/wearable_item.lpc`（`check_slot`/`wear_me` 空 `this_player()`/`wearer` 守卫）、`d/Genesis/sys/global/unique.lpc`（`[<1]` 与 `pointerp`/`sizeof` 守卫）、`std/herb.lpc`（`parts[<1]`）、`std/living/inventory.lpc:249,266`（`query_combat_object()` 守卫）、`std/weapon.lpc`（`invoke_wf` + `evaluate(func, wield_func)`）、`d/Krynn/std/draconian.lpc:298`（`TP &&`）、`d/Rhovanion/common/npcs/goblins/rat_gob.lpc:122`（`!objectp(from)`）、`d/Earthsea/events/room_tells.lpc:11-12`（`objectp($1)`）及 `d/Krynn/solamn/palan/ship/pier.lpc:43-50`（`find_living("aridor")` 与目标空指针守卫）。
- **验证**：`lpcc --batch` 验证 `26/26` 目标全部 `PASS`（`0 FAIL`）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1788`、`play_errors=23`、`saved=1`、`relogin=in:8` 仅 `#pragma` 告警、零运行期报错），总未捕获运行期错由 `15` 条降至 `4` 条（仅既有缺失 `/d/Ravenloft` 的 `chisel_man`/`bridge` 与 `recruiter#196` `move.lpc:73-74`）；`walk`（`53` 告警、`61` 步、`done` 零报错）与 `combat`（`5` 目标、`112` 告警、`77` 步、`done` 零报错，`/d/Genesis/obj/deposit.lpc` 清零）均顺利完赛。

## 2026-12-16 预加载/核心/药草袋清零与四项 `lpcc` 批量兼容清扫（Cycle 8）

- **启动/运行期与核心修补（`10` 份 `.lpc` + `wasm_keep_dirs`，保留原 `LF` / `UTF-8`）**：
  - `d/Terel/silver/npc/{chisel_man,body_guard}.lpc`：移除因继承 `caravan_member.c` 导致的冗余 `inherit STDMONSTER;`，同时在 `scripts/wasm_keep_dirs.txt` 为 `genesis2023` 新增 `d/Terel/silver/log`（`85 -> 86`），打通银道商队刷新并消除 `road02.lpc:30` `caravan_clones` 日志权限报错。
  - `d/Krynn/solamn/palan/ship/pier.lpc:45,53`：为 `merchant`/`cleric->move_living("", str)` 补 `stringp(str)` 守卫，消除 `recruiter#196` `move.lpc:73-74` 报错。
  - `d/Krynn/common/npcs/wand_cl_morgion.lpc:58`、`d/Gondor/std/monster.lpc:132-143`、`d/Ansalon/estwilde/plains/10f.lpc:19,32`、`d/Krynn/common/armours/hide_boots.lpc:18,122`（移除冗余 `/lib/keep` 并改 `!pointerp(hitres)`）及 `d/Krynn/icewall/admin/dragonadmin.lpc:360`（补 `if (TP)`）。
  - `cmd/wiz/normal.lpc`（补 `#include <state_desc.h>`、`SS_STAT_DESC -> SD_STAT_DESC`、`:)->` 与 `&ob->remove_object()` 改写为 `(: ... :)` 闭包）与 `cmd/wiz/normal/files.lpc:1300`（`&wildmatch("*.c")` 改写为支持 `.c`/`.lpc` 的 `(: ... :)` 闭包）。
- **药草袋/`:)->`/`/lib/item_expiration`/`[-1]` 修复（`16` 份 `.lpc`）**：
  - 清通上轮遗留全部 `5` 份药草容器（`d/Faerun/obj/{herb_pouch,herbp}.lpc`、`d/Shire/common/obj/herb_sack.lpc`、`d/Shire/herald/herbbag.lpc`、`d/Shire/open/pouch.lpc`）与 `d/Faerun/highroad/bridge/arm/rc_gauntlets.lpc:92,99`（`:)->` 闭包）。
  - 移除 `9/10` 份 `/lib/item_expiration` 冗余继承（`dhwand`、`{blue,green}_ioun_stone`、`{crystalline_skull,kesoit_mask,spectral_war_fan}`、`{dragon_eye,black_dragon_eye,gkeep_spellbook}`，仅 `spectral_phial.lpc` 因另有预存报错回退）并修复 `d/Ansalon/guild/new_pot/rituals/obj/gem_dust.lpc:72` `[-1] -> [<1]`。
- **四项严格 `lpcc` 门控的 CDlib 批量清扫（`190` 份 `.lpc` 由 `FAIL -> PASS`）**：
  - 冗余 `inherit "/std/combat/unarmed";`：`1,023` 候选经基线与复测门控净转绿 **`165`** 份。
  - 冗余 `inherit "/lib/wearable_item";`（含并存 `/lib/keep`）：`274` 候选净转绿 **`12`** 份。
  - `status` 返回/变量声明改 `int`：`78` 基线失败候选净转绿 **`11`** 份。
  - 剩余冗余 `inherit "/lib/keep";`：`635` 候选净转绿 **`2`** 份（`cloak.lpc` 与 `d/Shire/cypress/thalandrone/objects/pouch.lpc`，并为后者 `L34-36` `MONEY_MAKE_*` 补非零随机守卫）。
- **验证**：`lpcc --batch` 验证全数 **`215/215`** 独立可加载修改档 `PASS`（`0 FAIL`，`#include`-only `cmd/wiz/normal/files.lpc` 随 `cmd/wiz/normal.lpc` 通过）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1705`、`play_errors=35`、`saved=1`、`relogin=in:3` 仅 `#pragma` 告警、零运行期错），未捕获运行期错降至 `2` 条（缺失 `/d/Ravenloft` 的 `bridge.lpc` 与 `ltown_ne_mayor.lpc`）；`walk`（`45` 告警、`58` 步、`done` 零报错）与 `combat`（`5` 目标、`52` 告警、`79` 步、`done` 零报错）均顺利完赛。

## 2026-12-16 `binbit.h`/`set_alarmv`、高扇出域基类与 `new` 变量批量修复（Cycle 9）

- **核心/头文件与高扇出域基类（`34` 份源码/头文件，保留原 `LF` / `UTF-8`）**：
  - `secure/simul_efun.lpc:1720-1745`：提取 `__set_alarm_internal()` 保持 `previous_object()` 所有者语义并新增 `set_alarmv()` 兼容层，一次性打通全库 **`158`** 处 `set_alarmv()` 调用（含 `ltown_ne_mayor.lpc` 与 `galian.lpc`）。
  - `d/Rhovanion/lib/binbit.h:42-44`：重命名 `int new` -> `new_val`，结合 `set_alarmv()` 彻底消除 `play_survey` 最后的非缺域运行期错 `ltown_ne_mayor.lpc` 并解锁 6 处调用者。
  - `std/room/exits.lpc:136` & `d/Avenir/inherit/water.lpc`：将 `add_exit()` 首参放宽为 `mixed place`，并将 `>>(void)` 改写为 `public void create_room(void)`、裸函数标识符改写为 `(: ... :)` 闭包。
  - 领域基类 CDlib 语法与闭包修复：`d/Genesis/specials/{targetting,ability}.lpc`、`d/Genesis/magic/{targeting,components}.lpc`、`d/Genesis/lib/commerce.lpc`、`d/Shire/common/lib/{timeroom,rom}.lpc`（`break_it` 参数 `in -> str`，打通 `dwarfroad`/`eastroad` 等）、`d/Shire/eastroad/std/er_base.lpc`、`d/Shire/ns_road/std/{base_road,base_orchard}.lpc`（清理冗余 `HERB_SEARCH` 与 `case "0"` 整数分支）、`d/Shire/lib/{kill_logger,herbalist}.lpc`、`d/Shire/std/{group_cluster,active_monster_base}.lpc`、`d/Kalad/std/{group_cluster,active_monster_base}.lpc`（修复 `cluster` 重声明与 `status`）、`d/Gondor/{anduin/lib/and_funcs,tolfalas/lib/room_funcs,common/lib/potion_shop}.lpc`（消除 `month` 自引用与闭包语法）、`d/Avenir/inherit/{insult,altar}.lpc`、`d/Khalakhor/lib/{knowledge_base,gks/knowledge_base,clan_support}.lpc`、`d/Emerald/std/stddoor.lpc` & `d/Emerald/open/std/stddoor.lpc` & `d/Khalakhor/std/stddoor.lpc`、`d/Krynn/std/std_magic_obj.lpc`、`d/Faerun/herbs/herbsearch.lpc` 及 `d/Earthsea/lib/help.lpc`。
- **`new` 关键字局部变量严格 `lpcc` 门控清扫（`55` 份 `.lpc` 由 `FAIL -> PASS`）**：
  - 全域 `95` 候选（`77` 处 `unexpected L_NEW`）在跳过 `new(` / `->new` / 注释与预处理后重命名为 `new_val`，净转绿 **`55`** 份邮局/行会/NPC 文件，其余未通过项严格回退。
- **验证**：`1,239` 份领域基类扫描可编译率由 `903 -> 954`（`+51`）；最终 `lpcc --batch` 验证全部 **`87/87`** 独立可加载修改档 `PASS`（`0 FAIL`，另 `std/room/exits.lpc` 与 `binbit.h` 分别随 `/std/room.lpc`、`ltown_ne_mayor.lpc` 通过）；`play_survey.py --relogin --port 47100 genesis2023` 达成 **`ERR_TOTAL=0`**（`in`、`17` 步、`boot_errors=1697`、`play_errors=31`、`saved=1`、`relogin=in:9` 仅 `#pragma` 告警、零未捕获运行期错），`walk`（`54` 告警、`58` 步、`done` 零报错）与 `combat`（`5` 目标、`53` 告警、`77` 步、`done` 零报错）均顺利完赛。

## 2026-12-16 高扇出域基类、技能训练器与三项 `lpcc` 门控清扫（Cycle 10）

- **高扇出域基类与训练器修复（`22` 份 `.lpc`，全部保持原 `LF` 行尾）**：
  - 核心/专精与法术基类：`d/Genesis/specials/std/damage.lpc:1289-1290` & `d/Calia/gelan/cadet/specials/donk.lpc:61-62`、`d/Genesis/magic/spellcasting.lpc`（`static -> nosave`、`&operator`/`filter_kill_access`/`not @` 改 `(: ... :)`、函数变量调用改 `evaluate()`，打通 `Krynn/std/{aurak,bozak}.lpc` 等 `48` 子类）、`d/Genesis/specials/components.lpc`、`d/Genesis/specials/spell_targetting.lpc:143`、`d/Genesis/newmagic/components.lpc` 及 `d/Genesis/specials/std/regeneration_obj_base.lpc`（`status -> int/void` 与 `(: do_regeneration :)`）。
  - 领域基类与训练器：`d/Sparkle/lib/mover_object.lpc`（`(: remove_object :)` 与空 `get_replacement_file()` 守卫）、`d/Avenir/inherit/{emote_hook,hair_eyes,unarmed_enhancer,shop}.lpc`（`case` 块作用域、`?:` 展开、`armour_filter/weapon_filter(ob)`）、`d/Emerald/lib/search.lpc`、`d/Faerun/lib/herbalist.lpc:488`、`d/Shire/eastroad/std/vill_base.lpc:16`、`d/Gondor/std/water/boat.lpc:240`、`d/Terel/std/shop.lpc:150-158`（`keeper_file` 守卫）、`4` 份 `sk_filter_learn` 训练器（`d/{Cirath/std/shiva_train,Kalad/lib/train,Khalakhor/lib/train,Raumdor/lib/shiva_train}.lpc`）及 `d/Genesis/start/human/sparkle/train/skill_raise.lpc`（另回退缺勾子的 `d/Cirath/lib/train.lpc`）。
- **三项严格 `lpcc` 门控批量清扫（`78` 份 `.lpc` 由 `FAIL -> PASS`）**：
  - Sweep A `#include </sys/...>` -> `<...>`：`68` 基线失败候选中净转绿 **`50`** 份（`18` 份含预存错误回退）。
  - Sweep B 保留字变量 `in -> in_val`（词法器跳过注释、字面量、预处理、成员访问及 `foreach` 头部）：`33` 处 `unexpected L_IN` 候选中净转绿 **`23`** 份纯变量名文档（严格回退含 `d/Kalad/common/wild/pass/citadel/level4/d2.lpc` `"@@in"` VBFC 函数名在内的 `10` 份文档）。
  - Sweep C Elvis 运算符 `?:` 展开：`9` 候选中净转绿 **`5`** 份（`{Ansalon/guild/{new_pot,pot},Faerun/guilds/fire_knives}/obj/rack_list.lpc`、`d/Avenir/common/city/bath/obj/priv_key.lpc`、`d/Avenir/common/city/zigg/lib/clothmaker.lpc`）。
- **验证**：`1,239` 份领域基类扫描可编译率由 `954 -> 983`（`+29`，`256 FAIL`）；`lpcc --batch` 验证全数 **`100/100`** 修改档 `PASS`（`0 FAIL`）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1690`、`play_errors=26`、`saved=1`、`relogin=in:8` 仅 `#pragma` 告警、除既有缺 `/d/Ravenloft` 的 `bridge.lpc` 外零未捕获运行期错），`walk`（`45` 告警、`done` 零报错）与 `combat`（`5` 目标、`50` 告警、`done` 零报错）均顺利完赛。

## 2026-12-16 高扇出域基类突破 1,000+ 与 `class`/`notify_fail` 批量清扫（Cycle 11）

- **高扇出域基类与头文件修复（`26` 份源码/头文件，全部保持原 `LF` 行尾）**：
  - 核心/专精与法术基类：`d/Genesis/specials/new/targetting.lpc`（`evaluate(unaffected, ...)` 与 `filter_present` 改 `(: ... :)`，打通 `8` 项专精子类）、`d/Genesis/specials/spell.lpc:1053,1116,1189,1207`、`d/Genesis/newmagic/targeting.lpc:377`、`d/Genesis/specials/std/block_lib.lpc:222-223` 及 `{Gondor/std,Genesis}/steed/steed.lpc`（补全 `evaluate(msg_function)`、`is_not_driver_hook`/`steed_is_tired_hook`/`invalid_dest_hook`/`rider_name`/`do_dismount` 闭包，打通 `air_steed.lpc`）。
  - 领域基类与头文件：`d/Calia/lib/move.lpc:65`（`mixed argv...`，打通 `Calia/std/room.lpc`）、`d/Earthsea/lib/commands.lpc:120,130,349,363`、`d/Faerun/lib/alchemist.lpc:535`、`d/Faerun/phlan/std/base_phlan_outdoor.lpc:19` & `d/Shire/maggot/lib/base_example.lpc:18`（移除重复 `inherit HERB_SEARCH;`）、`d/Faerun/std/faerun_npc.lpc:16`（移除因 `assist_friend` 引起的重复 `/std/monster`）、`d/Faerun/std/obj/wand.h`（补 `WAND_POOF`/`WAND_MANA`，打通 `wand`/`base_wand`/`wand_strength`）、`d/Gondor/common/lib/mbase.lpc:294,301`、`d/Gondor/lebennin/std/base.lpc:27-30`、`d/Khalakhor/lib/seamstress/seamstress.lpc`、`d/Shire/lib/map_serv.lpc`、`d/Shire/common/lib/shireroom.lpc`（`int qtime()`、`mixed argv...`、`in_val`）、`d/Avenir/union/lib/{library,book}.lpc`（重声明、`[-1]`、`new`、`foreach`、`notify_fail(..., 0)`）、`d/Shire/moria/lib/{monster,new_monster}.lpc`（`new -> new_idx`）、`d/Avenir/inherit/{magic_scroll,tent_inside}.lpc` 及 `d/Avenir/common/bazaar/{NPCS/imlis,intr/lapstore}.lpc`。
- **严格 `lpcc` 门控批量清扫（`29` 份 `.lpc` 由 `FAIL -> PASS`）**：
  - Sweep A `class` 关键字变量 `-> cls_val`：`25` 候选中 `5` 处自报错文档转绿 **`4`** 份（`spell_effect_object.lpc`、`{Gondor/common/lib,Krynn/rastlin/missile}/projectile.lpc`、`moria/npc/dragon.lpc`）。
  - Sweep B `ref` 关键字变量：`8` 候选无自身 `L_REF` 阻断，零误改。
  - Sweep C `notify_fail(msg, 0|1)` 括号平衡去二参（同步修复 `d/Faerun/guilds/drow/{race/admin,rooms/base_room}.lpc` Elvis `?:`）：`45` 目标文档净转绿 **`25`** 份（`20` 份含预存错误回退）。
- **验证**：`1,239` 份领域基类扫描可编译率由 `983 -> 1,017`（**`+34`**，`222 FAIL`）；`lpcc --batch` 验证全数 **`55/55`**（`54` 修改 `.lpc` + `wand.lpc` 覆盖 `wand.h`）`PASS`（`0 FAIL`）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1720`、`play_errors=30`、`saved=1`、`relogin=in:5` 仅 `#pragma` 告警、零本次修改引发错误；既有预加载偶然暴露 `yearling.lpc:93`），`walk`（`60` 发现含既有 `jband.lpc:70`/`ltown_ne_mayor.lpc:91`、`done`）与 `combat`（`5` 目标、`58` 告警、`done` 零报错）均顺利完赛。

## 2026-12-16 运行期隐患清除与 CDlib 闭包 / 菱形继承批量突破（Cycle 12）

- **运行期与高扇出专精/领域基类修复（`44` 份 `.lpc`，全部保持原 LF/CRLF 行尾）**：
  - 实测运行期错误清零：`d/Kalad/common/port/npc/yearling.lpc:93`（`MONEY_MAKE_SC(random(20))` 零值守卫）、`d/Avenir/common/bazaar/Obj/worn/jband.lpc`（`wear()` 在无 `TP` 时退回 `wearer`、`remove()` 判空、`leave_env()` 补 `objectp(from)`）、`d/Rhovanion/common/rhun/npc/ltown_ne_mayor.lpc:91`（`!objectp(from)` 守卫），并消除 `d/Krynn/tant/std/{forest_base,valley_base}.lpc:27` 随机遇敌空对象解引用。
  - 核心专精与高扇出基类：`d/Genesis/specials/new/components.lpc`（`evaluate(component_list, actor)` + `(: filter_components($1, $(actor)) :)`，一次性打通 `8` 项专精子类）、`d/Faerun/std/drow_npc.lpc:61-62`（打通 `2` 项基类）、`d/Gondor/elessar/lib/herb.lpc`（`#include <files.h>` 补 `RESISTANCE_FILE`/`POISON_FILE`，打通 `2` 项基类）、`d/Genesis/specials/std/{backstab,blind_obj_base,blind_sh,block,block_sh,combat_special_base,interrupt_obj_base,interrupt_sh,stun_sh}.lpc`（`status -> int`、去重 `m_interruptSpecial`、闭包重写）、`d/Faerun/highroad/std/base_common.lpc`（移除重复房间继承并补 `this_object()->` 限定，一次性打通 `5` 项区域房间基类）、`d/Gondor/erech/std/path.lpc`、`d/Shire/{longbottom/lib/base_common,hobbiton/lib/base_outside}.lpc`、`d/Calia/std/leftover_pack.lpc`、`d/Sparkle/lib/mover_shadow_{layman,occupational}.lpc`、`4` 份 `herbalist`（`d/{Cirath/std,Faerun/lib/*_old,*_work,Shire/cypress/lib}/herbalist.lpc`）、`d/Cirath/std/armwep.lpc`、`d/Calia/lib/{utility,telltimer}.lpc`、`d/Faerun/lib/{commands,telltimer,kill_logger}.lpc`、`d/Cirath/lib/commands.lpc`、`d/Emerald/{open/std/room,std/pier_room}.lpc`、`d/Faerun/highroad/std/base_orchard.lpc`、`d/Earthsea/lib/{basic_special,craftsman,guild_room,guild_room2}.lpc` 及 `d/Shire/cypress/lib/{herbsearch,kill_logger}.lpc`。
- **四项严格 `lpcc` 门控批量清扫（净增 `141` 份 `.lpc` 由 `FAIL -> PASS`，全数补丁经逐行人工审计）**：
  - Sweep A `FAERUN_OUTDOOR_BASE` / `FAERUN_INDOORS_BASE` 重复继承移除：`28` 失败候选中净转绿 **`26`** 份（`2` 份回退；仅在 `FAERUN_OUTDOOR_BASE` 子类中移除 `HERB_SEARCH`）。
  - Sweep B `protected` 关键字参数/变量改名为 `protected_ob`：`5` 候选中净转绿 **`1`** 份（`d/Gondor/common/lib/protection.lpc`）。
  - Sweep C `&fn(, arg...)` 偏应用闭包改写为 `(: fn($1, ...) :)`（作用域精确识别局部变量加 `$(...)`）：`179` 目标中净转绿 **`89`** 份（`90` 份含其他预存错误回退）。
  - Sweep D `&operator(==/!=)` @ 组合表达式改写为 `(: ... :)`：`45` 目标中净转绿 **`25`** 份（`20` 份回退）。
- **验证**：`1,239` 份领域基类扫描可编译率由 `1,017 -> 1,083 PASS`（**`+66`**，`156 FAIL`，零真实回归）；`lpcc --batch` 验证全数 **`185/185`** 修改档 `PASS`（`0 FAIL`）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1691`、`play_errors=30`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警），`walk`（`41` 仅编译告警、`54s`、`done`、`0` 运行期错）与 `combat`（`5` 目标、`42` 发现、`74s`、`done`）均顺利完赛。

## 2026-12-16 领域基类清扫与无参函数指针批量重写（Cycle 13）

- **高扇出领域基类、专精与运行期修复（`42` 份档案：`41` `.lpc` + `d/Shire/common/lib/goodkill.h`，全数保持原 LF/CRLF 行尾）**：
  - 核心专精与数学/船只库：`d/Genesis/specials/new/ability.lpc`（改写 `&adjust_ability_on_{hunt,move}`、`&operator`/`not @` 与 `&Ability_resist` 闭包，`status -> int`，`call_self` 改用 `this_object()->disable_pvp_abilities(actor)`，重构重复局部变量 `target -> t`，打通 `7` 项专精与领域基类）、`d/Genesis/specials/new/{resist,resist_new}.lpc`（`int *compound -> mixed *`）、`d/Genesis/specials/lib/calculations.lpc`、`d/Genesis/specials/debugger/debugger_tell.lpc`（补齐 `case` 块作用域 `{}`）、`d/Genesis/lib/getopt.lpc` 与 `d/Genesis/gsl_ships/std/captain.lpc`。
  - 区域/公会基类与工具：`d/Gondor/{std/guild_rack,std/water/inside_boat,std/library/bbook,common/lib/follow_shadow,dol_amroth/lib/garden,erech/std/vale,lebennin/std/patrol_path,lorien/std/dimrill_base_test}.lpc`（其中 `dimrill_base_test.lpc` 修复两处分号及 `set_items_far_dimrill()` 笔误）、`d/Faerun/{sea/std/water,sunken_ruins/std/water,chult/std/base_chult_indoor}.lpc`、`d/{Khalakhor,Raumdor}/lib/{commands,library,gks*/pathfinder}.lpc` 及 `d/Khalakhor/lib/gks_new/{information_base,knowledge_base}.lpc`、`d/Raumdor/lib/routines.lpc`、`d/Krynn/{tharkadan/std/hill_dwarf_base,tharkadan/std/theiwar_dwarf_base,qualinesti/std/q_forest_base,std/act/item_drop}.lpc`、`d/Krynn/tant/std/{road_base,sewer_base}.lpc:27`（补齐与 `forest_base`/`valley_base` 一致的 `if (monster)` 随机遇敌判空守卫，彻底消除 `tant` 基类 50% 波动）、`d/Rhovanion/lib/{mapclean,map_serv}.lpc`、`d/Shire/{lib/mapclean,lib/tell_funcs,std/active_team_base}.lpc`、`d/Shire/common/lib/goodkill.h`（补齐返回值类型 `int` 与 `return 0;`）、`d/Terel/std/{chain,rope}.lpc`，以及 `d/Cirath/std/board.lpc`（改用 `WIZ_RANK_MAX_LEVEL(WIZ_LORD) + 1` 与 `WIZ_RANK_MAX_LEVEL(WIZ_RETIRED)` 对齐 `query_wiz_level()`）。
  - 按计划略过：`d/Calia/std/board_lock.lpc`（依赖 `/std/board.lpc` 私有成员 `headers`）与 `d/Shire/common/lib/lib.lpc`（非 UTF-8 原生字节与缺失外部头文件）。
- **两项严格 `lpcc` 门控批量清扫（净增 `345` 份 `.lpc` 由 `FAIL -> PASS`，全数补丁经逐 hunk 自动及人工审计）**：
  - Sweep A `&->method(args...)` -> `(: $1->method(...) :)`：过滤 `@` 组合后仅命中 `2/153` 份失败候选，未产生纯转绿提交（`0/2`）。
  - Sweep B `&fn()` -> `(: fn :)`：在排除缺失头文件与 `nomask` 冲突文件后的 `735` 份可测失败候选中净转绿 **`345`** 份（`402` 个 hunk 合计 `810` 处 1 对 1 替换，零注释/字符串/位运算误伤，其余 `390` 份含预存错误回退）。
- **验证**：`1,239` 份领域基类扫描可编译率由 `1,083 -> 1,125 PASS`（**`+42`**，`114 FAIL`，零回归）；`lpcc --batch` 验证全数 **`388/388`** 检查（`386` 份修改 `.lpc` + `waymeet_hobbitmaker.lpc`/`hobbitmaker.lpc` 覆盖 `goodkill.h`）`PASS`（`0 FAIL`）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1700`、`play_errors=33`、`saved=1`、`relogin=in:5` 仅 `#pragma` 告警），`play_walk_probe.py`（`112` 仅编译告警、`0` 运行期错）与 `play_combat_probe.py`（`54` 仅编译告警、`0` 运行期错）均完赛，且无任何本次修改文件报错。

## 2026-12-16 跨对象默认参数闭包、`Minas` 街道与 `@`/`set_alarm` 批量迁移（Cycle 14）

- **Gondor 时钟跨对象默认参数与 `29` 份定向基类修复（全部保持原 LF/CRLF 行尾）**：
  - Gondor 时钟与 `Minas` 街道体系（`4` 份 `.lpc`）：定位 FluffOS `apply.cc:342` 按调用者上下文求值 `: (: ... :)` 默认参数闭包导致的跨对象调用串表/深递归根因；将 `d/Gondor/common/mordor/sys/clock.lpc`（`22` 处，并补充 `MORDOR_LOG` 目录存在检查 + `catch()` 消除启动写日志报错）与 `d/Gondor/common/obj/clock.lpc`（`6` 处）统一改写为 `varargs` + `undefinedp()` 体内默认值；为 `d/Gondor/minas/lib/street.lpc` 补充 `stringp(Circle)`/`stringp(Street_Type)` 蓝图空值守卫，并消除 `d/Gondor/minas/lib/street_funcs.lpc:12` 对 `street.lpc` 的重复菱形继承（改为 `public int add_item(mixed names, mixed desc);`），一举打通 `street_funcs.lpc` 与 `e2crc6.lpc`。
  - 其余 `25` 份定向基类与闭包修复：`d/Avenir/common/lib/sober.lpc`、`d/Calia/eldoral/std/tunnel_base.lpc`、`d/Calia/sea/beach/cliff/base_cliff_room.lpc`、`d/Emerald/keep/std/keep_master.lpc`、`d/Faerun/{lib/quest_helper,neverw/std/base_common}.lpc`、`d/Genesis/specials/{guilds/guild_tester_soul,new/combat_ability,new/magic/spells/objs/spell_obj_lib}.lpc`、`d/Gondor/{common/lib/shop,lorien_old/lib/lor_funcs,minas/lib/{ingate,outgate},rohan/isengard/igard/lib/tapestry_funcs}.lpc`、`d/Kalad/{lib/{library,team_protect},std/{more,steed/steed}}.lpc`、`d/Krynn/std/archive/{monster090831,monster180923}.lpc`、`d/Shire/{cypress/lib/hunting_shadow,lib/hunting_shadow,moria/lib/funny}.lpc`、`d/Sparkle/lib/mover_room.lpc` 及 `d/Terel/std/meats.lpc`。（另跳过 `#include` 片段 `d/Khalakhor/lib/terrain_objects.lpc` 与残稿 `d/Gondor/lorien/std/dell_base.lpc`。）
- **严格 `lpcc` 门控的 `@` 与三参数 `set_alarm` 批量迁移（净增 `202` 份 `.lpc` 由 `FAIL -> PASS`，全数经审计与 EOL 校验）**：
  - Sweep A（`@` 组合：`not @ &->method(...)`、`ident @ &->method(...)`、`not @ bare_fn`、`not @ &fn(...)`/`&obj->method(...)`）：`119` 候选中净转绿 **`46`** 份（`73` 份回退）。
  - Sweep B（三参数 `set_alarm(..., &...)` 改 `(: ... :)` 并按词法作用域捕获局部变量及 `this_player`/`TP`/`this_interactive`/`TI`/`previous_object`/`PO`）：`341` 基线失败候选中净转绿 **`156`** 份（`185` 份回退；全数 hunk 平衡与上下文捕获自动及人工复核零异常）。
  - Sweep C（`Calia` 悬崖 `&fn()`）：`0/12`（`cliff*.lpc` 另存在既有 `item_expiration_break` 菱形继承阻断，按门控全数回退）。
- **验证**：`lpcc --batch` 验证全数 **`231/231`** 修改档 `PASS`（`0 FAIL`），`32/32` 定向核验集（含 `street_funcs.lpc` 与 `e2crc6.lpc`）零 `mordor/log/clock` 报错；`1,239` 份领域基类扫描可编译率由 `1,125 -> 1,149 PASS`（**`+24`**，`90 FAIL`，零本次回归，确认 `marsh_base{,_211013}.lpc` 为 `HEAD` 既有 `random(5)` 随机遇敌波动）；`play_survey.py --relogin --port 47100 genesis2023` 通过（`in`、`17` 步、`boot_errors=1711`、`play_errors=26`、`saved=1`、`relogin=in:8` 仅 `#pragma` 告警），`play_walk_probe.py`（`118` 条发现中仅 `5` 行既有缺失 `/d/Ravenloft` 的 `bridge.lpc` 报错）与 `play_combat_probe.py`（`59` 条仅编译告警、`0` 运行期错）均 `0` 本轮新增报错完赛。
## 2026-12-16 `d/Genesis/specials/new/` 法术引擎、`Calia` 悬崖区与 `&`/2参数 `notify_fail` 批量迁移（Cycle 15）

- **定向基类、`d/Genesis/specials/new/` 法术引擎与跨对象默认参数修复（`63` 份 `.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `d/Genesis/specials/new/` 法术/专精引擎与示例基类（`22` 份 `.lpc`）：将函数指针变量直接调用改写为 FluffOS `evaluate(...)`（含 `(float)`/`(int)` 严类型转换）与 `(: ... :)`（`resource.lpc`、`ability.lpc`、`components.lpc`、`magic/spell.lpc` 另修正 `query_ability_resource_factor` 冗余检查与 `int class -> cls`、`centralized_spell.lpc`、`centralized_spell_new.lpc`、`harm.lpc`、`heal.lpc`、`slow.lpc`、`plant.lpc`、`shatter.lpc`、`featherweight_obj.lpc`、`evade_obj_base.lpc`、`reflect_obj_base.lpc`、`turn_*_shadow.lpc` ×4），批量转换上述法术基类中的 `status -> int` 及 `@`/`&operator`，并将 `shadow_obj.lpc:116,121-126` 对象方法引用改为 `(: call_other, Shadow_Obj, "..." :)`，同时更新 `d/Genesis/specials/examples/grimoire_aquablast_spell.lpc`，一举打通全部 `4` 份示例法术域基类（`grimoire_{aquablast,demonfethos,light}_spell.lpc`、`wand_example_light_spell.lpc`）。
  - `Calia` 海滩悬崖区（`30` 份房间 `.lpc` + `d/Calia/sea/creatures/unlucky_fisherman.lpc:712`）：移除 `cliff{0..4}_{0..4}.lpc`、`cliff_ledge.lpc` 与 `rocks{1..4}.lpc` 中与 `BASE_CLIFF`/`ROOM_TELL` 冲突的冗余 `inherit "/std/room";`，迁移 `&navigate_cliff()`/`&calc_fatigue()`/`&enter_cave()` 为 `(: ... :)`，并为 `unlucky_fisherman.lpc` 补充 `objectp(from) && living(from)` 空值守卫。
  - 其余域基类与跨对象 `: (: ... :)` 默认参数修复（`10` 份 `.lpc`）：`d/Krynn/xak/std/marsh_base{,_211013}.lpc:44`（`if (objectp(monster))` 消除 `random(5)` 遇敌波动，`10/10` 复测零抖动）、`d/Earthsea/lib/test.lpc`（`sort_array(..., "gt")`）、`d/Khalakhor/std/obj/tree.lpc`、`d/Cirath/lib/{element_damage,log_npc_kills}.lpc`、`d/Gondor/elessar/lib/gherb.lpc`、`d/Genesis/lib/scheduler.lpc`；并将 `std/board.lpc:542`、`d/Krynn/common/clock/clock.lpc:481`、`d/Avenir/tools/room_maintenance.lpc:62,90` 与 `secure/gog_accounts.lpc:240` 的默认参数闭包改写为 `undefinedp()` 体内默认值。
- **三项严格 `lpcc` 门控的 `&` 闭包与二参数 `notify_fail` 批量迁移（净增 `170` 份 `.lpc` 由 `FAIL -> PASS`，全数经语法平衡与 EOL 审计）**：
  - Sweep A（房间/物品/动作 `&` 闭包 `set_long`/`add_item`/`add_cmd_item`/`add_exit`/`add_action`/`add_ask`/`add_prop`）：`250` 基线失败候选中净转绿 **`88`** 份（`162` 份回退）。
  - Sweep B（法术与高阶 `&` 闭包 `set_spell_resist`/`set_spell_time_factor`/`input_to`/`edit`/`filter`/`map`）：`217` 基线失败候选中净转绿 **`57`** 份（`160` 份回退）。
  - Sweep C（`set_alarm` 与二参数 `notify_fail(expr, 0|1)` 组合清扫）：`143` 基线失败候选中净转绿 **`25`** 份（`118` 份回退）。
- **验证**：`lpcc --batch` 验证全数 **`233/233`** 修改档 `PASS`（`0 FAIL`）；`1,239` 份领域基类扫描可编译率由 `1,149 -> 1,159 PASS`（**`+10`**，`80 FAIL`，`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1706`、`play_errors=27`、`saved=1`、`relogin=in:2` 仅 `#pragma` 告警），`play_walk_probe.py genesis2023 --port 47120`（`112` 仅告警、`0` 未捕获运行期错）与 `play_combat_probe.py genesis2023 --port 47220`（`50` 仅告警、仅 `1` 条既有缺失 `/d/Ravenloft` 的 `bridge.lpc` 报错）均 `0` 本轮新增报错完赛。

## 2026-12-16 `d/Genesis/specials/new/` 剩余专精、`monks` 菱形默认参数与 `204` 份闭包批量迁移（Cycle 16）

- **定向基类、`d/Genesis/specials/new/` 与跨对象/菱形默认参数修复（`31` 份修改 `.lpc` + `1` 份连带转绿 `lib.bk/voting.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `d/Genesis/specials/new/` 剩余 `status -> int`、`@`、`&` 与头文件修复（`6` 份 `.lpc`）：`effects/ailments/{blind_obj_base,blind_sh,interrupt_obj_base}.lpc`（清理 `interrupt_obj_base.lpc:65` 重复 `nosave object m_interruptSpecial;`）、`effects/boons/regeneration_obj_base.lpc` 与 `melee/{backstab,missile_functions}.lpc`（补充 `#include <math.h>` 与 `(: filter_bow :)`；跳过含未实现 `atan2()` 的 `effects/stasis.lpc`）。
  - 实时探针与域阻断修复（`6` 份 `.lpc`）：`d/Rhovanion/common/rhun/stown3/bridge.lpc`（移除缺失的 `/d/Ravenloft/guild/liches/tomes/tomeskill.h` 头文件并用 `file_size("/d/Ravenloft/shrines/shrine4.lpc") > 0` 守卫 `do_touch()`，彻底清零实时探针中 `bridge.lpc` 的 `/d/Ravenloft` 报错）、`d/Avenir/union/cerem/{ceremony,ceremony_of_promotion,ceremony_of_the_flame}.lpc`（改 `varargs` + `undefinedp()`）、`d/Emerald/docks/npc/traveller.lpc` 与 `d/Sparkle/area/jade/obj/throwable_item.lpc`。（另跳过未完成草稿 `d/Shire/moria/lib/armour.lpc` 与缺失公会钩子的 `d/Cirath/lib/train.lpc`。）
  - 跨对象及菱形继承 `: (: ... :)` 默认参数迁移（`19` 份修改 `.lpc` + `1` 份连带 `PASS`）：`4` 份 `block_steed.lpc`（`d/Genesis/steed/{,new/}block_steed.lpc`、`d/Kalad/{std/,}steed/block_steed.lpc`，改 `undefinedp()` + `evaluate(message_fun, ...)`）、`2` 份留言板（`d/Gondor/common/guild2/obj/mage_board.lpc:596`、`d/Sparkle/guilds/mercs/obj/custom_std_board.lpc:520` `long()` 参数改 `undefinedp()`）以及 `13` 份 `d/Genesis/guilds/monks/` 文件（`lib/{support,votelib,voting,monklib,test,bk2}.lpc`、`lib.bk/{support,votelib,monklib,test,bk2}.lpc`、`lib.bk2/{monklib,bk2}.lpc`，消除 FluffOS `#__...` 合成 `nomask` 默认参数在菱形继承下的重定义冲突，并使未改动的 `lib.bk/voting.lpc` 连带通过 `lpcc` 编译；`voting.lpc` 另补全 `set_alarm` 与 `monklib`/`test` 函数指针闭包）。
- **三项严格 `lpcc` 门控的闭包与语法批量迁移（`204` 份 `.lpc` 由 `FAIL -> PASS`，全部经括号/闭合平衡与原 EOL 审计）**：
  - Sweep A（房间/物品/动作 `&` 闭包：`set_long`/`add_item`/`add_cmd_item`/`add_exit`/`add_action`/`add_ask`/`add_prop`）：`300` 份基线失败候选中净转绿 **`64`** 份（`236` 份回退）。
  - Sweep B（集合、法术与交互 `&` 闭包：`filter`/`map`/`set_spell_resist`/`set_spell_time_factor`/`input_to`/`edit`/`add_emote_hook`/`add_cact`/`sort_array`/`get_answer`/`set_aggressive`/`for_each`/`applyv`/`add_tell` 等）：`246` 份基线失败候选中净转绿 **`80`** 份（`166` 份回退）。
  - Sweep C（`@` 多段组合、独立 `&operator`、常规 `&` 闭包与二参数 `notify_fail(expr, 0|1)` 组合清扫）：`179` 份基线失败候选中净转绿 **`60`** 份（`119` 份回退）。
- **验证**：`lpcc --batch` 验证全数 **`236/236`** 检查（`235` 份修改 `.lpc` + 连带转绿的 `lib.bk/voting.lpc`）`PASS`（`0 FAIL`）；`1,239` 份领域基类扫描维持 **`1,159 PASS / 80 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1705`、`play_errors=34`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警），`play_walk_probe.py genesis2023 --port 47120`（`59` 仅告警、`0` 运行期错）与 `play_combat_probe.py genesis2023 --port 47220`（`114` 仅告警、`0` 运行期错，`bridge.lpc`/`/d/Ravenloft` 报错归 `0`）均 `0` 本轮新增报错完赛。

## 2026-12-16 清零 `d/Genesis/specials/new/`（`stasis.lpc`）、`+9` 领域基类与 `49` 份闭包/操作符迁移（Cycle 17）

- **定向基类、`stasis.lpc` 与跨对象默认参数修复（`23` 份修改文件：`22` `.lpc` + `d/Gondor/travel_system/defs.h`，解锁 `+9` 领域基类 + `libs_player.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `d/Genesis/specials/new/effects/stasis.lpc`（全数完成 `d/Genesis/specials/new/` 迁移）：基于 FluffOS `atan()` 补充象限感知 `atan2_f()` 辅助函数，统一转换 `status -> int`、避开保留字 `float *new -> new_pos`、改写 `(mixed *argv...)` 变参签名以及 `applyv((: ... :), ...)` / `@` / `&operator` / `&rad2deg` / `&deg2rad` / `remove_object` 闭包。
  - `9` 份领域基类与库解锁（`11` 份修改文件）：`d/Gondor/travel_system/{defs.h,lib/traveller.lpc,std/std_room.lpc}`（清理 `defs.h:10` 多余 `)`，修正 `#include "../defs.h"` 与 `travel()` 默认参数）、`d/Faerun/std/obj/wand.lpc`（恢复 `set_wand_effect()` 从而连带转绿 `d/Faerun/std/obj/WoC.lpc`）、`d/Shire/lib/battle_tactics.lpc`（`varargs int shire_break_weapon(object ob)` 空值守卫与闭包回调）、`d/Shire/{,cypress/}lib/container_list.lpc`（补充 `BACKPACK_SUBLOC`、闭合 `show_subloc()` 缺失右花括号并改用 `this_object()->short()`/`show_sublocs()`）、`d/Shire/common/lib/lib.lpc`（修正 `REPLACE_BACK` 原始 Latin-1 字节为有效 UTF-8 `"œœ"`/`"¯"` 并重命名保留字参数 `in -> in_str`）、`d/Rhovanion/lib/ere1.lpc`（`set_area -> set_region`）、`d/Gondor/lorien/std/bk_dimrill_base.lpc`（`LL_OBJ_DIR -> LORIEN_DIR_OBJ`）及 `d/Sparkle/guilds/monks/sys/libs_player.lpc`（`#include </std/combat/combat.h>` -> `"/std/combat/combat.h"`）。（跳过写权限受限的 `thornhold_return_quest.lpc`、依赖已废弃 `/std/drink` 接口的 `potion.lpc`、缺失 `consume_text` 的 `terel_herb.lpc` 以及 `#include` 片段 `shadow_base_combat*.lpc`。）
  - `11` 份跨对象 `: (: ... :)` 默认参数迁移（`varargs` + `undefinedp()`）：`d/Faerun/guilds/warlocks/shadows/guild_sh_{lay,occ}.lpc`、`d/Raumdor/lib/pathways.lpc`、`d/Earthsea/lib/guild_room{,2}.lpc`、`d/Faerun/{sea,sunken_ruins}/std/water.lpc`、`d/Avenir/union/lib/emotion_idea.lpc`、`d/Sparkle/lib/libs_player.lpc`、`d/Genesis/lib/commerce.lpc` 与 `d/Calia/guilds/elementalists/lib/guild_manager.lpc`。
- **三项严格 `lpcc` 门控的闭包、操作符与组合迁移（`49` 份 `.lpc` 由 `FAIL -> PASS`，全部经语法平衡、EOL 与人工 diff 复核）**：
  - Sweep A（跳过 Cycle 15/16 已测集后的房间/物品/动作 `&` 闭包）：`350` 份基线失败候选中净转绿 **`27`** 份（`323` 份回退）。
  - Sweep B（含 `set_alarm`/`equip`/`filter`/`map`/`lib` 等高阶 `&` 闭包）：`53` 份基线失败候选中自动通过 `17` 份，人工 diff 审阅剔除 `d/Shire/guild/sindar_racial/idea.lpc:45` 疑难独立语句后实留 **`16`** 份（`37` 份回退）。
  - Sweep C（扩展 `&operator(!)` 与双空槽二元 `&operator`、`@` 组合、`&` 闭包与二参数 `notify_fail`，并优化 `rewrite_at_chains` 跳过非 `@` 词元重复扫描）：`154` 份基线失败候选中净转绿 **`6`** 份（`148` 份回退）。
- **验证**：`lpcc --batch` 验证全数 **`72/72`** 目标（`71` 份修改 `.lpc` + 连带转绿的 `WoC.lpc`）`PASS`（`0 FAIL`）；`1,239` 份领域基类扫描可编译率由 `1,159 -> 1,168 PASS`（**`+9`**，`71 FAIL`，`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1694`、`play_errors=29`、`saved=1`、`relogin=in:4` 仅 `#pragma` 告警），`play_walk_probe.py genesis2023 --port 47120`（`55` 仅告警、`0` 运行期错）与 `play_combat_probe.py genesis2023 --port 47220`（`57` 条发现中仅 `1` 条既有 `/d/Avenir/common/holm/jadestone/jadestone_holm.lpc:197` 运行期错，`0` 本轮新增报错）均完赛。

## 2026-12-16 修复零金币调用崩溃（`MONEY_MAKE_*`）、`+6` 领域基类与 `244` 份闭包/金币守卫迁移（Cycle 18）

- **定向零金币崩溃修复、`+6` 领域基类与默认参数迁移（`20` 份修改文件：`19` `.lpc` + `sys/money.h`，全部保持原 LF/CRLF 行尾）**：
  - 核心零金币安全（`3` 份文件）：`sys/global/money.lpc`（将 `make_coins()` 守卫 `!num` 收紧为 `num <= 0`，新增 `public varargs int make_coins_to(string str, int num, object dest, int force)`）；`sys/money.h`（将 `MONEY_MAKE_HERE*` 统一委派至 `make_coins_to`，新增 `MONEY_MAKE_TO` 宏）；`d/Avenir/common/holm/jadestone/jadestone_holm.lpc:197`（改用 `MONEY_FN->make_coins_to("gold", random(25), this_object())`，消除实机战斗探针 `*Bad argument 1 to EFUN call_other()` 崩溃）。
  - 活跃僧侣线解锁（`1` 份文件）：`d/Sparkle/guilds/monks/monastery/sys/libs_player.lpc:253,327`（将 `&oShadow->remove_shadow ()` / `&oOldShadow->remove_shadow ()` 迁为 `(: call_other, ..., "remove_shadow" :)`；下游 `shadow_base{,_combat}.lpc` 在 `monastery/sys/libs_*.lpc` 触发菱形继承 `nomask` 冲突 `#__307..#__312`，留待 Cycle 19 处理）。
  - `6` 份领域基类阻断修复（均由 `FAIL -> PASS`）：`d/Raumdor/std/test_fighter.lpc`（`create_monster -> create_npc`）；`d/Emerald/lib/train.lpc`（补充默认 `public int sk_hook_learn_known(string skill)`）；`d/Shire/moria/lib/act_attack.lpc`（修正 `agressive_attack -> aggressive_attack`、`TP -> this_player()` 并显式 `this_object()->...` 调用）；`d/Kalad/std/{kalad_object,ko,old/kalad_object}.lpc`（将 `ls(..., "F")` 替换为 `TP->command("ls -F " + ...)`）。
  - `10` 份跨对象 `: (: ... :)` 默认参数迁移（改用 `varargs` + `undefinedp()` 并同步更新前置原型）：`lib/unique.lpc`、`d/Earthsea/lib/unique_temp.lpc`、`d/Shire/abandoned/healers/lib/{lib,parse,tell}.lpc`、`d/Shire/common/lib/parse.lpc` 与 `d/Genesis/guilds/monks/lib{,.bk}/{monklib,votelib}.lpc`。
- **两项严格 `lpcc` 门控的闭包与金币守卫清扫（`244` 份 `.lpc`，脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep A（跳过已测集、所有调用点的新增 `&` 闭包迁改）：`254` 份基线失败候选中净转绿 **`112`** 份（`142` 份回退）。
  - Sweep B（`MONEY_MAKE_(CC|SC|GC|PC)(random(...))->move(...)` -> `MONEY_FN->make_coins_to(...)` 零金币守卫清扫）：`132/132` 份基线通过候选全数保持 **`132`** 份 `PASS`（`0` 回退）。
- **验证**：`lpcc --batch` 验证全数 **`263/263`** 修改 `.lpc`（另含 `sys/money.h` 及连带通过的 `monks/lib{,.bk}/{voting,test}.lpc`）`PASS`（`0 FAIL`）；`1,239` 份领域基类扫描可编译率由 `1,168 -> 1,174 PASS`（**`+6`**，`65 FAIL`，`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1770`、`play_errors=40`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`111` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`109` 条仅告警、`0` 运行期错，既有 `jadestone_holm.lpc:197` 崩溃已消除）均完赛。

## 2026-12-16 解除 `remove_item`/`keep`/菱形继承阻断与 `436` 份清扫迁移（Cycle 19）

- **核心接口、僧侣灵魂系与菱形继承解除及 `+3` 领域基类修复（`19` 份修改文件：`15` 份独立 `.lpc` + `4` 份 `#include` 片段，全部保持原 LF/CRLF 行尾）**：
  - 核心接口与默认参数解耦（`2` 份文件）：`std/object.lpc:1845` 将 `remove_item(string name)` 扩展为 `remove_item(mixed name)` 以兼容数组参数批量移除条目；`lib/keep.lpc:91` 将 `set_keep(int keep : (: 1 :))` 迁为 `varargs` + `undefinedp()`（保留既有 `nomask` 约束）。
  - 活跃僧侣线与 Sparkle 日志解锁（`6` 份 `.lpc` + `2` 份宿主灵魂基类，共 `8` 份文件）：`d/Sparkle/guilds/monks/sys/libs_player.lpc`（迁改 `dg_get_name`/`dg_get_nonmet_name`/`dg_is_wizard`/`target2actbb` 默认参数）、`d/Sparkle/lib/libs_logging.lpc`（迁改 `s_log` 默认参数）、`d/Sparkle/guilds/monks/monastery/soul/{shadow_base,shadow_base_general,shadow_base_combat,shadow_base_character,shadow_layman,shadow_occupational}.lpc`（修复 `shadow_base.lpc:52` 引号包含、守护 `shadow_base_combat.lpc:88-89` 全局初始化 `objectp(shadow_who)` 零对象调用并迁改全部 `7` 处 `&` 闭包，`shadow_layman.lpc` 与 `shadow_occupational.lpc` 全数转为 `PASS`）。
  - 房间混入库菱形 `/std/room` 消除与 `area_room` 解锁（`6` 份文件）：`d/Avenir/common/sea/sailing.lpc:21` 移除冗余 `inherit "/std/room";`；`d/Gondor/{anduin/lib/and_funcs,tolfalas/lib/room_funcs,rohan/isengard/igard/lib/ambush_funcs}.lpc` 移除冗余 `/d/Gondor/std/room.lpc` 继承并显式限定 `TO->add_item(...)` 与 `(: call_other, this_object(), "clone_npcs", ... :)`；`d/Gondor/rohan/isengard/igard/lib/igard_funcs.lpc:307` 迁改 `&tap_move()`；`d/Gondor/common/lib/area_room.lpc:463` 将 `create_gondor()` 由 `nomask` 调整为 `public`，解锁 `tolfalas/room/beach1.lpc` 与 `anduin/path/room/*`。
  - `+3` 领域基类阻断修复（均由 `FAIL -> PASS`）：`d/Cirath/lib/train.lpc`（`:177` `&sk_filter_learn(steps)` -> `(: sk_filter_learn($1, $(steps)) :)` 并补充 `sk_hook_{learn_known,no_list_improve}`）、`d/Faerun/std/faerun_test2.lpc`（`#include "/d/Faerun/sys/paths.h"`）与 `d/Faerun/std/first4.lpc`（`#include "/d/Faerun/underdark/drow/defs.h"`）。
- **三项严格 `lpcc` 门控清扫迁移（`436` 份 `.lpc`，脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep C（清除 `/std/{armour,weapon,container}` 子类中冗余的 `inherit "/lib/keep";`）：`252` 份基线失败候选中净转绿 **`89`** 份（`163` 份回退）。
  - Sweep A（复扫上述解耦批次解锁及新增 `&` 闭包候选）：`350` 份基线失败候选中净转绿 **`80`** 份（`270` 份回退）。
  - Sweep B（扩展括号感知 `move(...)` 匹配完成剩余 `MONEY_MAKE_(CC|SC|GC|PC)(random(...))->move(...)` 零金币守卫清扫）：`267/267` 份基线通过候选全数保持 **`267`** 份 `PASS`（`0` 回退）。
- **验证**：`lpcc --batch` 验证全部 **`451/451`** 修改独立 `.lpc` `PASS`（`0 FAIL`；`4` 份 `#include` 片段随宿主 `shadow_layman.lpc`、`shadow_occupational.lpc` 同批编译通过）；`1,239` 份领域基类扫描可编译率由 `1,174 -> 1,177 PASS`（**`+3`**，`62 FAIL`，`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1723`、`play_errors=32`、`saved=1`、`relogin=in:3` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`44` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`50` 条仅告警、`0` 运行期错）均零报错完赛。

## 2026-12-16 迁改 `commands`/`add_things`/`equip`/`auto_teaming`、消除 Isengard 菱形 `/std/room` 与 `47` 份清扫迁移（Cycle 20）

- **定向核心基类、装备默认参数与房间混入库解耦（`11` 份 `.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `lib/commands.lpc`：将 `say_gmcp`/`actor`/`target`/`targetbb`/`all`/`allbb`/`all2act`/`all2actbb`/`parse_this` 共 `9` 个 `: (: ... :)` 默认参数函数迁改为 `varargs` + `undefinedp()`（保留 `mixed adverb` 兼容 `/cmd/std/soul_cmd.lpc` 既有位掩码直传调用；验证 `cmd/std/soul_cmd.lpc` 与 `cmd/live/social.lpc` 均 `PASS`）。
  - `std/act/add_things.lpc:69`、`d/Krynn/std/equip.lpc:61` 与 `d/Khalakhor/std/monster/equip.lpc:57`：迁改 `equip()` 的 `: (: 0 :)` 默认参数，消除 `#__39_equip_dont_wield` 菱形 `nomask` 冲突并解锁 `std/monster.lpc` 及 `d/Kalad/common/caravan/npc/gateguard.lpc`。
  - `d/Krynn/open/auto_teaming.lpc:60`：将 `set_pick_up_team(string* str)` 放宽为 `mixed str`（匹配函数体内现有 `pointerp`/`stringp` 分支，解锁 `brix_ganger_*` 等 NPC）。
  - `6` 份 Gondor 房间混入库消除冗余 `inherit "/d/Gondor/std/room.lpc";` 并显式限定 `TO->add_item`/`TO->add_prop`/`TO->remove_item`：`d/Gondor/pelargir/riverstead/lib/ncamp_funcs.lpc`、`d/Gondor/clubs/nisse/lib/nisse_funcs.lpc` 与 `d/Gondor/rohan/isengard/igard/lib/{plain_funcs,prison_funcs,warg_funcs,orcden_funcs}.lpc`（全数验证 `PASS`）。
- **四项严格不相交且经 `lpcc` 门控的清扫迁移（`47` 份 `.lpc`，脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep C（间接冗余 `inherit "/lib/keep";` 清理：限定基线明确报 `query_keepable`/`query_keep_recover` `nomask` 冲突者）：`170` 份符合条件候选中净转绿 **`15`** 份（`155` 份回退）。
  - Sweep D（Isengard 房间冗余 `inherit "/d/Gondor/std/room.lpc";` 清理：限定与 `IGARD_LIB + "igard_funcs.c"` 并存且基线明确报 `item_expiration_break` `nomask` 冲突者）：`300` 份候选中净转绿 **`4`** 份（其余 `296` 份尚余 `&` 闭包阻断）。
  - Sweep A（复扫因 `ncamp_funcs`/`nisse_funcs`/`equip`/`add_things`/`commands`/`remove_item` 等解耦而解除阻断及新增 `&` 闭包候选）：`250` 份基线失败候选中净转绿 **`21`** 份（`229` 份回退）。
  - Sweep B（对新解锁 NPC 补全 `MONEY_MAKE_(CC|SC|GC|PC)(random(...))->move(...)` 零金币守卫）：`7/7` 份基线通过候选全数保持 **`7`** 份 `PASS`（`0` 回退，含 `gateguard*`、`brix_ganger_*`、`jemsdad`/`jemsmom`）。
- **验证**：`lpcc --batch` 验证全数 **`58/58`** 修改 `.lpc` `PASS`（`0 FAIL`）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1711`、`play_errors=30`、`saved=1`、`relogin=in:2` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`57` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`61` 条仅告警、`0` 运行期错）均零报错完赛。

## 2026-12-16 补充 `atan2`、迁改 `/std/act`、解耦 `deep`/`outside`/`furnace` 与 Riverstead NPC 并清扫 `293` 份菱形/闭包（Cycle 21）

- **定向核心兼容、动作默认参数、混入库解耦与海上/营地基类修复（`18` 份 `.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `secure/simul_efun.lpc:305`：补充 CDlib 兼容 `float atan2(float y, float x)`，配合迁改 `d/Avenir/common/sea/avenir_sea_base.lpc:386`、`d/Khalakhor/ocean/sea-base.lpc:484,501,505,730` 与 `d/Khalakhor/ocean/ocean/sea-base.lpc:401` 的 `&block_map_room`/`&exit_map_cmd` 闭包（`3` 份海上基类及下游 `avenir_sea-c.lpc` 均转为 `PASS`）。
  - `std/act/{action,asking,attack}.lpc`：将 `monster_do_act`、`set_default_answer` 与 `set_aggressive` 共 `3` 处 `: (: ... :)` 默认参数迁改为 `varargs` + `undefinedp()`。
  - `3` 份 Isengard 房间混入库解耦并清理闭包：`d/Gondor/rohan/isengard/igard/lib/{deep_funcs,outside_funcs,furnace_funcs}.lpc` 移除冗余 `inherit "/d/Gondor/std/room.lpc";`（`furnace_funcs.lpc` 并移除 `igard_funcs.c`），显式限定 `TO->add_prop`/`TO->add_item`/`TO->add_cmd_item`，并将 `furnace_funcs.lpc` 内 `6` 处 `&...()` 闭包迁改为 `(: ... :)`。
  - `8` 份 Riverstead NPC 消除 `init_attack` 菱形 `nomask` 冲突并迁改 `&long_desc()`：`d/Gondor/pelargir/riverstead/npc/{ncamp_human,ncamp_monster}.lpc` 移除冗余 `/std/act/{domove,action,attack}`、`grub.lpc` 移除冗余 `/std/act/{domove,action}`、`{ncamp_human_male,ncamp_human_female,ncamp_orc,tower_human,tower_orc}.lpc` 迁改 `set_long((: long_desc :))`（`8/8` 及 `orc_spy.lpc` 全数 `PASS`）。
- **四项严格不相交且经 `lpcc` 门控的清扫迁移（`293` 份 `.lpc`，含 Step 1 共 `311` 份脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep D（Gondor 菱形基础房间移除 + 同趟 `&` 闭包迁改：限定基线明确报 `item_expiration_break` `nomask` 冲突者）：`400` 份候选中净转绿 **`213`** 份（`39` 份 `d/Gondor/guilds/rangers/tasks/` 与 `174` 份 `d/Gondor/rohan/isengard/`，含 `furnace{1..3}_room.lpc`、`deep/`、`exterior/`；其余 `187` 份回退，主因 `orcden_funcs.lpc` 待补 `TO->clone_npcs` `106`、`@`/其他闭包 `42`、`erech/` 缺 `terrain_types.h` `28`）。
  - Sweep C（`200` 份非 Cycle-20 基线报错的 `/lib/keep` 候选）：`0` 份命中基线 `query_keep*` `nomask` 门控。
  - Sweep A（复扫因 `ncamp_human`/`ncamp_monster`/`atan2`/`std/act` 等解耦解锁及新增 `&` 闭包候选）：`250` 份基线失败候选中净转绿 **`80`** 份（全数 `40` 份 `riverstead/room/`、`36` 份 `tolfalas/`、`2` 份 `lebennin/sroad/`、`1` 份 `isengard/`、`1` 份 `monks/catacombs/`；`170` 份回退）。
  - Sweep B（`83` 份剩余未守卫 `MONEY_MAKE_*(random(...))->move(...)` 候选基线均仍 FAIL）：`0` 份。
- **验证**：`lpcc --batch` 验证全数 **`311/311`** 修改 `.lpc` `PASS`（`0 FAIL`）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1702`、`play_errors=29`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`53` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`111` 条仅告警、`0` 运行期错）均零报错完赛。

## 2026-12-16 打通 `TERRAIN_TYPES`/花园混入、`clone_npcs`、Isengard 城门及 NPC 基类并清扫 `486` 份菱形/闭包（Cycle 22）

- **定向地形头文件、花园/Isengard 混入库与 NPC 菱形及保留字修复（`27` 份文件：`26` 份 `.lpc` + `1` 份 `.h`，全部保持原 LF/CRLF 行尾）**：
  - `d/Gondor/defs.h:201`：将缺失的 `TERRAIN_TYPES` 指向 `/sys/terrain.h` 并补充 `#ifndef ROOM_I_TERRAIN_TYPE` 默认定义，一次解除 `d/Gondor/erech/` 与 `d/Gondor/dol_amroth/hillside/` 共 `87` 份文件头文件阻断（全数 `TERRAIN_*` 宏经交叉校验 `0` 缺失）。
  - `d/Gondor/dol_amroth/lib/garden.lpc`：移除冗余 `inherit "/d/Gondor/std/room";` 并显式限定 `6` 处 `TO->add_item(...)`，解锁 `dol_amroth/hillside/*/garden*.lpc`。
  - `5` 份 Isengard 房间混入库修复：`d/Gondor/rohan/isengard/igard/lib/{orcden_funcs,prison_funcs,warg_funcs}.lpc` 对全部 `clone_npcs(...)`（共 `10` 处）显式限定 `TO->clone_npcs(...)`；`{gate_funcs,igate_funcs}.lpc` 调整 `#include "../igard_defs.h"` 次序并改由 `inherit IGARD_LIB + "igard_funcs.c";` 线性承接 `::init()`。
  - `20` 份 Isengard NPC 解耦与闭包迁移：`{igard_monster,igard_prisoner,outside_monster}.lpc` 移除冗余 `/std/act/{domove,action,attack}`、迁改 `&ob->remove_object()` 与 `not @ objectp @ &->query_worn()` 并避让 FluffOS 保留字 `object new -> object new_ob`；另 `17` 份衍生 NPC（`igard_ambush_uruk`、`igard_orc*`、`igard_uruk*`、`igard_teen_*`、`igard_young_*`、`outside_orc*`）统一迁改 `set_long((: long_desc :))`。
- **四项严格不相交且经 `lpcc` 门控的清扫迁移（`486` 份 `.lpc`，含 Step 1 共 `513` 份脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep D（Gondor 菱形房间去除 + 同趟 `&` 闭包迁改）：`417` 份基线报 `item_expiration_break` 候选中净转绿 **`401`** 份（`377` 份 `d/Gondor/rohan/` 含城门及深窟房间 + `24` 份 `d/Gondor/erech/` `vale` 房间；剩余 `16` 份回退，主因 `9` 份 `dome*`、`i_quest_orc`/`i_quest_prisoner` 闭包及 `igard_ent` 徒手战 `cr_*` 冲突）。
  - Sweep C（合并 `/lib/keep` 去重与 `&` 闭包迁改，复扫 Cycle 20 基线失败候选）：`155` 份符合基线 `query_keep*` `nomask` 门控候选中净转绿 **`25`** 份（`130` 份回退）。
  - Sweep A（复扫上述解耦批次解锁及行会 `&` 闭包候选）：`248` 份基线失败候选中净转绿 **`60`** 份（`23` 份 `Gondor/erech`、`16` 份 `Gondor/tolfalas`、`5` 份 `Gondor/guilds`、`4` 份 `Sparkle/guilds`、`3` 份 `Gondor/dol_amroth`、`3` 份 `Gondor/rohan`、`2` 份 `Krynn/guilds`、`2` 份 `Shire/bree`、`1` 份 `Calia/sea`、`1` 份 `Khalakhor/guilds`；`188` 份回退）。
  - Sweep B（`83` 份剩余未守卫 `MONEY_MAKE_*(random(...))->move(...)` 候选基线均仍 FAIL）：`0` 份。
- **验证**：`lpcc --batch` 验证全数 **`512/512`** 修改 `.lpc` `PASS`（`0 FAIL`）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1702`、`play_errors=32`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`107` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`48` 条仅告警、`0` 运行期错）均零报错完赛。

## 2026-12-16 解锁僧侣/`actions`/Morgul/Erech/`cave_base` 并推进 `@` 与 `53` 份清扫迁移（Cycle 23）

- **定向默认参数、组合闭包与混入/NPC 基类解耦（`6` 份 `.lpc`，全部保持原 LF/CRLF 行尾）**：
  - `d/Sparkle/guilds/monks/monastery/sys/libs_player.lpc:374,771`：将 `m_is_monk` 与 `m_is_punished`（`ALLONES` 默认值）的 `: (: ... :)` 默认参数迁改为 `varargs` + `undefinedp()`。
  - `d/Krynn/std/act/actions.lpc:17,94`：将 `action_assist` 与 `action_introduce` 的 `: (: 0 :)` 默认参数迁改为 `varargs`。
  - `d/Gondor/morgul/npc/ithil_monster.lpc`：迁改 `&ob->remove_object()`（L531、L862）与 `not @ objectp @ &->query_worn()`（L653），并将 `check_weapons`/`check_armours` 内 `33` 处代码态保留字 `new` 重命名为 `new_ob`（解锁下游 `ithil_{orc,soldier,wraith}.lpc` 与 `d/Gondor/guilds/morgulmage/npc/npc_mage.lpc` 全数 `PASS`；`4` 份 `guild2` 兄弟 NPC 尚有无关阻断已回退）。
  - `d/Gondor/erech/lib/npc.lpc` 与 `d/Gondor/erech/npc/farmer.lpc`：移除冗余 `/std/monster` 与 `/std/act/{action,chat,domove}` 继承（`erech/lib/npc.lpc` 显式限定 `TO->query_attack()`）。
  - `d/Shire/greymount/dwarf_area/rooms/cave_base.lpc`：移除冗余 `inherit "/std/room";` 并将 `10` 处 `add_item(` 显式限定为 `this_object()->add_item(`。
- **五项严格不相交且经 `lpcc` 门控的清扫迁移（`53` 份 `.lpc`，含 Step 1 共 `59` 份脚本审计 `issues=0` 并完成人工 diff 抽检）**：
  - Sweep D（定向房间/NPC 菱形去重、`greymount` `void long_desc()` -> `string` 与 `&` 闭包迁改）：`41` 份基线失败候选中净转绿 **`31`** 份（`24` 份 `d/Shire/greymount`、`3` 份 `d/Gondor/erech` [`ghost`、`ghost2`、`morthec`]、`2` 份 `d/Gondor/rohan` [`cavern`、`lev3_cell3s`]、`2` 份 `d/Khalakhor/guilds` [`kneelrm` 菱形]；`10` 份回退）。
  - Sweep E（`@` 组合链与 `&operator` 迁改）：`128` 份基线失败候选中净转绿 **`2`** 份（`d/Gondor/common/guild2/npc/{npc_mage,pharazon_new}.lpc`；`126` 份回退，主因语法/缺失 `guild.h`/保留字 `L_NEW`）。
  - Sweep C（合并 `/lib/keep` 去重与 `@`/`&operator`/`&` 闭包迁改）：`143` 份符合基线 `query_keep*` `nomask` 门控候选中净转绿 **`9`** 份（`2` 份 `Emerald/blackwall`、`2` 份 `Shire/common`、`2` 份 `Shire/moria`、`2` 份 `Shire/open`、`1` 份 `Avenir/common/bazaar/Obj/purse.lpc`；`134` 份回退）。
  - Sweep A（复扫上述解耦解锁 `&` 闭包候选）：`170` 份基线失败候选中净转绿 **`11`** 份（`6` 份 `Sparkle/guilds` [`monks/monastery`]、`4` 份 `Gondor/common`、`1` 份 `Gondor/morgul`；`159` 份回退）。
  - Sweep B（`83` 份剩余未守卫 `MONEY_MAKE_*(random(...))->move(...)` 候选基线均仍 FAIL）：`0` 份。
- **验证**：`lpcc --batch` 验证全数 **`59/59`** 修改 `.lpc` `PASS`（`0 FAIL`；剩余真 `&` 闭包文件降至 `797`，`@` 降至 `179`，`/lib/keep` 降至 `635`）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1700`、`play_errors=29`、`saved=1`、`relogin=in:2` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`55` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`52` 条仅告警、`0` 运行期错）均零报错完赛。

## 2026-12-16 解锁 `dinen`/`ambush`/`clan_support`/`faerie`/`waymeet`、`L_NEW`、UTF-8 与 `49` 份清扫迁移（Cycle 25）

- **定向菱形混入解耦、`L_NEW`/保留字、UTF-8 字面量与保护（`111` 份：`109` `.lpc` + `2` `.h`，全部保持原 LF/CRLF 行尾）**：
  - `d/Genesis/steed/steed.lpc:170-176`：为 `!sh->shadow_me()` 失败分支补充 `sh->remove_steed_shadow()` 与 `if (objectp(sh)) sh->remove_shadow()` 安全清理；并修正 `d/Gondor/rohan/isengard/igard/` 的 `gate_new.lpc`、`outside_orc{,4}.lpc` 与 `9` 份 `plain/paths/*_dome*.lpc` 的 `#include "igard_defs.h"` 路径。另实测 `secure/master.lpc` 若直接补上 `valid_shadow()`，会在 FluffOS `interactive catch tell : 0` 下触发 `shadow_catch_message()`（`comm.cc:206-226`）经 `/std/player/getmsg_sec.lpc:724` `catch_tell(msg) { write(msg); }` 无限递归乃至 `_error_handler` 栈溢出崩溃，并放大未修完行会影子的启动告警；已先回退 `secure/master.lpc` 并转入 FluffOS + Cycle 26 专项跟进。
  - 核心菱形混入解耦与判空保护：`d/Gondor/minas/lib/dinen_funcs.lpc`（移除冗余 `/d/Gondor/std/room.lpc`、显式 `TO->` 限定及 `test_obv()` `!objectp(TP)` 判空，解锁 `74` 间房间）、`d/Gondor/guilds/rangers/ambush/ambush_funcs.lpc`（解锁 `19` 间房间）、`d/Khalakhor/lib/clan_support.lpc`（移除 `STDHUMAN`、显式 `this_object()->` 限定，解锁 `21` 份 Khalakhor NPC）、`d/Gondor/clubs/anghoth/room/room_funcs.lpc`、`d/Shire/bree/{base_road,base_path,base_gate,stdgateroom}` 及 `5` 份 Bree 房间、`12` 份 `d/Sparkle/area/faerie/lib/base_*.lpc` + `caravan.lpc`、`d/Shire/waymeet/lib/base_hobbit_hole.lpc`（`TP->query_nonmet_name()` 判空）+ `24` 份 `h_*.lpc` 双继承房间、`d/Gondor/erech/vale/{A11,D1,D6,I4}.lpc`、`d/Khalakhor/guilds/sean-rhian/{lib/zindoor,ashlagh/room/ksanct}.lpc`、`d/Avenir/common/dead/obj/spectral_orb.lpc`、`d/Faerun/obj/oilflask.lpc`、`d/Krynn/qualinesti/obj/quiver.lpc`（移除冗余 `/std/container` 与 `/lib/keep`）、`d/Krynn/gnome/gnome_mine/rooms/mine_quest.lpc`、`d/Shire/rivendell/room/valley/new_lib.lpc`。
  - 逐字节 UTF-8 字面量修复（`13` 份，含 `2` 份 `.h`）：`d/Gondor/common/guild2/lib/morgul_titles.h`、`d/Gondor/guilds/morgulmage/morgulmage_titles.h`、`d/Gondor/common/guild2/morgul_soul.lpc`、`d/Gondor/common/wep/elven_bow.lpc`、`courrain/4u.lpc`、`bull.lpc`、`tel07_07.lpc`、`telberin_savenue.lpc`、`carbonbar.lpc`、`knights/.../no_scry_room.lpc`、`solamn/.../no_scry_room.lpc` 与 `wolf_{iv,piv}.lpc`。
  - `guild2/newnpc/*`、`L_NEW` 与 `elven_archers`（`20` 份）：`d/Gondor/common/guild2/newnpc/{npc_mage,azrubel,quest_master,tower_warden}.lpc`、`d/Gondor/common/guild2/npc/tower_warden.lpc`、`d/Ansalon/guild/society/room/po.lpc`、`d/Genesis/start/human/obj/roach.lpc`、`d/Gondor/guilds/rangers/{ithilien,north}/post*.lpc`、`d/Terel/cedric/guild/post{,2}.lpc`、`d/Gondor/common/dwarf_guild/npc/smith.lpc`、`d/Krynn/qualinesti/elf_camp/ambush{1,2}.lpc`、`wserver.lpc`、`d/Krynn/guilds/elven_archers/specials/missile_functions.lpc`（`public status -> public int` 与 `&filter_bow()`），以及 `4` 份 `d/Sparkle/guilds/new_merc/obj/merc_master*.lpc`。
- **五项严格不相交且经 `lpcc` 门控的清扫迁移（`49` 份 `.lpc`，全量审计 `issues=0` 并完成全量 diff 审阅）**：
  - Sweep D（定向菱形与 `&` 闭包）：`18` 份候选中净转绿 **`12`** 份（`anghoth` `{priv,pub}_board_room`、`erech` `gwaedhel-{spear,sword}`、`ambush_top`、`battlement11` 及 `6` 份 Waymeet `h_*` 房间）。
  - Sweep E（`@` 组合链与 `&operator`）：`122` 份基线失败候选中净转绿 **`3`** 份（`broghe.lpc`、`d/Krynn/guilds/elven_archers/specials/{hunters_mark,snipe}.lpc`）。
  - Sweep C（`0/104`）；Sweep A（解锁 `&` 闭包复扫）：`146` 份基线失败候选中净转绿 **`22`** 份（含 `newnpc/pharazon`、`morgul_{,test_}shadow`、`dukano_old`、`kbellt1`、`ksanct5`、`gebann`、`4` 份 Khalakhor `pub`、`camp11`、`oak1..3`、`greenoaks/library`、`mercs/room/start`、`monks` `4` 份与 `new_merc/dummy_startloc`）；Sweep B（新解锁 Khalakhor NPC `MONEY_MAKE_SC(random(...))->move` -> `MONEY_FN->make_coins_to("silver", ...)`）：`12/12` 净转绿。
- **验证**：`lpcc --batch` 验证全数 **`158/158`** 修改 `.lpc` `PASS`（`0 FAIL`；剩余真 `&` 闭包降至 `722` 份 / `1,612` 处、`@` 降至 `175` 份、`&operator` 降至 `71` 份、`: (: ... :)` 默认参数降至 `2,137` 份 / `3,297` 处、`MONEY_MAKE_*(random(...))->move` 降至 `71` 份 / `102` 处、多继承 `inherit "/lib/keep"` `640` 份、`/d/Gondor/std/room` `704` 份）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1694`、`play_errors=28`、`saved=1`、`relogin=in:9` 仅 `#pragma` 告警），`play_walk_probe.py --port 47120`（`106` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`53` 条仅告警、`0` 运行期错）均零运行期报错完赛。

## 2026-12-16 清除启动期运行错、解锁行会/战团/吸血鬼基类与 `59` 份清扫迁移（Cycle 26）

- **运行期目录补齐（`scripts/wasm_keep_dirs.txt` `+3` 项）**：补齐 `d/Ansalon/log/clan`、`d/Calia/guilds/scop/texts`、`d/Faerun/log`。
- **定向启动报错与多文件阻塞基类修复（`38` 份：`33` `.lpc` + `5` `.h`，全部保持原 LF/CRLF 行尾）**：
  - 启动期运行报错与核心灵魂基类：`std/door.lpc:367-405`（`6` 处 `foreach` 补充 `pointerp()` 判别，消除启动两次 `*Bad argument 2 to foreach`）、`d/Cirath/obj/clock.lpc`（`Cirath_Master` 判空保护，实测仅剩编译 `#pragma` 告警、`0` 运行期错）、`d/Avenir/common/dead/dead.lpc:31`（修复 `>>(void)` 为 `public void create_room(void)`，解锁 `dead/path/landing.lpc`）、`d/Krynn/clubs/warfare/warfare_club_manager.lpc`（清除 `6` 处遮蔽局部变量声明，`dragonarmy/{train_blue,dragonarmy_blue_sh}` 转绿）、`d/Avenir/union/spheres/sphere_soul2.h`（解锁 `sphere_soul.lpc` / `mentor_soul.lpc`）与 `d/Avenir/union/lib/{ability,fling,language}.h`（解锁 `occ_soul.lpc` / `arcadelt.lpc`）。
  - 多文件行会/法术/NPC/房间阻塞：`d/Genesis/specials/std/spells/{centralized_spell,cleanse}.lpc`、`d/Genesis/newmagic/spell.lpc` 与 `d/Genesis/specials/new/magic/spells/{blind,illfortunate}.lpc`；`d/Sparkle/guilds/monks/`（`{monastery,monastery.recode_bak}/sys/base_npc_monk.lpc` 与 `catacombs/npc/avatar.lpc`）；`d/Gondor/rohan/isengard/igard/{npc/igard_ent,wall/closed_gate}.lpc` 与 `d/Gondor/minas/npc/{huorn,spectral_guard,spectre_hurin,spectre_minardil}.lpc`（改用 `/std/npc` + `create_npc()` 避开 `/std/combat/humunarmed` 的 `nomask cr_*` 冲突）；全部 `9` 份 `d/Krynn/common/warfare/npcs/new/std/*.lpc`（`dragonarmy_soldier_base`、`knight_base`、`neidar_base`、`std_warfare_{barbarian,ice_barbarian,qualinesti,rebel,seeker,throtyl}`）；`d/Faerun/guilds/vampires/{guild.h,coffin.lpc,rooms/air.lpc,specials/obj/thrall_link_obj.lpc,specials/obj/thrall_obj.lpc}`；以及 `d/Gondor/clubs/nisse/room/path{2,3}.lpc`。
- **五项严格不相交且经 `lpcc` 门控的清扫迁移（`59` 份 `.lpc`，含 Step 1/2 共 `97` 份脚本审计 `issues=0` 并完成全量 diff 审阅）**：
  - Sweep D（`8/49`：`Genesis/specials/std/spells/{heal,plant,shadow,shatter}`、`nisse/{obj/scroll,room/tavern}`、`isengard/guardrm`、`monastery/npc/maiko`）；Sweep E（`1/108`：`morgulmage/spells_archive/narusse`）；Sweep C（`0/104`）；Sweep A（`49/220`：`13` 份 `Ansalon/guild/new_pot`、`11` 份 `Calia/guilds/elementalists`、`Faerun/spells/drow_acid_bolt`、`7` 份 `morgulmage/spells_archive`、`5` 份 `Krynn/guilds/sohm`、`Krynn/guilds/wohs/test/obj/test_mirror_spell` 与 `11` 份 `Raumdor`）；Sweep B（`1/1`：`d/Gondor/common/dwarf_guild/npc/smith.lpc` `MONEY_MAKE_*` -> `MONEY_FN->make_coins_to`）。
- **验证**：`lpcc --batch` 验证 **`96/96` `PASS`**（`92` 份修改 `.lpc` + `4` 份下游基类 `occ_soul`、`sphere_soul`、`mentor_soul`、`dead/path/landing`，`0 FAIL`；剩余真 `&` 闭包降至 `651` 份 / `1,498` 处、`@` 降至 `163` 份、`&operator` 降至 `67` 份、`: (: ... :)` 默认参数为 `2,137` 份 / `4,004` 处 [`-4` 处，同正则上轮 `4,008`]、`MONEY_MAKE_*(random(...))->move` 降至 `70` 份 / `99` 处、多继承 `inherit "/lib/keep"` 降至 `633` 份、`/d/Gondor/std/room` 降至 `703` 份）；`1,239` 份领域基类扫描维持 **`1,177 PASS / 62 FAIL`**（`0` 回归）；`play_survey.py genesis2023 --relogin --port 47100` 通过（`in`、`17` 步、`boot_errors=1708`、`play_errors=33`、`saved=1`、`relogin=in:1` 仅 `#pragma` 告警；目标错误 `std/door.lpc:385`、`Cirath/obj/clock` 运行错、`dead/dead.lpc`、`warfare_club_manager`、`sphere_soul`、`occ_soul`、`ogre_raid`、`council.o.tmp` 等已消除），`play_walk_probe.py --port 47120`（`105` 条仅告警、`0` 运行期错）与 `play_combat_probe.py --port 47220`（`55` 条仅告警、`0` 运行期错）均零运行期报错完赛。

