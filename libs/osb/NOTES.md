# One Step Beyond (`osb`) — 移植笔记

- 来源：GitHub Issue #18（`osb-lib-030218.tar.gz`，2003-02-18 经典 LDMud / Nightfall 衍生公开快照）
- 编号：`196`，端口：`40401`，`hosting: vendored`，`wasm_status: playable`
- 编码：ISO-8859-1 → UTF-8 转换完成（`already_utf8=4903, converted=44, lossy=0, skipped_binary=22`；共 2417 个 `.lpc` 文件，修正 266 处 `.c"` 引用，移除 macOS `._`/`.DS_Store`）。
- 语言/方言：德国/国际 **LDMud (`#'` 闭包 / `Set()` 属性架构)**，与 `libs/aoh` (`976`) 为同系父子分支（`osb` 为 1997–2003 历史母本，含完整的 `/d/login/entrance`“困在热狗里”新手起点及 `/etc/WELCOME` 城堡字符画）。

## FluffOS 移植方案（Strategy A，参照 `libs/aoh` / `libs/tamedhon`）

原 LDMud 核心树完整保留供研究（被运行时覆盖的 12 个房间备份为 `*_ldmud.lpc`）：

1. `/catalog/{auto.h,simul_efun.lpc,master.lpc,login.lpc,player.lpc,void.lpc}`
   - `login.lpc` 读取并原样显示 `/etc/WELCOME` 城堡欢迎横幅，并附加 `Preserved at https://mudlibs.fluffos.info` 戳记；支持 2–16 位小写字母角色注册与 `/data/<c>/<name>.o` 持久化存档。
   - `player.lpc` 支持 `look/l`、`smell`、`listen`、`read`、`score/sc`、`inventory/i`、`quit` 及移动指令（含起始房间 `normal`/`newbie`/`instant`/`out`）。
2. FluffOS 原汁复刻房间（均取自 OSB 2003 原文描述、细节 `extras`、气味、声音与阅读文本）：
   - `/d/login/entrance.lpc`（*Entering One Step Beyond*：热狗状褐墙大厅，`instant`/`normal`/`newbie` 登岸至 `quay1_2`）
   - `/d/silvere/rooms/harbour/quay1_2.lpc`（*The docks*：渔网与海鸥，向西 `quay1_3`、向东 `quay1_1`）
   - `/d/silvere/rooms/harbour/quay1_3.lpc`（*The quay at Silvere*）与 `/d/silvere/rooms/harbour/ntower_enter.lpc`（*Before a high tower*，北部防御塔入口）
   - `/d/silvere/rooms/harbour/quay1_1.lpc` 与 `/d/silvere/rooms/harbour/shipyard.lpc`（*The shipyard of Silvere*，造船厂木屑焦油气味与船匠敲打声）
   - `/d/silvere/rooms/harbour/street3.lpc` → `street2.lpc` → `street1.lpc` → `entrance.lpc`（*City Gate*）
   - `/d/silvere/rooms/harbour/harbour_inn.lpc`（*The Seaman's Rest*：`read menu`、`read barrels`、`listen song` 唱航海号子）
   - `/d/silvere/rooms/harbour/harbourmaster.lpc`（*The Office of the Harbourmaster*：`read map`、`read plaque`）

## 校验与测试结果（2026-11-14）

- **格式化**：`format-corpus.mjs` 处理全部 18 个活跃文件（12 written, 6 unchanged, 0 errors）；3 类盲区清零；全库 `no_warnings` = 0。
- **NTFS 路径检查**：`python3 scripts/check_ntfs_paths.py -v libs/osb`：`non_utf8=0 illegal=0 case_file_dups=0 case_dir_dups=0 file_vs_dir=0`。
- **`lpcc` 编译与 `lpc_warnings.py`**：17 个活跃 FluffOS `.lpc` 文件全部 `PASS`，0 warning / 0 error。
- **原生驱动实测（临时拷贝 `/home/sunyc/.cache/lpc-scratch/osb-live`，端口 `40496`）**：注册 `testera` → 浏览 `/etc/WELCOME` 与 `mudlibs.fluffos.info` → `/d/login/entrance` `smell` → `instant` → 走遍北区码头、防御塔、造船厂、街道、城门、The Seaman's Rest（`listen song`、`read menu`）、Harbourmaster 办公室（`read map`） → `score` / `quit` → 冷重连密码验证通过；日志零报错。
- **WASM 实测**：`node scripts/wasm_client.js /home/sunyc/src/fluffos/build-wasm/src libs/osb` 注册 `testerw` 并完整游览、退出通过。

## 分桶目录补全（2026-11-15，KB 06 §7.384）

`scripts/lpc_keep_letters.py --apply osb mail save/obj/brain save/obj/kerbholz save/players secure/save` 补齐 47 个缺失首字母目录，使所有字母玩家建档、邮箱、`brain`/`kerbholz` 与 `secure/save` 均可写入（修前 `lpcc_eval.py` 写 `/save/players/a/zztest` 抛 `*Wrong permissions ... No such file or directory`；修后 `ZZRES=1` PASS；`play_boot.sh` clean）。

## `if (x = 常量)` 条件误写赋值修复（2026-11-27，KB 06 §7.290）

- 经 `scripts/lpc_scan_cond_assign.py` 全语料复扫，修复本馆全部 `4` 份文件中的 `10` 处条件误写赋值（保留原 LF 行尾与 `KEEP`）：
  1. `/d/archwiz_save/common/room/pirate/troom.lpc:208,215`：`if (large=1)` / `if (small=1)` → `==`。
  2. `/obj/tool/editor/searching.lpc:22,48`：`if ( (find_string=="") && (arg="") )` → `arg==""`。
  3. `/p/houses/common/obj/dartboard.lpc:475,500`：`&& (dblout1=1)` / `&& (dblout2=1)` → `==`。
  4. `/p/money/obj/designer/file.lpc:34,79`：`str = "money" || str = "design"` → `==`。
- 验证：`lpc_format_changed.py --apply` `0` 重排；`scripts/lpc_scan_cond_assign.py` 确认 `osb` `0` 命中；`scripts/lint.py` `--changed HEAD` 与 `--fast`（`198` 条规则）均零错误零告警；`play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。
## 深度功能测试（2026-11-29 Readiness Pass Wave 11）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=1`、`relogin=in:0`）；`play_walk_probe.py --moves 30` 0 异常。本轮未发现新增代码缺陷。

### 2026-12-01 深度功能测试（Readiness Pass 2 Wave 11：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat`（`2` 目标）实机扫测均 `0` 控制台/屏幕运行错误。
## 编译警告清零（2026-12-15，Cycle 3）

- 清理 `osb` 遗留全部 `17` 条可编译警告（保留原 LF 行尾）：
  - `sys/properties.h` 与 `neu/sys/properties.h`：为各自覆写的 `7` 个宏（`P_RESET_INTERVAL`、`P_IS_NPC`、`P_FD_*`）在 `#define` 前补充 `#undef`。
  - `sys/coordinates.h`：闭合第 `39` 行未闭合的块注释 `/*`。
  - `d/silvere/npc/phinney.lpc`：闭合第 `4` 行未闭合的注释，恢复 `#include <moving.h>` 与 `<npc.h>` 生效并消除嵌套注释警告。
  - `obj/tool/roommaker/fileparse.lpc`：将外层块注释内第 `77–78` 行嵌套 `/*` 改为 `//` 行注释。
- 验证：`lpc_warnings.py --list 3 osb` 可编译文件警告 `17 -> 0`（`56` 通过）。

## Readiness C2 Wave 28 (2026-12-20)
- `play_survey.py --relogin`：`in`（`4` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`1` 房间 / `0` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：`0` 行 / `0` findings（`FINAL {}`）。
- `lpc_warnings.py`：`56` 编译通过 / `2378` 失败；`288` 条警告全部位于不可编译文件（`0` 独立警告）。
- 结论：clean（One Step Beyond），无源码改动。
