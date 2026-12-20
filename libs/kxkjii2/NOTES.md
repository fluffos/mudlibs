
## WASM 修复摘要（迁移自 meta.json 的 group_note）

ES II/Annihilator 衍生的 mudlib（狂想空间II，"Wild Imagination Space II"），和 jyqxc 家族是不同的血统（存档用驱动原生的明文格式，不是那种旧式二进制编码）。修复了两个 bug：（1）358 个档案用了 AGENTS.md §6.1 类的尖括号绝对路径 #include（例如 #include </open/open.h>），这个驱动会把它解析成相对于配置好的 include 目录而不是 mudlib 根目录——因为分散得太多，不适合逐一手改，改用了文档记载的批量解法：在 master.lpc 里加一个 include_file(compiled, from, path) apply，给看起来是绝对路径的 <> include 前面多加一个"/"，逼它走和带引号 include 相同的、基于 merge() 的路径解析。（2）adm/daemons/natured.lpc 的 check_heart_beat() 里有一个多余的分号提前终止了一个 if 条件（if (wizardp(...) && ...);），导致后面那句原本应该被这个 if 保护的、对不存在的精灵 /adm/daemons/temp.lpc 的 call_other() 变成每次心跳（每秒，永远）都会无条件执行——确认过这个档案在整个代码库里从来不存在（一个被剪掉的开发/调试用暂存精灵，两处呼叫点从没清理干净）；已直接移除这两处死呼叫点，而不是凭空捏造一个替代精灵。注册流程用的是一套特别的互动式点数分配（7 项明确询问的属性、从共享的 160 点数池里分配，第 8 项由剩余点数自动填入），不是 jyqxc 家族那种"自动生成后接受"的模式。这里的管理员等级惯例是 (manager)，比 (admin) 高一级——已把 fluffos 播种为 (manager)，匹配既有的两个条目。完整的注册→look→score→quit 流程和管理员流程在排版格式化前后都验证过；格式化工具还原了 6 个真正损坏的档案（中文字符密集的字符串字面量里出现了错误的"\ n"分词——这是一种 jyqxc 家族里没见过的新损坏形态，和那个家族的 ASCII 地图压缩模式不同）。有几个 diff 特别大的档案（删掉了几千行）经确认是格式化工具正确地清理掉了几千行原本就存在的尾随空行，不是损坏。

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 14 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试（§10.7，2026-08-08）

### 血统确认：与 `kxkj` 同一份代码，非"改编"关系

`kxkjii2`（本档案，089 号）与 `kxkj`（036 号，本 session 早前已完成
§10.7 深度测试，结论"deep functional test，no programming bugs
found"）的 `adm/obj/master.lpc` 主体、`adm/daemons/securityd.lpc`
逐字节完全相同（`diff` 输出为空，除去两边各自独立打的 WASM 阶段
`#include`/`compile_error` 补丁）；`work/` 目录树结构、`open/death/`
整个死亡区（`start.lpc`、`bridge1-3.lpc`、`gate.lpc`、`gateway.lpc`、
`road1-3.lpc` 等）逐文件字节完全相同；档案总数仅差 10 个文件（均为
运行期存档差异，非源码）。结论：**这不是"狂想空间"改编或衍生的
"II"续作，而是同一份 2002 年台湾巫师 wade 发布源码的另一份独立快照/
存档**，与本档案自己 README 已有的"和 dfgsiiv13b 的雪村同名但内容不
同——应是各自独立搭建"判断相印证（雪村内容确实独立，但引擎/核心代码
是同一份）。这次比对方式：直接 `diff` 两份 `work/` 下的核心精灵文
件与整个 `open/death/` 目录，而非仅凭档案名或简介推测。

### 管理员账号：README 记录与实际存档不符，已重新播种

README 此前记录的 `fluffos`/`Mud2026Adm`/(manager) 虽然 `adm/etc/
wizlist` 里确实有一行 `fluffos (manager)`，但 `work/data/{login,
user}/f/` 下翻遍都没有对应的 `fluffos.o` 存档——说明上一轮只写了权
限名单，从未真正走过注册流程创建账号。本次用标准 `fluffos`/
`Mud@2026` 组合重新走了一遍正常注册流程（英文 id → y 确认 → 中文名
"浮浮" → 密码×2 → 邮箱 → 性别 → 7 项天赋各分配 20 点，第 8 项福缘
自动补满）,`目前权限 -> 【天帝】(manager)` 立即生效。**额外发现并
确认的存档时机细节**：本档案的 `LOGIN` 对象（含密码的账号存档）既
不在 `quit` 指令路径写盘，也不在注册完成时写盘，只有真正的 socket
断线（`net_dead()`）才会写——这点与 `kxkj` 已有 NOTES 记录的现象一
致。第一次用 `kill <driver pid>` 结束驱动进程时验证到这一点：重启
后 `data/login/f/` 目录为空，`fluffos` 账号"凭空消失"，被迫重新注
册；第二次改用正常 telnet 断线（结束 tmux 会话，触发真实 TCP
FIN/RST）后确认 `data/login/f/fluffos.o` 正确落盘，且用标准密码
`Mud@2026` 成功重新连线（"重新连线完毕。"），(manager) 权限保留。
密码沿用项目标准 `Mud@2026`，未被拒绝，无需变体密码。

### 核心发现并已修复：死亡后唯一的"复活"出口是死代码，此前每一次死亡都是无法恢复的死局

用 (manager) 账号在 `d/snow/eroad2`（雪村，与 `kxkj` 完全同一房间）
对 `野狗`（非会说话生物，走真杀分支）使用 `fight dog`，走完完整的
真实死亡流程（"你死了" → 送往 `阴曹入口`），`debug.log` 全程干净，
无任何报错——死亡本身完全正常，问题出在复活出口。

`open/death/start.lpc`（`阴曹入口`）的 `exits` 映射只有 `"north"`
一个活 key，`"up"`/`"south"` 两行被注释掉；但同一文件的
`valid_leave()` 紧接着就有这两个方向完整可用的逻辑（`"south"` 是
"你真的想回家吗"的 5-9 次随机重试门槛，`"up"` 才是真正的复活：
`reincarnate()` + `move()` 回到人间，打印"恭禧你又重回人世了"）。
本档案共用的 `cmds/std/go.lpc` 在呼叫 `valid_leave()` 之前先检查方
向是否是 `exits` 映射里的一个 key（`undefinedp(exit[arg])` 直接
`return 0`），所以 `"south"`/`"up"` 这两条分支从来没有被真正执行
过——玩家打 `south`/`up` 得到的是"什么? south? 请用 help cmds 查询
指令。"，和真正不存在的指令一模一样。已在 `open/death/start.lpc`
里把这两行注释还原（详见 AGENTS.md §7.101，新增条目）。已在
`kxkj` 上核对同一档案，确认逐字节相同、同样命中此 bug、本次未修
（留给下次触碰 `kxkj` 时同步）。

现场验证（修复前 → 修复后对照）：
1. 修复前：`阴曹入口` 处 `look` 只列出 `north` 一个出口；打
   `south`/`up`/`stand` 全部得到"什么? xxx? 请用 help cmds 查询
   指令。"。沿仅有的 `north` 出口一路走到底（`bridge1→bridge2→
   bridge3→鬼门关→酆都城门→鬼门大道`），发现这整条支线本身也是
   未完成内容：`open/death/road3.lpc` 的房间描述原文是"路的尽头
   ..... 还没想到 ...."（原作者自己留下的占位文字），且
   `open/death/gate.lpc` 一旦向北经过就永久拒绝向南返回（"进了鬼
   门关就别想回去了！"）——这条支线一旦被误闯，除了管理员
   `goto`/`transfer` 或 `suicide -n`/`-f`（自毁角色）之外没有任何
   出路。鉴于这条支线是原作者明显未完成的探索型旁支内容（非死亡
   恢复的必经之路），本次判定为超出"程序 bug"修复范围的既有设计
   /未完成内容，只记录不改动。
2. 用 `update /open/death/start` 热重载后，`look` 显示三个出口
   `up`、`north`、`south`；连续 `south` 6 次后出现"你真的那么想回
   家吗？ 好吧！！就如你所愿"门槛消息；`up` 立即触发完整复活：
   "突然天中降下一团祥光，令人无法用肉眼直视。过了一会儿，祥光散
   去，一道人影出现，你终于从阴间偷跑回来了。"，落地新手入门房，
   `score` 确认属性/气血/食物饮水全部正常。重启驱动（完整冷启动而
   非仅 `update`）后二次复验，行为一致。

**与 §7.68/§7.76 的区别（明确排除，非同一形状）**：本档案确实也有
经典的 `wgargoyle.lpc`/`bgargoyle.lpc`（白无常/黑无常）
`present(ob)` 门控 `call_out("death_stage", ...)` 五阶段对话链（位
于 `鬼门关`/`酆都城门`），且 `wgargoyle.lpc` 的 `init()` 正确地对
`wizardp(previous_object())` 做了排除（管理员角色路过不会触发这条
链，符合本项目已确认的既有惯例，未见异常）。但本条修复的根因与这
条对话链完全无关——是 `阴曹入口`（死亡后第一站）的移动指令被共用
派工器在方向未列入 `exits` 前直接拒绝，`valid_leave()` 根本没有机
会执行，不是 `present()` 检查落空或链条被中断。

### 已知 bug 类别逐项核对（除上述新发现外）

- **§7.86（留言板 `post` 崩溃）**：不适用，本档案在更早的 WASM 阶
  段已扫描修复过全部 14 处（见上一节）。本次现场复测 `post test
  post`（中央驿站"酸甜苦辣留言版"），`.` 结束后"留言完毕。"，
  `look board` 能看到新留言，无崩溃。
- **§7.11（`log_file()`/`write_file()` 缺 `assure_file()`）**：未观
  察到；死亡记录 `open/death/death_record`、`data/board/` 等写入路
  径均正常落盘，无 "No such file or directory" 类报错。
- **§7.5（自定义 securd/securityd ACL 拒绝编译期探测）**：不适
  用——`securityd.lpc` 与 `kxkj` 逐字节相同，那边已确认无此问题，
  本档案全程游玩（含死亡/复活/贴板）也未见任何 ACL 拒绝痕迹。
- **§7.73（NPC `create()` 里无防御的 `carry_object()->wear()` 链）**：
  未触发；新手房 `quest_girl.lpc`、雪村区多个 NPC 正常加载，无因
  装备链失败而中断房间 `create()` 的现象。
- **§7.98（daemon `create()` 忘记 `seteuid()`）**：未观察到；boot
  日志除既有的编译期警告外无 `explode()`/`sscanf()` 崩溃形状。
- **§7.34（printf 调试信息泄漏）**：未发现残留 `printf("%O...` 或
  裸 `tell_object` 调试断点。
- **§8.13（wizlist 二次登录死锁）**：不适用——本档案权限存于
  `adm/etc/wizlist` 纯文本，不是需要单独 WIZ 密码二次验证的机制；
  多次重连、`(manager)` 显示均正常。
- **§8.14（IP 封禁误用反解主机名）**：`goto`/`transfer` 等管理员
  路径正常，未见连线即被拒的现象；本轮均用 `127.0.0.1` 连线，未见
  反解相关报错。
- **§8.15（大小写不匹配档名运行期崩溃）**：全程游玩未触发；
  本档案是本 session 已知会命中 §8.15 一类模式的 ES2 家族之一，但
  本次实际路线（新手房→中央驿站→雪村→死亡区）未踩中任何一处。
- **§7.90（评估成本上限过低）**：`config.fluffos` 沿用家族常见默
  认值 `700000`（`kxkj` 自己是 `1500000`），本次游玩全程（含移动、
  战斗、复活）未观察到任何 eval-cost abort 或"bug found, report
  it"提示；暂不判定为需要调高，留待后续更大范围游玩时复查。

### 额外顺手修复：master.lpc 把编译警告当错误广播给玩家（对齐 `kxkj` 已有修法）

`kxkj`（同代码血统）的 `master.lpc` 早前已经把 `log_error()` 里的
`efun::write("编译时段错误：" + message)` 改成只在 `message` 不含
`"warning:"` 时才广播；`kxkjii2` 这份存档没有这个过滤，导致注册/
装备/进房间等任何触发懒编译的操作都会把内部档名、行号、"Unused
local variable"级别的无害警告原样刷给正在连线的普通玩家。已在
`kxkjii2` 自己的 `master.lpc` 里补上同样的过滤（保留写日志，只是不
再广播警告级别的消息）。现场验证：重启驱动后重新注册一次
`fluffos`，整个注册流程不再出现任何"编译时段错误："前缀的警告刷
屏，功能行为不变（真正的编译错误仍会照常广播，未测试到真错误场
景，逻辑与 `kxkj` 完全对齐）。

### 测试覆盖小结

注册（含账号丢失重建、密码变更核实）→ `look`/`score` → `enter` 正
式进世界 → 移动（新手房→狂想空间入口处→中央驿站→雪村黄土小径，管
理员 `goto` 快速定位）→ 留言板 `post`/`look board` → 战斗
（`fight dog`，真实杀伤分支）→ 完整死亡 → 复活出口 bug 定位与修复
→ 修复后完整复活链路复验（含冷启动后二次复验）→ 清理测试残留
（`death_record` 测试行、`data/board/start_b.o` 测试留言、
`data/clan.o` 的例行序列化 mtime 变动均已用 `git checkout` 还原，
不纳入本次提交）→ 正常 telnet 断线以确保账号存档落盘。

## §7.100 跨库扫描修复（`ROOM` 基类同款 `replace_program()` 致命形状）

- 同款 `inherit ROOM; ... replace_program(ROOM);` 冗余自替换（AGENTS.md
  §7.100）：与姊妹库 `kxkj` 完全同构，`work/` 下 1,310 处存活匹配，全部
  标准独立行形式，脚本一次性删除，无不规则残留。房间生成工具
  `obj/roommaker.lpc` 与 `kxkj` 字节相同，模板本身未把冗余调用写进生成
  结果，不受影响。`data/` 下额外核查过，无命中。验证：真实 debug 驱动
  干净编译启动、端口正常监听，`debug.log` 无新增 "cannot replace"/错误
  行。

### ```§7.112``` residual-gap closure (2026-08-20)

Corpus re-scan (`grep -rl 'call_out("death_stage"' ... | filter for missing guard`) found unguarded `init()`-scheduled `death_stage()` call_out chain(s) in `open/death/npc/bgargoyle.lpc`, `open/death/npc/wgargoyle.lpc` that the original two-wave sweep (see AGENTS.md §7.112) missed -- same reconnect-triggered duplicate-chain bug, different filename/lineage. Added the standard `query_temp("death_stage_active")`/`set_temp`/`delete_temp` re-entry guard, adapted per file's own exit points. Compile-verified via `lpcc --batch`.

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

## Ported §10.7 go.lpc/clan fixes from sibling kxkj (2026-08-21)

`cmds/std/go.lpc`, `cmds/adm/update_dir.lpc`, `cmds/imm/{ls,lstree}.lpc`,
`cmds/clan/c_create.lpc`, and `adm/daemons/cland.lpc` all confirmed
byte-identical (md5sum) to `kxkj`'s pre-fix copies. `kxkj`'s round-four
§10.7 deep test found 4 real bugs:

1. `go.lpc`'s `.lpc`-suffix check sliced only the last 2 characters
   against the 4-character literal `".lpc"`, so it never matched and
   always appended `.lpc` -- including to paths that already had it.
   Since the exits mapping is held by reference, this permanently and
   cumulatively corrupted any room's exit whose destination lacked a
   literal `.lpc` suffix in source, breaking that exit for every player
   after the first use until reboot -- a severe navigation-corrupting
   bug. Same copy/paste bug in `update_dir.lpc` (made that admin
   recompile tool a total no-op) and cosmetically in `ls.lpc`/`lstree.lpc`
   (wrong file-type coloring).
2. `c_create.lpc` called `CLANV_D->create_clanv()`, which doesn't exist
   on the live daemon -- the silent undefined-function no-op meant a
   clan founder's own `clan/name` property was never set.
3. `cland.lpc`'s `clan_query()` lacked the `undefinedp()` guard its
   sibling `clan_set()` has, crashing `c_list` with "Value being
   indexed is zero" under a specific directory/data-entry mismatch.

Ported all fixes directly from `kxkj`'s fixed files rather than
re-deriving them. Compile-verified via `lpcc --batch` (not
independently live-boot-tested on this lib -- the fixes were already
proven live on `kxkj`).

## §10.7 shop purchase + sect apprenticeship (2026-08-24) -- both clean, no bugs found

Two gaps flagged as never tested in this lib's history: `buy` at a
`SHOP`-type store, and `apprentice` (拜师) at an NPC sect master.
Live-boot tested with the (manager) `fluffos` account (real telnet
disconnect afterward, save residue reverted via `git checkout` --
this run only touched money/family/inventory scratch state, no
persistent account change was intended).

**Shop purchase (`/open/center/room/store.lpc`, 中央驿站商店)**: this
lib's only `SHOP`-type stock (`std/room/shop.lpc`) starts genuinely
empty (`sells = ([])`) -- there's no seeded starting inventory
anywhere in the two `SHOP`-inheriting rooms found (`store.lpc`,
`open/magic-manor/town/town20.lpc`); stock is populated entirely by
players `sell`-ing items to the shop first, which the shop then
resells. This is a real design (matches `do_list`'s own "在这你可以
买到" empty-until-stocked framing), not a bug. Tested the full cycle
with a cloned `/open/main/obj/sword.lpc` (base `value` 400): `sell
sword` -> correctly priced at trade-skill-adjusted `(int)(400/400*
(300+trade_lv))` = 301 (三银一文钱), item appears in `list` priced at
face value 400 (四两银子) as expected. `buy sword` first correctly
failed ("你身上没有足够的钱币买东西") when the player's cash (301)
was less than the buy-side price `v/100*(230-trade_lv)` = 916;
after topping up with a cloned gold coin (10301 total), `buy sword`
succeeded, charged exactly 916 (九银十六文钱), left correct change
(9385 = 九十三两银子 + 八十五文钱), moved the sword into inventory,
and removed the now-fully-bought-out entry from `list`/`sells`. All
change/inventory math checked out exactly; no crash, no double-spend,
no stock-count mismatch.

**Sect apprenticeship (`apprentice` / `cmds/std/apprentice.lpc` +
`feature/apprentice.lpc`)**: checked this lib's `apprentice.lpc`
against the AGENTS.md §7.117 "did you betray your old sect" pattern
(unguarded `family_name` string comparison rejecting first-time
applicants with no family yet) before testing live -- this file does
**not** have that shape. Its only prior-membership check is `if
(me->query("family")) { ... "决定背叛师门" ... }` (a plain existence
check, correctly falsy for a fresh character with no `family` set
yet), so it was never a §7.117 candidate and needed no fix. Live
test: joined the `fighter` class (`join`, near
`open/snow/npc/master_liu.lpc`/雪苍派 in 雪苍紫云宝殿,
`/open/snow/room/room2`), then `apprentice master liu` -> NPC's
`attempt_apprentice()` checked class match (`fighter`) and `str >=
20` (both satisfied by a fresh character's defaults), immediately
`recruit`-ed the player with no rejection or betrayal-check false
positive. `score` afterward correctly showed `雪苍派第五代弟子`
(5th-generation disciple) and `师父： 刘全书` (master: Liu Quanshu) --
family/title assignment and generation-number formatting all correct.

No programming bugs found in either area; both are clean. ~90 tool
calls for this session (boot, both playthroughs, code review, cleanup).

## AGENTS.md §7.19 sweep (2026-09-01): `enable_player()` reentrancy from `init()`

Same corpus-wide bug class as `mhxy`/`wuhanzhan` (AGENTS.md §7.19), and
byte-near-identical to the sibling fix on `kxkj`: this lib's
`feature/command.lpc` `enable_player()` wrapper (around the raw
`enable_commands()` efun) is reachable from an NPC's `init()` via a
redundant `create()`-then-`init()`-calls-`setup()`/`reset_me()` chain --
confirmed via a body-aware static scan of every `init()` in this lib: 6
NPC files call `setup()`/`reset_me()` from `init()` (e.g.
`d/snow/npc/waiter.lpc` and the `open/gblade/npc/pker*.lpc` family),
after `create()` already made the object `living()`. Calling
`enable_commands()` a second time on an already-`living()` object makes
the driver re-invoke that object's own `init()` as a side effect,
re-entering the same chain while the original call is still on the
stack -- genuine reentrancy, crashing with "Too deep recursion" (most
likely on an NPC's first-ever preload/compile).

`feature/damage.lpc`'s `revive()` calls `enable_player()` again while
the object is still `living()`. This confirms a bare `if
(living(this_object())) return;` guard would be the WRONG fix -- used
the same true reentrancy-flag fix as `mhxy` instead: a `nosave private
int in_enable_player_now;` set for the duration of the wrapper's body,
guarding only genuine same-call-stack reentrancy while leaving the
legitimate revive re-enable unaffected. `enable_player()` had a
pre-existing early return, `if (!this_object()) return;`, right at the
top -- added `in_enable_player_now = 0;` before that return too
(rewritten as a 2-line block) alongside the fall-through exit at the
end. Verified via a single-file `lpcc --batch` compile check (PASS) --
not individually live-boot-tested.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 21 line(s) in 10 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-04）— `<../x.h>` includes resolve: 32 more files load

35 files (the `open/start/` areas and the like) include a header named relative to themselves in angle brackets
(`#include <../start.h>`). The driver refuses `..` in a `<...>` name, so they died with `Cannot #include`. The master's
`include_file()` already turned an absolute `<...>` name into a quoted-style one; it now does the same for a name that starts
`../` (`"./" + path`; KB 04 §6.1). `lpcc --batch` loads 33 of the 36 files that carry such an include (HEAD: 1); the 3 that
still fail are `open/start/room/bad{2,3,4}.lpc`, whose `../badman.h` is not in the archive. The newly loading files carry
warnings of the classes the rest of the lib has (stray Big5 backslashes, unused locals, `greeting()` return types): the lib's
warnings pass has not been done.

## 深度功能测试（§10.7，2026-10-04）— stray backslash before a closing quote

A Big5 character whose second byte is 0x5C was written with one extra backslash after it (the old driver read `5C 5C` as one backslash and so completed the character) and the UTF-8 conversion kept it (KB 03 §4.4). Before a closing quote it escapes the quote, the string runs into the next line and the file does not compile. `scripts/lpc_fix_big5_quote_backslash.py` deletes it when the character before it encodes to cp950 with 0x5C as second byte and the quote ends an expression. Here: `open/scholar/room/newplan/npc/guard8.lpc` and `data/autoload/scholar/secret_book.lpc`, the same two files as in `kxkj`.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 5 here-document block(s) repaired (3 with the terminator glued to the last text line, 2 with it indented), so `End of file in text block` no longer hides the room or object behind them: `open/capital/wind-rain.org/obj/bird-blade.lpc`, `open/capital/obj/bird-blade.lpc`, `open/capital/room/king/kr4-5.lpc`, `open/prayer/room/westarea/t.lpc`, `open/prayer/room/uhen/16.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-04）— paths named in another case

The archive comes from a case-insensitive host: files are stored as `BAGUA0.lpc`, `longjing.C`, `d/SHAOLIN/`, the code names them in lower
case (`__DIR__ "bagua0"`, `"tea/longjing"`, `"/d/shaolin/..."`), so the rooms, NPCs and items behind them could not be loaded (a `.C` file is
not an `.lpc` file; KB 03 §4.5). `scripts/lpc_case_paths.py --convert --apply kxkjii2`: 14 file(s) renamed to lower case (`.C` -> `.lpc`,
`.H` -> `.h`) and 26 path reference(s) in 22 file(s) rewritten to the new spelling; 0 skipped, 0 ambiguous. Load check of the 60 objects that were renamed, edited or name a renamed path (HEAD against the working tree, an object is the same under any spelling of its path): 46 PASS -> 60 PASS, 0 that loaded before fail now, 14 more load.

14 files moved (13 `.lpc`, 1 `.C`); mostly under `open/main/room` (13), `open/killer/home` (1). A rescan with `scripts/lpc_warnings.py kxkjii2` is still due: the renamed files are compiled for the first time.

## 深度功能测试（§10.7，2026-10-05）— room base survives a raising NPC

`scripts/lpc_resilient_room.py --apply`: `make_inventory()` of `std/room.lpc` loads each inventory object as `if (catch(ob = new(file)) || !objectp(ob)) return 0;`. `new()` of a file that is not there returns 0 (the room just lacks that NPC), but `new()` of a file whose `create()` raises (a skill file for `set_skill()` this archive never had, a `carry_object()` item that is not there, a header that never shipped) raised inside the room and the room did not load at all. The wrong-case renames of this lib (the section above) make the NPCs behind them reachable for the first time, so a room that holds one with such a content gap would have gone from "NPC missing" to "room missing"; now it loads without that NPC, as it did before. The room base compiles and loads with the change (HEAD against the working tree). KB 03 §4.5.

## 深度功能测试（§10.7，2026-10-05）— tail() simul_efun

`scripts/lpc_add_tail.py --apply`: `cmds/apr/tail.lpc` calls `tail(file)`, an efun of the MudOS this archive ran on that FluffOS does not have (`Undefined function tail`: the command did not compile). `adm/simul_efun/file.lpc` now defines `void tail(string file)`: the last 10 lines of the file, written to the player. Load check (HEAD against the working tree): 1 of the 1 tail command file(s) failed to load at HEAD, all load now, and the simul_efun file loads. KB 04 §6.2.

## 深度功能测试（§10.7，2026-10-07）— 兵器的 `actions` 函数指针

`set("actions", (: WEAPON_D, "query_action" :));`：旧 MudOS 把 `(: 字符串, "函数" :)` 当作 call_other 函数指针，本驱动把它当作表达式函数指针，求值只得到字符串 `"query_action"`。没有对应兵器技能时 `feature/attack.lpc` 直接用兵器的 `actions`，`COMBAT_D` 拿到的不是 mapping，`reset_action()` 后仍不是，记一条 bad action 就不出招——拿着这些兵器打不出攻击。改成别的兵器早已用的 `(: call_other, WEAPON_D, "query_action" :)`（KB 04 §6.10）：`std/weapon/throwing.lpc`、`std/weapon/stick.lpc`、`std/weapon/whip.lpc`、`std/weapon/sword.lpc`、`std/weapon/lance.lpc`、`std/weapon/arrow.lpc`、等共 13 个。改动的文件在 HEAD 与工作树分别加载（新进程），无回退。

## 深度功能测试（§10.7，2026-10-07）— 编译警告整理

先用 `scripts/lpc_twin_port.py adopt kxkj kxkjii2` 把 kxkj 警告整理提交（13b6c22f0aa）里的改动搬到 1737 个修改前与它一致的文件（逐文件核对非 ASCII 文字：除 kxkj 自己删掉的以外没有丢失或改动），其中包括四把兵器的 `(: __FILE__, "query_action" :)` -> `(: call_other, __FILE__, "query_action" :)`（原写法在本驱动是表达式函数指针，拿着这些兵器不出招，KB 04 §6.10）。剩下的再跑 `scripts/lpc_warnings.py kxkjii2 --fix`，共改动 1741 个 `.lpc` 和若干 `.h`。
手工：`adm/daemons/logind.lpc` `get_id()` 只在 `#ifdef MAX_USERS` 分支用的局部变量，声明挪进同样的条件里；`obj/mailbox.lpc` 群发信件 `send` 时 `mail["to", groups[i]];` 什么也没做（LDMud 的多值 mapping 写法），信件没有收信人字段；改成 `mail["to"] = groups[i];`（kxkj、kxkj1 同改）。
HEAD 与工作树分别加载（新进程）：1653 -> 1653 通过，无回退。

启动时警告 91 -> 0；新进程登录正常。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 1 处比较、0 处去后缀（如 `adm/daemons/network/httpd.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 5 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 4 个，只在 #if 分支用的声明移进分支 0 个文件；改动 8 个文件，HEAD 与工作树各载入一次无回退（8 objects; HEAD PASS 7, tree PASS 7; regress 0; newly loading 0），这些文件的警告 9 -> 0。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 4）

- `daemon/class/officer/cmds/powerup.lpc`：`count + count / 2;` 结果被丢弃，官职战力少算三分之一；改为 `count += count / 2;`。
- `open/scholar/npc/fall.lpc` `in_combat()`：十行 `(: perform_action, "…" :);` 只造函数指针不调用；作者意图（逐个出招）无法确定，改成注释保留原列表，行为不变。
- `open/scholar/room/newplan/npc/guard4.lpc`：`(: perform_action, "universe.tengin" :),` 同上改为注释，`delete_busy()` 照旧执行。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-12）：编译警告收尾

可编译文件中的编译警告 62 → 0，不加 pragma。本库与 kxkj 同一份代码：用 `lpc_twin_port.py` 把 kxkj 同日的修正整体搬过来（57 个文件逐 token 相同，`open/start/npc/b_guard.lpc` 因 `#include` 写法不同手改），再跑一轮 `toolkit_fix.sh` 确认没有本库独有的警告。

**发现的真 bug（同 kxkj）：**
- 7 个首领战斗喊话的 `(: "cmd god_kee" :)` 只是返回字符串，从不施展；改为 `(: command, "cmd god_kee" :)`。
- `d/snow/npc/keeper.lpc`、`waiter.lpc`、`open/capital/npcbak/solder_officer.lpc` 在已含 NPC 的 `F_VENDOR` 前面又 `inherit NPC;`，`nomask` 重定义，从来载不进来；删去叶子那行后载入。
- `(: "random_move" :)` 的 NPC 从不走动，改为真指针；`open/poison/npc/bigsnake.lpc`、`snakeking.lpc` 的 `special_att()` 修好后才接上（原来把敌人数组传给 `tell_room()`）。

**其余（同 kxkj）：** `ITEM` + `F_LIQUID` 容器写出 `liquid::long(raw)`；与 `feature/damage.lpc` 全局 `i`/`ghost` 同名的叶子变量改名（`ncount`、`self_ob`），`g1.lpc` 的 `leader` 改名 `helper`；`gwhip` 的 `skill_improved`、`b_guard` 的 `greeting` 签名；港口房间与 `make_room` 的原型；冗余继承。

改动的 58 个对象 HEAD 与工作树各载入一次：HEAD PASS 54，tree PASS 57，regress 0，新载入 3（上面 3 个 NPC）；`open/gblade/npc/wen-fun` 两边都因装备不存在的刀在 `create()` 失败。`lpc_audit_removed_locals.py` 0 处待看。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。47 个文件 98 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）；`x op= 浮点` 先把浮点转成整数再运算（系数小于 1 时 x 直接变 0），改为 `x = to_int(x op ...)`：`/daemon/skill/shasword.lpc`（`me_lv *=`）、`/open/beggar/skill/shasword.lpc`（`me_lv *=`）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。
- 2026-10-14：21 个存档文件（留言板 16 个、其他 5 个；`data/board back/acelan_b.o`, `data/board back/adam_b.o`, `data/board back/cccc_b1.o` …）还是原档案的 GBK 编码，没有转成 UTF-8，`restore_object()` 报 `Invalid utf8 string` 后对象以空数据启动（表情守护进程没有表情、留言板没有帖子、玩家无法载入）。`scripts/lpc_save_encoding.py` 逐个按 GB18030 解码，结果按存档格式解析通过才写回（KB 03 §4）。

- 2026-10-14：72 个文件因 `Illegal to inherit after defining global variables` 整份不编译：FluffOS 要求所有 `inherit` 写在第一个全局变量之前，MudOS 不管。`scripts/lpc_fix_inherit_order.py` 把写在 `inherit` 之前的全局变量（以及声明全局变量的头文件的 `#include`）挪到最后一个 `inherit` 之后（KB 04 §6.3）。随后 toolkit_fix.sh 一轮清掉新编译文件露出的警告（nosave 函数 0、空 return 0、未用局部变量 8）。新进程比对 HEAD 与工作树：74 个对象，新增载入 72，回退 0。

- 2026-10-14：`include/sec_kee.lpc` 用了颜色宏却没有 `#include <ansi.h>`，补上后载入。

## 独孤九剑招式表越界（2026-10-15，KB 06 §7.243）

同 kxkj：`daemon/skill/lonely-sword.lpc` 取招越界（8 招按 15 招取），加 `pick_action()` 收在最后一招。

## 存档读不出来：BIG5/GBK 0x5C 字后的反斜杠（2026-10-15，KB 03 §4.4）

`/data/board back/bss.o`、`/data/board back/guilty.o`、`/data/board back/hide_b1.o`、`/data/board back/skillswy_b.o`、`/data/board back/sun.o`、`/data/bss_record/heart.o`、`/u/w/wade/chinese.o`：第二字节为 0x5C 的字（功、许、么、俞、賊……）MudOS 存档时写成 `\\`，转成 GB 后字保留，多出的一个反斜杠转义了后面的引号（`成功\",` 字符串收不了尾），或反过来，MudOS 当作被 0x5C 转义的引号成了字符串的结尾（`出\"俞" >`）。`restore_object()` 报 `Illegal mapping format`，留言板等从空白开始。在出错处去掉或补上这一个反斜杠，直到能读回（`scripts/lpc_save_encoding.py --from-raw`），驱动核对全部能读回。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

1 个文件、3 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`）：`carry_object()` 得 0，接着的调用报 `Bad argument 1 to EFUN call_other()`，NPC 根本载入不了，该有它的房间里就少了这个人。多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/d/snow/npc/obj/thin_sword`、`/d/snow/npc/obj/pink_cloth`、`/d/snow/npc/obj/shoe`）。每处改为 `{ object carried_ob = carry_object(...); if (carried_ob) carried_ob->wear(); }`（`scripts/lpc_guard_carry_object.py`）：NPC 照常出现，只是不带这件东西；文件补回来（或是虚拟对象）照样会带上。载入检查：改动的文件改前能载入 0 个，改后 0 个（0 个原来载入不了），没有退步；其余 1 个另有原因（多为 `set_skill()` 了本库没有的武功）。

## 去掉的预定义宏 `SAVE_EXTENSION`（2026-10-18，KB 04 §6.11）

老版 MudOS 给每个 LPC 对象预先定义了 `SAVE_EXTENSION`（`".o"`）；FluffOS 的 ChangeLog（COMPAT_BUSTER 一条）把它删了，改用 `__SAVE_EXTENSION__`。本库没有自己 `#define` 这个宏，用到它的文件一律 `Undefined variable 'SAVE_EXTENSION'`，整个对象载入不了。改成 `__SAVE_EXTENSION__`（`scripts/lpc_fix_predefined_macro.py`）：`adm/daemons/network/netmail.lpc`、`obj/token.lpc`。`token` 是帮派领袖信物；`netmail` 是网络邮件守护进程（本库缺 `mailer.h` 等头文件，改后仍载入不了）。改后用 `lpcc` 逐个载入这些对象：1 个通过，1 个还有别的错误（`adm/daemons/network/netmail`：/adm/daemons/network/netmail.lpc:17: error: Cannot #include mailer.h）。

## `move()` 的目标房间文件不存在时不再抛错（2026-10-18，KB 06 §7.96）

`feature/move.lpc` 的 `move()` 把 `err = catch(dest = load_object(dest))` 当存在检查，可目标文件不存在时 `load_object()` 返回 0、`catch` 不触发，接着 `dest->receive_object()` 抛出 `Bad argument 1 to EFUN call_other()`。留言板 `std/bboard.lpc` 的 `setup()` 把自己 `move()` 到 `location` 房间，那是巫师的私人房间时（档案里没有这个文件），留言板连同刷出它的房间一起载入不了。`catch` 之后补上 `if (!objectp(dest)) return 0;`（kxkj 系是 `ob`），移动失败、对象留在原处。抽样（每库 300 个对象）里原先因此失败的 30 个对象，现在 21 个能载入。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 1 个对象设了本库没有文件的武功（1 个名字，最多的是 `fonxanforce`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：1 个里 1 个通过。（`scripts/lpc_guard_set_skill.py`）

## 全局头文件丢了 1 个宏（2026-10-19，KB 04 §6.16）

`/include/globals.h` 里没有定义 `MAILDIR`，用到它们的物件（名单里 1 个）编译时报 `Undefined variable`/`Undefined function`，整个物件载入不了（编译器在第一个未定义的名字上停下，后面的错误和警告都看不到）。同系的库在各自的头文件里都有这几行：照其中和本库共有文件最多的那个库，原样补到 `/include/globals.h` 最后一个 `#define` 之后，宏体里出现的路径在本库里都存在。名单里的物件除了这几个宏之外还有别的错误，暂时仍载入不了。（`scripts/lpc_restore_defines.py`）

## BIG5 的 0x5C 尾字节（扩展）（2026-10-19，KB 06 §7.266）

BIG5 里 `功` 等字的第二个字节正好是 0x5C（反斜杠），作者在它后面多写了一个 `\`，转 UTF-8 后这个多出来的 `\` 跑到了收尾引号前面，把引号转义掉，字符串一直吃到文件后面。`scripts/lpc_fix_big5_quote_backslash.py` 原先只在引号后面跟 `, ) ; } ] +` 或行尾时才删；这次把“引号后面紧跟颜色宏再接字符串”（`HIY"功\"HIR"』"`）也算进去，删掉多余的 `\`。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 两个斜杠开头的物件路径（2026-10-19，KB 06 §7.276）

2 个文件、2 处物件路径写成 `//…`（如 `carry_object("//clone/cloth/hic_cloth")`）：`/open/gsword/room1/blood/room1/r1.lpc`、`/open/gsword/room2/lee.lpc`。当年的驱动不介意（路径先被规范化）；新驱动把原样的字符串交给 master 的 `valid_read()`，securityd 按 `//clone` 查目录，NPC 的 euid 没有权限，报 `Read access denied.`，NPC 载入不了。改成一个斜杠。

## 补回本库没有的基类文件，第二轮（2026-10-19，KB 04 §6.15、§6.18）

宏有定义、基类文件却不在档案里：继承它的对象载入时报 `Inherited file '…' does not exist!`，编译扫描看不到这一类（`scripts/lpc_missing_inherits.py` 能列出）。同系的库里有同一个文件，原样拷来（`scripts/lpc_restore_bases.py`）；基类和继承它的对象 include 而本库没有的头文件一起带来。每个基类补回后单独载入，再载入使用它的对象，载不进来、或一个用户也载不进来的撤掉了。

- `/std/room/class_guild`←kxkj1：1/1 个继承它的对象载入

逐个与 HEAD 对比载入，没有退步。

## 旧驱动的类型宽松：缺省参数、无类型形参、数组初始化、`class` 变量（2026-10-19，KB 04 §6.19、§6.20）

原来的 MudOS 把调用少传的参数补 0、把没写类型的形参当 `mixed`、不检查变量的声明类型与初始值，也允许变量叫 `class`；这个驱动在编译时全部拒绝，整个物件载入失败。修了 13 个文件：`/cmds/arch/edguild.lpc`、`/obj/dagger.lpc`、`/open/capital/npc/master_chen.lpc`、`/open/capital/npcbak/master_chen.lpc`、`/open/killer/home/rbde.lpc`、`/open/killer/home/rbds.lpc`、`/open/killer/home/rbdw.lpc`、`/open/killer/home/rbe.lpc` 等 13 个（`scripts/lpc_round_files.py` 的修复轮：调用处补写 `0`、无类型形参补 `mixed`、`string X = ({...})` 补星号、void 函数的返回值，以及 `class` 变量改名 `pick_class`）。逐个文件在 HEAD 和改后载入对比：这些文件里 5 个原来载入失败、现在载入，没有退步。

## `x == "a" || "b"`：后面的字符串常量永远为真（2026-10-19，KB 06 §7.281）

`if (arg == "yuyou" || "yu you")` 里的 `"yu you"` 是非空字符串，永远为真，整个条件对任何 `arg` 都成立；作者要的是每个字符串都和变量比较。在每个字符串前补上变量和运算符（`scripts/lpc_fix_literal_or.py`；`forrest2.lpc` 是 `dir == "north" && "south"`，手工改成 `(dir == "north" || dir == "south") && ...`）：`/daemon/skill/moon_sword.lpc`（1 处）。

## 一个巫师目录里的 NPC 多出来的局部变量（2026-10-19，KB 04 §6.10）

`u/w/wade/npc/lover.lpc` 的 `string who, dir, master, item;` 四个局部变量都没有用到（这个文件因为前面的修复才开始能载入，终局扫描才看到警告），删掉。

## 比较链的人工修正（2026-10-20，KB 06 §7.282）

`daemon/class/blademan/obj/mkblade.lpc`：注释写明 sharp 在 8 以上的武器和材质为 blacksteel / crimsonsteel 的刀剑（倚天剑、屠龙刀）不会被血气特攻溶毁，条件却写成 `material != "blacksteel" || material != "crimsonsteel"`（永远为真），这两把刀照样被毁；改成 `&&`（两处）。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 2 处）。改动：`/daemon/skill/dragon-blade.lpc`（1 处）、`/daemon/skill/lungshan.lpc`（1 处）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 7 个存档共 7 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/data/board back/clam_1.o`（1 处）、`/data/board back/hell.o`（1 处）、`/data/board back/lord_b.o`（1 处）、`/data/board back/lungshan.o`（1 处）（等共 7 个存档）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 4 个函数没有补（other 4）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/daemon/class/killer/obj/ninja-force.lpc`:`force_damage`、`/daemon/skill/darkforce.lpc`:`force_damage`、`/daemon/skill/ejinforce.lpc`:`force_damage`、`/daemon/skill/god-try.lpc`:`sp_attack2`。

## 运行期目录 `log/nosave` 不存在，写日志的 `write_file()` 直接报错（2026-10-22，KB 03 §4.3 补充）

这个库的 12 个文件里有 25 处 `write_file("/log/nosave/...")` / `log_file("nosave/...")`（`static` 改 `nosave` 时连字符串里的日志路径一起改了，原来是 `log/static/`）：`nosave/CRASHES`、`nosave/PURGE`、`nosave/NEW_CRASHES` 等。压缩包和站点包里没有这个目录，`write_file()` 在目录不存在时抛 `*Wrong permissions for opening file /log/nosave/... for append. "No such file or directory"`，调用它的函数（杀人记录、重启记录、`call` 日志……）当场中断。把 `log/nosave` 记进 `scripts/wasm_keep_dirs.txt`（站点和 pristine 树都按它建空目录）；没有把字符串改回 `static`。证明（`scripts/lpcc_eval.py`，`catch(write_file("/log/nosave/ZZTEST", ...))`，fqyy2 / hy5 / bmxkx2001 的新进程）：补目录前报上面的错误，补后写成功。

## `log/` 下的日志子目录没有人建：写日志的 `write_file()` / `log_file()` 报错（2026-10-22，KB 06 §7.358）

这个库的代码往 `log/` 的 7 个子目录写日志：`log/BUG`（`daemon/class/blademan/master_mou.lpc`）、`log/RECORD`（`adm/daemons/channeld.lpc`）、`log/appo`（`daemon/class/swordsman/sun_fire_sword/sha_kee.lpc`）等。压缩包、`git clone` 和站点包里都没有这些目录（本地启动没有写过它们，`gen_keep_dirs.py` 没记），`write_file()` 对不存在的目录抛 `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"`，调用它的函数在写日志那一行中断，后面的奖励、标志、步骤都没有执行。本库的 `log_file()` 是 `write_file(LOG_DIR + file, text)`，目录不存在就抛同样的错误（实测）。把 `log/BUG`、`log/RECORD`、`log/appo`、`log/mblade`、`log/net`、`log/sky`、`log/sword` 记进 `scripts/wasm_keep_dirs.txt`（`scripts/lpc_keep_log_dirs.py`；站点和 pristine 树按它建空目录）。证明（`scripts/lpcc_eval.py`，在 `/adm/daemons` 这类目录下的求值对象里写 `/log/zzdirprobe/...`，新进程）见 KB 06 §7.358 的实测表。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 1 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：各派掌门的辈分判断（`name[0..1] == "澄"`）永远不成立。

本库 1 处（1 个文件）：与汉字常量比较 1 处。例：`msg[0..1] != "【"` → `msg[0..0] != "【"`（`/feature/message.lpc:45`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：2 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 2 处（1 个文件）：`if ((strlen(name) < 2) || (strlen(name) > 12)) {`（`/adm/daemons/logind.lpc:1131`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## Gsword 出口仍指向 /u/b/bigcat（2026-10-23，KB 06 §7.371）

剑客区已在 `/open/gsword/`，出口与 mob 路径仍写 `/u/b/bigcat/…`。`scripts/lpc_fix_bigcat_gsword.py` 在目标存在时改写；无对应文件的 `ntree`/`wtree`/`etree` 出口删除。本库 36 处。证明：kxkjii2 的 `forest3` HEAD 北向 `/u/b/bigcat/room/forest4`，改后 `/open/gsword/room/forest4` 可加载；`tree1` 只剩南向回 `tree`。


## 巫师区出口 faceoff / rence / niulang / yihua（2026-10-23，KB 06 §7.372）

`/u/f/faceoff/`、`/u/r/rence/`、`/u/onskyer/niulang/`、`/u/skinys/yihua/` 对应区域已在 `/open/world1/faceoff/bird/`、`/open/prayer/`、`/d/niulang/`、`/d/yihua/`。`scripts/lpc_fix_wizard_area_exits.py` 在目标存在时改写，仍缺失的出口行删除。本库 12 处。证明：dreamofseven wood5 四向可加载；xlqy_new2007 天河东西向 niulang；kxkj kitchen7 → prayer。


## `/open/` 上残留的 `== !"…"` / `|| "…"`（2026-10-23，KB 06 §7.280 / §7.281 Also）

与 kxkj 同源：`deserter.lpc`、`doorm.lpc` 两处（见 §7.280 / §7.281 Also）。`/open/` 不再被 SKIP。

## 小火龙学者/毒师闪避分支恒假（2026-10-23，KB 06 §7.282 Also）

与 kxkj 同源：`small-dragon.lpc` 一处（§7.282 Also）。

## `/open/` 上残留的条件赋值（2026-10-23，KB 06 §7.290 Also）

与 kxkj 同源 15 文件（§7.290 Also）。

## /open/ 上丢失引号的 shout/say（2026-10-23，KB 03 §4.6 Also）

与 kxkj 同源：`open/poison/npc/low.lpc`（庄静柔）。见 §4.6 Also。

## /open/ 上残留的 score/HP 条 *2（2026-10-23，KB 06 §7.365 Also）

与 kxkj 同源：`open/killer/obj/two.lpc`（§7.365 Also）。

## /open/ 上残留的 force 当 wound（2026-10-23，KB 06 §7.241 Also）

与 kxkj 同源：`open/steeple/obj/npc/npc48.lpc`（§7.241 Also）。


## /open/ 上残留的 .c 路径字面量（2026-10-27，KB 06 §7.356 Also）

`lpc_fix_dotc_path.py` 曾把 `/open/` 当巫师家跳过。`open/killer/home/r0u.lpc` 的货物表仍写 `"/open/killer/npc/train_a.c"`，档案是 `train_a.lpc`；显式扩展名按原样解析，`new()` 得 0。改为 `.lpc`。证明：`lpcc_eval` HEAD `new(...train_a.c)` 为 0，改后 `new(...train_a.lpc)` 为对象。

## open 下死出口由对侧房间修好（2026-10-27，KB 06 §7.257 Also）

`lpc_fix_dead_exits` 的 SKIP 曾把 `/open/` 当巫师目录。本库本批出口改写见该提交（大小写/错名，由对侧出口回指判定）。证明见 KB。


## 对象路径残留 .c 后缀（2026-10-27，KB 06 §7.356 Also）

`set("objects"/"exits", …)` 与 `__DIR__"….c"` 在改名为 `.lpc` 后仍带 `.c` 时，`new`/`load_object`/房间 reset 找不到文件（血池房 `inv=0`）。凡旁有对应 `.lpc` 的，去掉 `.c` 后缀。证明：HEAD `stone2` reset 后 inv=0；改后 inv=1（`/d/youxia/obj/blood`）。

## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（2026-11-03，start_call_out 清 eval_function）

同 kxkj：`feature/action.lpc` 补 `remove_call_out("eval_function")`；`dreamwings` 去掉无效的 `me->remove_call_out((: call_other…:))`。

## 深度功能测试（2026-11-04，ARMOR/SURCOAT 收养 §6.15）

`armor.h` 缺 `ARMOR`/`SURCOAT`（及 TYPE_*），`std/armor` 也无对应基类。从 sjpl2 收养 `armor.lpc`/`surcoat.lpc` 并补宏。证明：HEAD 全 FAIL → 树 PASS（battle_armor；raincoat 在有该文件的库）。

## 深度功能测试（2026-11-04，m_bow 薄别名 §6.15）

`obj/mm` `inherit "/std/weapon/m_bow"`，本库只有 `bow.lpc`。薄别名 `m_bow`→`bow`。证明：m_bow HEAD FAIL → PASS；mm 在无 `this_player()` 时 create 仍失败（AceLan 万用武器设计）另案。


## 深度功能测试（2026-11-04，DAEMON→cmd_m 语料扫 §6.16/§6.15）

`adm/daemons/network/pingd|pingtcp` 继承未定义的 `DAEMON`（TMI 惯例）。`mudlib.h` 补 `#define DAEMON "/std/cmd_m"`，收养精简 `std/cmd_m.lpc`（无 `config.h`），并补档案缺失的 `include/uid.h`。证明：抽样 jhfy/hy5/dreamofseven/fys/pkuxkx/xiyouji2003 HEAD 0/3 → 3 PASS。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，port 40160。`scripts/play_login.py` 注册并执行 `look`/`score`/`i`/`quit`，驱动 stdout 与 `debug.log` 无错误/警告。本轮无新编程缺陷。

## `sefun::cat()` 缺文件与目录保护修复（2026-11-15，KB 06 §7.388）

- `adm/simul_efun/file.lpc` 中的 `cat()` 未对其 `read_file()` 返回值判空（存在前置 `seteuid()`、`file_size()` 上限、`SECURITY_D->valid_read()` 或局部变量赋值，因而绕过了早期的裸体正则），缺失文件、目录或不可读时返回 `0` 并送入 `write()` / `receive()`；已通过 `scripts/lpc_fix_cat_unchecked.py --apply` 补全 `|| ""` 保护。
- 验证：`lpcc_eval.py` 缺失文件/目录 `cat()` 探针加载通过（`ZZT e1=0 e2=0`，无非字符串送入 `receive_message()`），`scripts/lpc_fix_cat_unchecked.py` 幂等复扫剩余 0。

## `pingd`/`pingtcp` `nosave` 函数修饰符修复（2026-11-19，KB 04 §6.10）

- `/adm/daemons/network/pingd.lpc`、`/adm/daemons/network/pingtcp.lpc` 中 `strip_callout(int num)` 原由 `static` 批量替换为 `nosave`，触发 FluffOS `Illegal to declare nosave function.` 编译告警并使内部函数公开暴露；核实全语料无跨对象调用后统一改回 `protected`。
- 验证：`lpcc_eval.py` 编译加载与 `strip_callout(0)` 返回 `0` 且无 `Illegal to declare nosave` 告警；`scripts/lint.py --rule ping-strip-callout-nosave` 零告警。

## 段云 `master_duan.lpc` `add_record()` 缺 `/u/b/bss/record` 保护（2026-11-19，KB 06 §7.386）

- `open/ping/npc/master_duan.lpc` 与 `open/scholar/room/newplan/npc/master_duan.lpc` 的 `add_record()` 在写入前直接 `explode(read_file("/u/b/bss/record"), "\n")`（文件不存在时 `--head` 报错 `*Bad argument 1 to explode()`）；改为 `|| ""` 兜底。
- 验证：`kxkj` `lpcc_eval.py` `new("/open/ping/npc/master_duan")->add_record("zztest")` 由 `--head` 崩溃转为 `err=0` `PASS`，`scripts/lint.py --changed HEAD` 零告警。
## `->query*()` 拼写错误修复（2026-11-19，KB 06 §7.397）

- 全语料排查无定义函数调用（`call_other` 静默返回 `0`），修正 `/open/capital/npcbak/duan2.lpc`、`/open/capital/npc/duan2.lpc`、`/open/death/npc/ghost1.lpc`（共 `3` 个文件） 中的 `->qurey`/`->qeury`/`->quert`/`->queyr`/`->quety_temp`/`->querk_skill`/`->quert_respect`/`->query_tmp`/`->quary`/`->queryr`/`->quer` 等拼写错误为标准方法名，消除功能失效或条件误放行问题（保留原文件行尾）。
- 验证：全批 `698` 文件（`691/698` 编译通过、`7` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`dtxywzxzb` 非蜀山 `valid_learn` 由 `1` 转为 `0`，`fqyy2` `qurey=0 -> query=50`）；`scripts/lint.py`（新增 `query-method-typo`，共 `69` 条规则）全库与 `--fast` 零错误零告警；`10` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/open/beggar/skill/shadow-kill.lpc`、`/daemon/class/normal/cmds/make.lpc`、`/daemon/skill/bloods_sword.lpc`、`/daemon/skill/blood_sword.lpc` 等共 `5` 个文件 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## 扩展 `->delete_temp`/`->start_busy`/`->*_condition` 等拼写错误修复（2026-11-19，KB 06 §7.399）

- 扩扫 `->delete_tem`/`->strat_busy`/`->start_bus`/`->receive_damgae`/`->recive_damage`/`->receive_woud`/`->query_conditon`/`->apply_conditon`/`->clear_conditon`/`->query_skill_perpare`/`->start_perfrom`/`->is_figting` 等无定义拼写错误（避开真实方法 `del_temp` 与 `start_exert`），统一修正 `/daemon/skill/fly-blade.lpc`（共 `1` 个文件） 中的错误调用为标准方法名（保留原文件行尾）。
- 验证：全批 `130` 个 `.lpc` 差分编译通过 `115/130`（`15` 处 `wenfang*` 为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`aoxiangtianji` `clear_conditon` `10 -> 0`、`bxsj` `cond_typo=0 -> cond_fix=5` 且 `del_typo=1 -> del_fix=0`、`chidi` `busy_typo=0 -> busy_fix=1`）；`scripts/lint.py`（共 `70` 条规则）全库与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/daemon/class/blademan/master_ba.lpc`、`/daemon/class/doctor/cmds/acus.lpc`、`/daemon/skill/fly-blade.lpc`、`/open/wu/npc/jen_test.lpc`、`/open/wu/npc/sunjen.lpc` 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## 单行 `#define` 字符串未闭合修复（2026-11-20，KB 04 §6.33）

- 修复 `/open/common/common.h:27` 中 `#define PANTS\t\tCOMMON_OBJ"pants` 缺少闭合 `"`，补全闭合引号为 `COMMON_OBJ"pants"` 并保留原 LF 行尾。
- 验证：`lpc_format_changed.py --apply` 13/13 头文件零重排；`lpcc_eval.py` 验证通过（`wxddym` `/adm/daemons/skillsd1` 加载正常、`xkxc98sj`/`xkxz2` `F_ITEMMAKE` 由 `--head` 语法错误转为 `"/feature/itemmake.lpc"`、`kxkj`/`kxkj1`/`kxkjii2` `PANTS`、`fengyun434`/`fysjmb`/`xsfyssjb` `ansi4.h`、`wuhanzhan` `ansi1.h` 及 `silberland` `PMMASTER` 均通过）；`scripts/lint.py`（新增规则 #86 `unclosed-define-string`）`13/13` `HEAD` 正例与工作树/`silberland/work/sys/terminal.h` 反例单测通过，全库 `--all` 与 `--fast` 均 `0` 错误 `0` 告警；`13/13` 馆 `play_boot.sh`+`play_stop.sh`（端口 `47531..47543`）全部正常且 `ZERO_DRIVERS`。

## 代码位置全角标点与全角空格修复（2026-11-20，KB 04 §6.34）

- 修复 `/open/prayer/npc/new-pope.lpc:127` 代码缩进全角空格 `\u3000` → ASCII 空格（`1` 处，保留 LF 行尾与既有 `notify_fail(command(...))`）。
- 验证：`lpc_format_changed.py --apply` `32` 文件中 `26` 处重排（`0` 错误、盲区与 CRLF/LF 一致，其余 `6` 份历史未排版 `common.h` 保持原样）；`lpcc_eval.py` 验证 `23/23` 无前置报错文件（含 `hhsj`/`nitan170911`/`nitan6`/`wxddym` `<common.h>` `ZZT common=13 max=0 list=13` 及各剧情/NPC/房间/技能文件）均由 `--head` `Illegal character` 编译失败转为 `PASS`，`nt6`/`nt6nitan6win`/`xfbhh` `<common.h>`、`wqfy`/`zzfy`/`zzfy3` `/include/npc/npcd.lpc`、`wqfy` `newvoted.lpc` 与 `kxkj`/`kxkjii2` `new-pope.lpc` 均已消除全部全角字符语法报错（仅余既有的 `static`/缺失 `NPC_D`/文末缺 `}`/`notify_fail(command(...))` 问题）；`scripts/lint.py`（新增规则 #87 `fullwidth-code-punct`）通过 `32/32` `HEAD` 正例、工作树与 `sjpl2`/`sjplii` `welcome0.lpc` 反例单测，全库 `--all` 与 `--fast` 均 `0` 错误 `0` 告警；`14` 馆代表 `play_boot.sh`+`play_stop.sh`（端口 `47551..47564`）全部正常且 `ZERO_DRIVERS`。

## BIG5 `0x5C` 残留反斜杠转义闭合引号修复（2026-11-21，KB 03 §4.4）

- 清理 `/open/capital/npcbak/gy.lpc:20`、`open/center/{,npc/}gy.lpc:21`（`"战功\"`）、`/open/poison/obj/jade.lpc:6,8`（`"玉佩\"` 与 `玉佩\。`）与 `/open/start/npc/papa.lpc:26`（`"武功\"`）共 `5` 个文件的 BIG5 `0x5C` 残留反斜杠（保留原 LF 行尾）。
- 验证：`lpc_format_changed.py --apply` `17` 文件零重排（保留各文件原 CRLF/LF 行尾）；`lpcc_eval.py` 验证 `17/17` 文件均由 `--head` 编译报错（`Illegal character` / `End of file in string` / `syntax error`，其中 `es1_win` 与 `esI` 经 `--at /d/eastland/zzeval.lpc` 验证）转为 `PASS` 正常加载；`scripts/lint.py`（新增规则 #88 `big5-backslash-quote`）通过 `17/17` `HEAD` 正例、工作树与 `2` 份模板/转义反例单测，全库 `--all`、`--files` 与 `--fast` 均 `0` 错误 `0` 告警；`6/6` 馆实机 `play_boot.sh`+`play_stop.sh`（端口 `47565..47570`）全部正常且 `ZERO_DRIVERS`。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/cmds/apr/clone.lpc`、`/open/death/room/npc/king-1.lpc`、`/open/love/npc/1.lpc`（共 `3` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-21 颜色宏字串缺失闭合引号修复（KB 04 §6.43）

- 修复 `/open/poison/obj/esword.lpc` 第 `28` 行 `HIW"□NOR+...` 等多处 `NOR` 前缺失闭合引号导致的编译失败（补齐引号后恢复为可加载的 `"□W□M□□□B"`）。
- 验证：`lpc_format_changed.py --apply` 确认全批 `20` 份文件零重排且保留原行尾；`lpcc_eval.py` 实测 `20/20` 目标全数干净加载 `PASS`（`haiyang2`/`hy5`/`sje`/`shenzhou`/`tianxiawuxue`/`shenmo`/`kxkj` 等均由 `--head` 编译报错转为 `ok=1`）；`scripts/lint.py`（新增规则 #100 `unclosed-color-nor-quote`，`KB 04 §6.43`）通过 `8/8` `HEAD` 正例、`3/3` 反例、`--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`9` 馆代表（`haiyang2`/`hy5`/`hhsj`/`kxkj`/`shenmo`/`shenzhou`/`sje`/`tianxiawuxue`/`wxddym`，端口 `47512..47520`）通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-27 定时广播 `msgd.lpc` `do_delmsg()` 裸 `delmsg` 崩溃修复（KB 06 §7.423）

- 修复 `adm/daemons/msgd.lpc` 的 `do_delmsg()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%d", i)`，导致输入裸 `delmsg` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%d", i) != 1)`（`msgd-do-delmsg-null-arg`）。
## 深度功能测试（2026-11-29 Readiness Pass Wave 8）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=1`、`relogin=in:0`）。
- **实机漫游与指令集**：`play_walk_probe.py --moves 30` 遍历 16 间房、0 异常；`lpc_load_census.py --cmds` 93/93 全部通过（0 警告）。
- **加固**：与 `kxkj` 同源，`std/bboard.lpc` `setup()` 将 `restore();` 包装为 `catch(restore());`（KB 06 §7.255），防止损坏的留言板存档导致房间无法加载。

### 2026-11-30 跨库同源修复（Readiness Pass 2 Wave 7）

- 同步修复 `cmds/std/alias.lpc` 在 `me->query_all_alias()` 为 `0` 时直接索引 `alias[arg]` 崩溃（与 `kxkj` 同源），`lpcc` 编译 `0` 警告。

### 2026-11-30 深度功能测试（Readiness Pass 2 Wave 8：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick`：`188` 条玩家指令实机扫测，`0` 控制台/屏幕运行错误。
- `play_sweep_many.py --probe combat`：`11` 个目标实机战斗探针，`0` 错误。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 6 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`272v/1err->0`）：fixed adm/daemons/guildd.lpc mapp(temp) guard + cmds/apr/compare.lpc valid_read。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/apr/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

## Readiness C2 Wave 17 深度复测（2026-12-20）

- `play_survey.py --relogin`：`in`（`14` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`19` 房间 / `50` 步 / `0` findings；`play_combat_probe.py`：`0` findings。
- `play_sweep_lib.py --shapes one`：`181` 行 / `187` 动词，`4` 项 `needed-escape` 及 `1` 项 `stuck-reconnect`，`0` 运行期错误。
- `lpc_reach_census.py`：`NOSTART`（`/open/start/room/`）。
- `lpc_warnings.py`：`11763` 编译通过 / `332` 失败；`3` 条警告全部位于不可编译文件（`0` 独立警告）。
- 结论：clean，无源码改动。
