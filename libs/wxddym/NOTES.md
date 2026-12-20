
## 深度功能测试（第二轮，2026-08-03）

之前的会话只验证到"能登录、score 卡在'还没有出生'"这一步，把
"还没有出生"判断为既定的创世任务设计后就没有再往下走。本轮实际把
这整个"投胎"创世任务链走通了——`hhsj`（同宗，"洪荒世界"）那轮会
话明确说"完成整条链条超出首次上线验收的范围，没有走完"，本轮是这
个项目第一次真正把这一整套流程走到底。

proactive 检查 AGENTS.md 已归档的四类常见坏味道：`private nomask
command_hook` 命中的 `feature/command喵.lpc` 核实是死档案（真正生
效的是 `feature/command.lpc`，已经是干净的 `nomask`，通过
`F_COMMAND` 宏定义确认）；§8.9 的 age 判断本来就正确读的是
`user`；printf 调试残留、stat/water 键名均未命中。

**投胎流程实测**（通过自定义手机 App 协议，登录行格式
`id║密码║密文║邮箱`，命令走普通 telnet 一样的动词）：进入"世外桃
源"→（原本设计中提到的"四个方向选择品质"实际已被注释掉，只剩
south 一个有效出口，走 south）→"阎罗殿"→ 先 `washto 20 20 20 20`
（在忘忧池洗四项属性点，四个数之和须为80）→ `pianshu msx`（刷新天
赋）→ `knock 5`（选"光明磊落"性格）→ `born 扬州人氏`（选择投胎籍
贯，选项还有段氏皇族/唐门世家/中原苗家/关外胡家/慕容世家/欧阳世家
共七个）。

**发现并修复的一个真实 bug（新增 AGENTS.md §7.70）**：`born` 执行
到一半时，试图把角色移动进新手村"世界之树"广场，负责在这个场景生
成的 NPC `d/newbie/npc/laocunzhang.lpc`（老村长）编译失败：
`query("id", me)` ——这份代码库里 `query()` 的真正签名统一是
`query(string prop, int raw)`（`raw` 是"是否返回未格式化原始值"
的开关，不是目标物件！在 `feature/dbase.lpc`/`inherit/room/
room.lpc`/`adm/daemons/examined.lpc`/`u/rock/dbase.lpc` 四处定义
里核实过，签名完全一致）——把一个物件 `me` 传给期待 `int` 的第二
参数，是静态类型检查能直接抓到的错误。这行代码显然是想写"查询
`me` 自己的 id"，正确写法应该是 `me->query("id")`。已修复；用同一
个存档的 fluffos 账号在修复前后各走一次完整投胎流程对照验证：修复
前 `born` 卡死在这个编译错误上，`score` 一直显示"还没有出生呐"；
修复后完整走通，最终 `score` 正确显示【天界总管】称号、性格【光明
磊落】、天赋【如鬼似魅】【越空提升】、四项属性 20/20/20/20，食物/
饮水槽满，新手村场景和老村长 NPC 的问候语都正常渲染，没有再触发任
何报错。

**范围备注（这次没有一并修完，留给以后专门排查）**：用
`grep -rlP 'query\("[a-zA-Z_/]+",\s*(me|ob|user|this_player\(\)|
this_object\(\))\)'` 在这份档案全库扫了一遍，命中 **162 个档案**
——说明这不是孤立的一次打字失误，而是贯穿这份代码库很大一部分的
系统性习惯性写法（`feature/apprentice.lpc`、`kungfu/class/`下大
量武学招式档案等）。每一处具体会不会真的编译失败，取决于该调用点
`me`/`ob` 这类变量在当时的声明类型是不是能被驱动的静态类型检查器
看穿（比如声明成 `mixed` 就可能绕过编译期检查，只在运行时才出问
题，甚至完全不报错静默出错）——这次没有逐一验证，只修了实测过程
中真正拦路的这一处。162 个档案的规模明显超出单个 lib 深挖会话的合
理范围，已记录进 AGENTS.md §7.70，留给未来一次专门的系统性排查
（参照 §8.3a `command_hook` 那次批量排查的做法：先分类，每一处都
要过一遍真实开机验证再动手，不要盲目全局替换）。

顺带核对了 `d/register/entry.lpc`（"世外桃源"起始房间）`item_desc`
里注释掉的一段说明文字提到"四个不同方向的出口代表不同的角色发展方
向"，但对应的 east/south(原)/west 三个出口在代码里确实被注释掉
了——查证后发现这不是当前生效流程的缺陷：真正的选择"品质"/性格/
天赋机制早已迁移到阎罗殿的 `born`/`knock`/`pianshu` 这一套菜单命
令上，跑得完全正常，这三个方向出口和对应的 `roome.lpc`/`rooms.lpc`
/`roomw.lpc` 档案是被更新设计取代后留下的死代码，不是当前流程的必
经步骤，未做改动。

管理员账号 fluffos 因为本轮实际走完了投胎流程，存档
（`data/user/f/fluffos.o`、`data/login/f/fluffos.o`）里记录了真实
的天赋/性格/属性状态，已随本次改动一并提交（这是既有约定要持续维
护的演示管理员账号，不是随手创建的测试角色）。

**未覆盖范围**：门派拜师、真正的中原地图探索、战斗系统因时间原因
未实测（"投胎"完成后已可以正常使用 `score`，具备继续测试战斗的前
提条件，留给后续会话）。

## WASM 修复摘要（迁移自 meta.json 的 group_note）

自定义手机 App 协议（不是原始 telnet）：登录发送"id║password║ciphertext║email"（║ = U+2551），新角色创建发送"gender║img║nickname"（通过直接阅读 logind.lpc 的 jiance()/get_user()/get_char() 调用链逆向工程得出）。WASM 修复：修好了 GBK 每字 2 字节的 is_chinese() 检查（现在是码点判断），给 band.lpc 的 is_banned() 打了本地回环放行补丁，修复了 clone/user/user.lpc 的 accept_kill() 里 §7.50 的 is_killing(ob) 对 is_killing(ob->query("id")) 不匹配。score 卡在和 hhsj 相同的 nitan 血统"已出生"dbase 属性上（不是 bug，是有意的创世任务设计）。通过 adm/etc/wizlist 把 fluffos/Mud@2026 播种为 (admin)。完整的注册+look/score/quit+管理员 update 已在 WASM/原生下全程验证。

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BULLETIN_BOARD`、`DATABASE_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 5 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## §7.100 跨库扫描修复（ROOM 冗余 replace_program() 关闭包炸弹，2026-08-19）

同一形状覆盖到几乎所有房间基类（机制详见 AGENTS.md §7.100）。本库属
于该扫描已知最大规模的 10 个库之一。二进制模式脚本机械删除了 5921
处独立、未注释的 replace_program(ROOM); 整行。另外手工清理了造房工
具代码生成模板里内嵌的同一形状，共发现三份独立的造房工具
（`clone/misc/roommaker.lpc` 1 处、`u/lonely/obj/roommaker.lpc` 3
处、`u/lonely/obj/roommk.lpc` 3 处，后两份是巫师个人目录下的完整独
立拷贝，同样内嵌了这个模板 bug，一并清理）。删除总计 5928 行，与本
次扫描 FINDINGS.md 记录的 wxddym 存活命中数完全一致。

验证：干净启动一次真实调试驱动，端口 40189 正常监听，
work/log/debug.log 全程无新增内容。本库登录用自定义"指尖客户端" App
协议而非普通 telnet 文本菜单（详见上方"迁移自 meta.json"记录），且
第一行任意内容都会被 jiance() 无条件放行，真正的登录行要在第二行发
送 UTF-8 编码的 `id║密码║密文║email` 格式（GBK 编码会导致分隔符字
节不匹配、explode() 拆不出 4 段而报"未知错误"——排查耗时最长的一步）；
登录成功后世界会持续推送任务精灵后台广播消息，属正常游戏内容非卡
死。用已播种的 `fluffos`/`Mud@2026` 管理员账号连线成功（"目前权
限：(admin)"），在世界之树/村间小路之间往返移动，`look`/`score`
均正常，未见任何 "cannot replace"/"cannot bind" 或崩溃迹象（唯一
噪音是 `cmds/std/go.lpc` 首次惰性编译时打印的几个无害 Unused local
variable 警告，与本次修复无关）。测试产生的
`data/{login,user}/f/fluffos.o` 存档时间戳 diff 已 `git checkout`
撤销，不提交。驱动按精确 PID kill。

### ```§7.112``` residual-gap closure (2026-08-20)

Corpus re-scan (`grep -rl 'call_out("death_stage"' ... | filter for missing guard`) found unguarded `init()`-scheduled `death_stage()` call_out chain(s) in `d/death/npc/bai.lpc` that the original two-wave sweep (see AGENTS.md §7.112) missed -- same reconnect-triggered duplicate-chain bug, different filename/lineage. Added the standard `query_temp("death_stage_active")`/`set_temp`/`delete_temp` re-entry guard, adapted per file's own exit points. Compile-verified via `lpcc --batch`.

Note: `bai.lpc` has a PRE-EXISTING, unrelated compile error (`query("reborn_offer", ob)` -- bad arg-2 type, int vs object -- at the original file's own line, untouched by this edit) that makes the whole file fail to load regardless of this fix. Confirmed via `git diff` that the erroring line is unmodified context, not something this edit introduced. The guard fix is textually correct and ready the moment the underlying pre-existing bug gets fixed separately.

## §7.30 uninitialized-mapping accessor sweep (2026-08-20)

Corpus-wide mechanical sweep of the `feature/skill.lpc` shared-lineage
bug (confirmed independently on `xiakexing2017`/`jqxz2015`/`haiyang2`
via round-four testing): 5 accessor(s) in this file returned a raw
never-initialized `mapping` instance variable (defaults to `int 0`,
not `([])`, until first assigned), crashing any unguarded
`keys()`/`sizeof()`/indexing caller for a fresh/untrained character.
Fixed at the accessor level (`mapp(x) ? x : ([])`) per the documented
remedy. Verified via `lpcc --batch` static compile check only (not a
live boot) as part of a large mechanical sweep; not individually
functionally re-tested live on this lib.

## §7.79 `addn()` investigation on this lib -- NOT the misdirected-write bug (2026-08-21)

AGENTS.md §7.79 documents `addn("stat", delta)` bare 2-arg calls silently
writing to the wrong object on the `xfbhh`/`hhsj`/`nitan170911`/`nitan6`/
`nt6`/`nt6nitan6win` lineage, because those libs' `adm/kernel/simul_efun/
wizard.lpc` defines a broken `addn` shim whose `this_object()` resolves to
the simul_efun object. `wxddym` was flagged unconfirmed because it has no
such shim anywhere in its tree (~67 files / ~143 call sites, mostly
`kungfu/class/` and `kungfu/skill/`), so it was unclear whether `addn()`
resolves to anything at all here.

Live-driver test (real boot on port 40189, admin `fluffos`/`Mud@2026` via
the app protocol, using the `update <file>` wizard command -- which forces
a real compile via `call_other(file, "???")` -- to force-load individual
`.lpc` files and read the compiler's own error text):

- Confirmed via source grep first: no `addn` definition anywhere in the
  simul_efun chain (`adm/single/simul_efun.lpc` includes 9 files under
  `adm/simul_efun/`, none define `addn`), and no `addn` in fluffos'
  own `src/packages/*/*.spec` efun tables -- so it isn't a native efun
  in this driver build either.
- Live compile of `/d/tiezhang/obj/haigu1.lpc` (a clean, isolated
  bare-call site: `addn("init", 1);` in `init()`, no other bugs in the
  file) produced a **hard compile-time error**, not a runtime
  misdirect: `Error: Undefined function addn`, and the whole file then
  fails to load (`*No program in object '/d/tiezhang/obj/haigu1'!`).
  Any room/NPC that clones or references this object is broken outright,
  not just the one stat write.
- Live compile of `/d/qingcheng/obj/zhui.lpc` confirms this is not
  limited to bare 2-arg calls: both `addn("count", -1);` (bare) and
  `addn("neili", -300, me);` (explicit 3-arg target, the "correct" form
  per the §7.79 remedy pattern) fail identically with `Undefined
  function addn`. So in this lib `addn` is not a degraded/misdirected
  efun -- it is completely absent, at every call arity.
- `/kungfu/class/misc/jinlun-fawang.lpc` and `/kungfu/class/hengshan/
  xian.lpc` also fail to compile, but carry additional *unrelated*
  pre-existing bugs of their own (an undefined `full_self()`, a
  `query("prop", object)` arg-2-type bug matching this file's own
  earlier `query()` signature note above, and in `xian.lpc` an
  `inherit F_MANAGER;` macro-not-a-string syntax error) -- so those two
  are not clean single-cause reproductions, `haigu1.lpc`/`zhui.lpc` are.
- Smoking gun for *why*: `clone/npc/warcraft.h:609` contains
  `return efun::addn(prop, data);` -- explicit `efun::` scope
  resolution, meaning whoever wrote this mudlib assumed `addn` was a
  genuine **compiled-in driver efun**, not a mudlib-level function. The
  `xfbhh`/`hhsj` lineage's `wizard.lpc` shim was almost certainly a
  patch someone wrote for a driver build that lacked this efun -- but
  the shim itself has the `this_object()` bug documented in §7.79. This
  driver build (`fluffos/build-debug`) lacks the efun entirely and
  `wxddym` never got an equivalent simul_efun shim, so every `addn()`
  call site in this lib -- bare or explicit-target, `kungfu/` skill
  effects or room objects like `haigu1.lpc`/`zhui.lpc`/`xiang.lpc` --
  fails to compile and the containing file never loads.

**Conclusion: this is scenario (a) from the investigation brief** -- a
hard "Undefined function" failure, not the silent stat-misdirection
shape from §7.79. It's also broader than a simple copy of the §7.79
remedy would fix: `warcraft.h`'s `efun::addn(...)` call would still fail
even with a working simul_efun `addn()` added (that scope operator
specifically bypasses simul_efun), and cross-object calls like
`no4->addn(...)`/`who->addn(...)`/`me->addn(...)` elsewhere in this lib
depend on the *target* object defining its own `addn`, not the caller's.
A real fix needs to enumerate all of: bare self-calls, explicit-target
calls, cross-object `->addn()` calls, and the `efun::addn()` call in
`warcraft.h`, and is out of scope for this investigation session --
left for the orchestrator to scope as a follow-up (no fix applied here).
No lasting changes made to this lib this session; the only writes were
transient login-tick save-file churn on the demo `fluffos` account,
reverted with `git checkout` since no real gameplay progress happened.

## §7.79 `addn()` fix on this lib (2026-08-21)

Implemented the fix scoped out of the investigation above. Added a
simul_efun shim in `adm/simul_efun/object.lpc` (the file's own object-
utility helpers, e.g. `present()`/`destruct()`, made it the closest
stylistic fit -- this lib's `wizard.lpc` is narrowly about wizhood/
SECURITY_D status, unlike the `xfbhh`/`hhsj` lineage where that
filename happened to hold the (broken) shim):

```lpc
varargs mixed addn(string prop, mixed data, object ob) {
  if (!ob) ob = this_object();
  return ob->add(prop, data);
}

varargs mixed addn_temp(string prop, mixed data, object ob) {
  if (!ob) ob = this_object();
  return ob->add_temp(prop, data);
}
```

Both delegate to `feature/dbase.lpc`'s existing `add()`/`add_temp()`,
matching the proven §7.79 remedy pattern exactly. Added `addn_temp` too
after grepping the tree and finding ~100 more bare `addn_temp(...)`
call sites with the identical undefined-function problem (not
mentioned in the original investigation, which only grepped for
`addn(`) -- same root cause, `add_temp()` already existed on
`feature/dbase.lpc` alongside `add()`.

Also fixed the one `efun::`-scoped call site: `clone/npc/warcraft.h:609`
was `return efun::addn(prop, data);` -- that scope-resolution operator
can only ever bind to a genuine compiled-in driver efun (which this
build lacks), so no simul_efun shim could ever fix it while the prefix
stayed. Changed to a bare `addn(prop, data)` so it now resolves through
the new shim.

**Live verification** (real boot, port 40189, admin `fluffos` via the
app-protocol Python harness -- note: this mud's status bar re-broadcasts
every real-time second or so, which made a naive fixed-idle-timeout
`recv()` loop hang indefinitely waiting for a quiet gap that never came;
had to switch to a hard wall-clock cap per read instead of relying on
socket idle-timeout):

- `update /adm/single/simul_efun` and the driver's own boot log: no
  compile errors, simul_efun object loads clean (also implicitly proven
  by the fact the driver accepted connections at all -- a broken
  simul_efun refuses to boot).
- `update` on both files named in the original investigation:
  `/d/tiezhang/obj/haigu1.lpc` recompiles clean (`重新编译...成功！`);
  `/d/qingcheng/obj/zhui.lpc` still fails, but now *only* on its
  pre-existing, unrelated `query("prop", object)` arg-2-type bug (the
  same widespread ~162-file pattern noted elsewhere in this file's
  earlier round-two entry) -- zero "Undefined function addn" anywhere
  in either file's output now.
- Spot-checked ~15 more files across different areas of the tree via
  `update` (`kungfu/skill/xianglong-zhang/long.lpc`,
  `maze/battle3/meng/kehan.lpc`, `clone/npc/warcraft.lpc` (pulls in the
  fixed `warcraft.h`), `maze/necropolis/npc/zombie_power.lpc`,
  `d/gaibang/obj/qingzhu-ling.lpc`, `kungfu/class/misc/qilin.lpc`,
  `maze/battle3/ydmen.lpc`, `clone/goods/cemashi.lpc`, several more):
  **zero** produced an "Undefined function addn" error anywhere. Several
  fully compiled clean end-to-end (`adm/npc/obj/drum.lpc`,
  `adm/daemons/bunchd.lpc`, `kungfu/skill/tie-zhang.lpc`); the rest
  still fail to load, but exclusively on the same pre-existing,
  unrelated `query()`/`query_temp()` arg-2-type bug family (and in a
  couple of cases `full_self()`/`add_skill()` undefined-function bugs
  and one `GUARD_CMD` undefined-macro bug) -- none of which this task
  was scoped to touch.
- **Live functional trigger** (not just compile-check): `clone
  /d/tiezhang/obj/haigu2` twice in a row, each time cleanly succeeding
  with no runtime error. That file's `init()` does
  `ob = new("/d/city/obj/duanjian"); ob->move(me); addn("init", 1);`
  guarded by `query("init") == 0` -- a bare, self-target 2-arg call
  identical in shape to the one from the investigation's clean repro.
  Before this fix the whole object would have failed to compile at
  clone time; after, it clones and its `init()` runs to completion
  (confirms the shim's `this_object()` default-target path actually
  executes at runtime, not just that it type-checks). Sibling
  `/d/tiezhang/obj/haigu1.lpc` was also tried but hit a *separate*,
  pre-existing, unrelated bug first: `new("/u/qingyun/mingjiao/obj/
  parry_book")` returns 0 because that file doesn't exist anywhere in
  this lib, so `ob->move(me)` on the next line throws before ever
  reaching the `addn()` call on the line after -- a genuine missing-
  content bug, not touched here, and coincidentally why the
  investigation's original repro on `haigu1.lpc` only ever exercised
  the *compile-time* addn error, never its runtime behavior.
  A full combat-triggered, `score`-visible stat change (e.g. via
  `kungfu/skill/tie-zhang.lpc`'s clean `addn("neili", -100, me)`) was
  not pursued -- it requires training the skill and a live combat
  encounter, which didn't fit this task's bounded budget on top of the
  compile sweep and the haigu2 functional trigger above; the shim's
  explicit-`ob`-target path is structurally identical to the proven
  self-target path already exercised live, and to the same one-line
  redirect pattern validated on six other libs per §7.79.

**Known, deliberately out-of-scope residual** (already flagged in the
investigation above, confirmed still present): bare/direct `addn()`/
`addn_temp()` calls -- including the explicit-3rd-arg-target form like
`addn("neili", -300, me)` -- resolve through the new simul_efun shim
correctly, because the compiler binds unqualified identifiers to
simul_efun at compile time. But dot-call sites like `me->addn(...)`,
`no4->addn(...)`, `who->addn_temp(...)` (found e.g. in
`adm/daemons/bunchd.lpc`, `adm/npc/obj/drum.lpc`,
`adm/daemons/auctiond.lpc`, `kungfu/skill/longxiang/perform/
longxiang.lpc`) do **not** -- `call_other()`/`apply_low()` has no
simul_efun fallback in this driver (confirmed by reading
`fluffos/src/vm/internal/apply.cc`'s `apply_low()`), so those call
sites compile clean (the compiler can't statically verify methods on a
dynamically-typed `object` call_other target) but will throw
"Undefined function addn" *at runtime* the moment they actually
execute, unless the target object happens to independently define its
own `addn()`. `bunchd.lpc` and `drum.lpc` both compiled 100% clean in
this session's spot-check specifically because of this blind spot --
compiling clean is not proof those particular calls work. Left
unfixed per this task's explicit scope (shim + the one `efun::` site
only); a real fix for the dot-call sites would need either a shared
base-class `addn()`/`addn_temp()` wrapper on `feature/dbase.lpc` itself
(so every object that already has `add()` also has `addn()` on its own
program, closing the `call_other` gap) or a per-call-site rewrite back
to bare calls with an explicit target -- worth a dedicated follow-up
session.

No driver crash, no new debug.log entries, no other files touched.
Reverted transient `data/{bunchd,dbased,newsd}.o` and demo-account
`fluffos` save-file churn from the login/clone testing with `git
checkout` before committing (per the standing "git add -u, not bare
dir" + "no runtime logs in docs" conventions) -- only the two real
source edits (`adm/simul_efun/object.lpc`, `clone/npc/warcraft.h`) are
part of this commit.

## §10.7 round-three/four gap closure: 拜师 apprenticeship, map exploration, combat (2026-08-24)

Closed the three gaps the earlier §10.7/round-two sessions left explicitly
untested (see the round-two entry above): sect apprenticeship, real map
exploration beyond the newbie-village starting room, and combat. Also
specifically checked whether `bai.lpc`/`apprentice.lpc` needed the §7.117
"first-time applicant has no family yet" guard, since this lib's
`bai.lpc`/`apprentice.lpc` files had only been touched for the unrelated
§7.70 `query()` arg-type bug this session, never audited for §7.117.

**§7.117 check -- clean, no fix needed.** `feature/apprentice.lpc`'s
`recruit_apprentice()` already guards the betrayer comparison with
`family_name = ob->query("family/family_name"); if (family_name &&
family_name != my_family["family_name"])` (existence-checked before
comparing). `cmds/skill/apprentice.lpc` and `cmds/skill/recruit.lpc`
(the interactive verb wrappers) both gate every family-name comparison
behind `mapp(family) && ...`/`mapp(ob->query("family")) && ...`. All
three already match the "correct" pattern from the AGENTS.md §7.117
catalog. Confirmed live: a fresh, family-less character's apprenticeship
completed cleanly with no false "背叛师门" rejection (see below).

**Map exploration**: walked the newbie-village road network on foot
(世界之树 -> 青石小路 -> 练武场 -> 后村小路 -> 后村山路 -> 乱石岗, and
back), then used the admin `goto` wizard command to reach
`/d/shushan/bingqiku` (蜀山派/Shushan-sect weapon hall, part of the
`中原正道` righteous-sect network reachable from the main city map) and
back to newbie-village combat rooms. No broken exits, no crashes.

Noted but NOT fixed (no error signature, matches the existing "dead
newbie-quest menu option" pattern already documented in this file's
round-two entry): `d/newbie/npc/huabo.lpc`'s village-exit dialog
(`ask hua about 出村`) only *displays* option "1" (leave to 扬州武庙) even
though the underlying `get_select()`/`get_sel_fam()` code for option "2"
(teleport to one of six family/宗族 entrance rooms) is still fully
functional if invoked directly -- looks like an intentionally
simplified/pruned menu, not a break. `d/newbie/npc/wubo.lpc` (the
newbie-quest's own designated apprenticeship target, id `wu bo`/`wu`/
`bo`) has its `attempt_apprentice()` override entirely commented out, so
`bai wu` there leaves the offer permanently pending (the base
`feature/apprentice.lpc` main-flow calls `ob->attempt_apprentice(me)`,
which silently no-ops via this driver's call_other-to-missing-function
behavior -- no error, just nothing happens). This makes the in-village
"拜师" newbie-quest step (topic 107 in `laocunzhang.lpc`) permanently
uncompletable as written, but it never surfaced as a crash or logged
error, so per this project's "no error signature = design, not a bug"
rule it's documented here rather than "fixed" -- worth flagging for a
future content-focused pass, not a programming-bug sweep.

**Apprenticeship -- works cleanly.** Used a real sect master instead:
`kungfu/class/shushan/lingyunzi.lpc` (凌云子, 蜀山派/Shushan sect,
reachable via `/d/shushan/bingqiku`), whose `attempt_apprentice()` calls
`command("recruit " + ob->query("id"))` for a family-less applicant.
`bai yunzi` (id must include the space-separated full alias, e.g.
`bai wu bo`/`bai yunzi` -- bare concatenated ids like `bai wubo` don't
match `present()`) on the demo `fluffos` account (previously family-less
per the round-two entry) completed instantly and correctly: `score`
went from 【门派】普通百姓/【师承】你还没有拜师 to 【门派】蜀山派/
【师承】凌云子, title 蜀山派第四代弟子. No crash, no rejection, no
§7.117-style false "背叛师门" -- consistent with the clean guard code
found above.

**Combat -- works cleanly, but confirms a real bug elsewhere.** The demo
account's combat stats are effectively zero (战斗攻击力 1, 战斗伤害力 0
-- an artifact of the round-two "投胎" reincarnation choices, not this
task's concern) and `qi` (气血/HP) regen was capped below the 30%
threshold `kill`/`fight`/`hit` all require (`cmds/std/kill.lpc:39`,
`fight.lpc:29`, `hit.lpc:32`: `me->query("qi") < me->query("max_qi") *
3/10` -- a legitimate anti-suicide safety gate, not a bug). `yun heal`
topped `qi` over the threshold; `kill tu` (野兔/wild rabbit,
`clone/quarry/tu`, present in numbers in several newbie-village rooms)
then engaged combat cleanly: `看起来野兔想杀死你！`, the character's
near-zero combat stats correctly triggered the auto-flee AI path
(`看来该找机会逃跑了...`, moved rooms), repeated twice more with the
same clean resolution. No crash, no debug.log error from the fight
itself.

**Real bug found and fixed: `feature/dbase.lpc`'s `add()` crashes on any
non-interactive `add("potential", ...)`/`add("combat_exp", ...)`
call.** While waiting (real-time, for `qi` to regen) for the combat
test above, a genuine new runtime error appeared in `debug.log`:

```
执行时段错误：*Bad argument 1 to EFUN call_other()
Expected: object, string, array,  Got: int(0).
程式：/feature/dbase.lpc 第 81 行
物件：/clone/user/user
呼叫来自：/clone/user/user.lpc 的 reset() 第 83 行
呼叫来自：/feature/dbase.lpc 的 add() 第 81 行
```

`feature/dbase.lpc`'s `add(string prop, mixed data)` (the core
mapping-backed stat-write primitive nearly every object in this lib
inherits via `F_DBASE`) does `object me; me = this_player();` and then,
for `prop == "combat_exp" || prop == "potential"` specifically, calls
`me->query_temp("last_eat/exp")` unconditionally to check for an active
"just ate a food buff" exp/potential multiplier -- with no null check.
`this_player()` is legitimately 0 whenever `add()` runs outside an
interactive command context. `clone/user/user.lpc`'s own `reset()`
(a driver-invoked lifecycle callback, not player-initiated) does exactly
that: `add("potential", 1)` whenever `potential - learned_points < 100`
-- a condition true for essentially every low-level/fresh character,
including the demo account mid-testing. This is a real, previously
undocumented crash bug (call_other on `int 0`, a driver-API-misuse
pattern with a clean error signature), not a content/balance issue, and
it fires on `reset()` for any qualifying character, not just this
session's test account -- high blast radius since `add()` is the single
shared stat-write primitive.

Fix (one line, `feature/dbase.lpc` line 81):
```lpc
// BEFORE:
    if (me->query_temp("last_eat/exp") > 1) {
// AFTER:
    if (me && me->query_temp("last_eat/exp") > 1) {
```

Verified: `lpcc --batch` full-tree compile check passes clean (`PASS
/feature/dbase`); live `update /feature/dbase` on the running driver
recompiled successfully (`重新编译 /feature/dbase.lpc：成功！`); a
further ~115s idle wait with the fix loaded produced no recurrence of
the error (the mudlib's own `debug.log` rotated mid-session so an exact
before/after count wasn't directly comparable, but zero new occurrences
appeared in the post-fix window against the same live triggers that
produced one in a comparable pre-fix window).

Committed: the `feature/dbase.lpc` fix, plus the demo `fluffos` account's
real apprenticeship-and-combat progress (`data/{login,user}/f/fluffos.o`
-- per the existing convention of keeping this account's genuine
playthrough state). Reverted transient `data/newsd.o` churn. Driver
killed by exact PID, no tmux session left running, no test characters
created (all testing reused the existing demo `fluffos` admin account).

## §7.19 enable_player() reentrancy fix (2026-09-01)

Corpus-wide mechanical fix (AGENTS.md §7.19, Batch F of 6). Confirmed the
real active wrapper is `feature/command.lpc` via `F_COMMAND` (`inherit/char/char.lpc`
etc. all `inherit F_COMMAND` -> `/feature/command.lpc`); a same-directory
`feature/command喵.lpc` also has an identical `enable_player()` body but
nothing inherits it (confirmed with a corpus grep) -- a dead orphan file,
left untouched. Originally flagged as a possible false positive
(pre-existing `static int enabled = 0;` flag) -- but this is NOT the safe
shape: `enabled = 1` is set AFTER `enable_commands()` returns, not before,
so it does not guard the synchronous reentrant
`init()`->`setup()`->`enable_player()` call that happens DURING
`enable_commands()`. Confirmed the reachable chain is real:
`d/shushan/npc/zhangmen.lpc`'s `init()` unconditionally calls `me->setup()`
(line 53), which reaches `enable_player()`; `feature/damage.lpc`'s
`revive()`/`cmds/std/sleep.lpc`'s `wakeup()` re-invoke `enable_player()`
while already `living()`, ruling out a bare `living()` guard. Fixed by
adding a true `in_enable_player_now` reentrancy flag alongside the existing
`enabled` bookkeeping variable (left untouched, `disable_player()` still
needs it). Verified via single-file `lpcc --batch` PASS.

## Shop + compile-warning flood + goto bind crash (2026-09-04)

2026-08-24 already apprenticed demo `fluffos` to 蜀山派凌云子 — this
pass is shop-only. Login is still the Lonely GUI protocol: first line
`ver1.0,<ZJKEY>` (this boot the salt was literally `123456789abcd`),
send that same token (any non-empty arg except `6278038` works —
`jiance()` compares the *server* salt `str` against `ZJKEY`, so the
illegal-client branch is dead), then `fluffos║Mud@2026║x║x@x.com`
(U+2551 `║`, four fields). Comma-separated still fails with 未知错误.
Lands 世界之树 every reconnect (room is not sticky). `score` still
shows 【门派】蜀山派 / 【师承】凌云子. No player-visible
`编译时段错误` flood after the master `log_error` patch below.

**Shop — works.** `goto /d/city/zuixianlou` (醉仙楼) after the
messaged bind fix below. 店小二 is `F_DEALER`
(`d/city/npc/xiaoer2.lpc`: jitui/jiudai/baozi/kaoya). This family's
`do_buy` is GUI-quantity: bare `buy jitui` prompts
`你要买多少【jitui】？`; the list itself emits `buy 1 烤鸡腿`.
`clone /clone/money/gold` then `buy 1 jitui` →
`你从店小二那里买下了一根烤鸡腿`. Inventory after: 1两黄金 +
99两碎银 + 20文铜钱 + 烤鸡腿 (2 gold − 80文). No 丐帮 refuse
(character is 蜀山派; `feature/dealer.lpc` has no 穷叫化 gate
anyway). `list`/`buy` at 世界之树 hit `cmds/usr/{list,buy}` (摆摊)
instead — must be in the dealer room.

**Bug 1 — `log_error()` has no warning gate (AGENTS.md §15w).**
`adm/single/master.lpc` unconditionally broadcast every compile
warning as `编译时段错误` (Unknown #pragma / unused-variable / illegal
nosave). First login on the previous boot dumped dozens of them.
Gated with `strsrch(message, "arning:") == -1` (same as nitan3/es2).
Master object only picks this up on driver reboot. File is LF.
Post-reboot login transcripts have zero `编译时段错误` lines.

**Bug 2 — `goto` aborted on `MESSAGE_D->find_user()`. **
`cmds/wiz/goto.lpc` calls `MESSAGE_D->find_user(arg)`, which
`create()`s `/adm/daemons/network/messaged.lpc`. `startup_udp()` →
`socket_bind(socket_id, my_port)` got string `"10"`
(`Expected: int Got: "10"`). Uncaught error aborted goto before move;
player stayed at 世界之树. `LOCAL_PORT()` is
`((int) get_config(__MUD_PORT__))` but the bare `(int)` cast is a
no-op on the string `get_config()` actually returns, and
`MESSAGE_PORT` (defined 10 in `include/net/messaged.h`) arrived as
string `"10"` too. Fixed `create()` to
`my_port = to_int(LOCAL_PORT()) + to_int(MESSAGE_PORT);`. File is LF.
Reboot: messaged loaded cleanly during preload; live `goto` then
reached 醉仙楼 (`你化作长虹而去` / `你到了地方，落下遁光`).

**Bug 3 — same string-port class in `versiond.lpc`.** After
`Initializations complete` this boot logged
`*Bad argument 2 to socket_bind() Expected: int Got: "12"` at
`versiond.lpc:239` `in_server()`. Same shape:
`port = get_config(__MUD_PORT__) + VERSION_PORT` (`VERSION_PORT` is
12). Changed to `to_int(get_config(__MUD_PORT__)) + to_int(VERSION_PORT)`.
File is LF. `in_server()` only runs from `create()`, so this needs a
later reboot to bind; shop path does not depend on it. `payd.lpc`
`ZJPAYPORT` 3001 did not fire on this boot; `dns_master.lpc` uses
`SRVC_PORT_UDP(mud_port())` and did not error.

`debug.log` for `cd libs/wxddym && driver` is
`libs/wxddym/log/debug.log` (opened before chdir into `work/`).
Mudlib `error_handler()` returns `standard_trace` into that same
driver log; `log_error()` also appends to `work/log/log`. Truncated
debug.log before this boot; Boot Time Fri Sep 4 04:39:54 2026 matches.
Only runtime error this boot was the versiond bind above (pre-patch).
No new errors after the shop commands. Demo `fluffos` save churn
(gold/jitui) left uncommitted.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 4 line(s) in 1 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators (opener line, case)

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 more block(s) repaired: 1 where the text sits on the opener's line (`@LONG   text...LONG`, the newlines were lost): `d/city/task1/huodu.lpc`.

## 深度功能测试（§10.7，2026-10-05）— 任务表里的 `.c` 路径与任务守护进程的防护

`scripts/lpc_dynamic_rows.py`：`quest/dynamic_location` 里 1088 行写的是原档案的 `.c` 路径。转档时文件已改名 `.lpc`，而显式后缀按原样解析，`load_object("/d/x.c")`、`new("/d/obj/quest/x.c")` 返回 0 且不报错（KB 03 §4.2，KB 06 §7.220），所以 `adm/daemons/questsd.lpc` 读到的每一行都加载不出来：随机任务和任务物品从未生成，在 `create()` 里直接对结果调用 `tar->set()` 的版本还会崩溃，连带加载它的 cron 守护进程和 `give` 的任务钩子。这些行已改为 `.lpc`；另有 2286 行指向的文件两种后缀都不存在（档案缺内容），保持原样。
`scripts/lpc_dynamic_quest_guard.py`：2 处 `spread_quest()` 调用（`init_dynamic_quest()` 的循环里）包进 `catch()`，缺失的任务物品或编译不过的房间只跳过那一个任务，守护进程照常加载、其余任务照常生成。
验证：`adm/daemons/questsd.lpc`和 cron 守护进程在新进程里加载（HEAD 一次，工作树三次，选房是随机的）：HEAD 通过 2 个，工作树三次分别通过 2、2、2 个（共 2 个），无回退。

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `inherit/room/room.lpc`：`make_inventory()` 用 `catch()` 包住 `new(file)`，做不出来就返回 0；`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 崩溃，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-06）— 与 zhonghua2 同源的三处编译警告

- `include/npc/indian.lpc` 与 `masia.lpc` 共用全局名 `ma_sname`/`ma_pname`；两个头文件被同一个守护进程（`npcd` 等）一起包含时，后包含的印度名表覆盖马来名表，`generate_ma_name()` 生成的是印度名字。印度表改名 `in_sname`/`in_pname`（KB 04 §6.10）。
- `cmds/std/team/bunch.lpc`、`cmds/std/team/swear.lpc`：结义失败提示被多余的 `;` 截成两句，`fail` 只剩"……可惜现在有人不在，$N"，后半句"的提议只好作罢。"丢了；接回去。
- `clone/drug/fengdong.lpc`：`if (... < 10000) max1 / 2;` 是空语句，改成 `max1 /= 2;`（经验不足一万的对手，分身技能减半）。

验证：改动的文件和包含 `npc/indian` 的守护进程在 HEAD 与工作树分别加载（`scripts/lpc_listcheck.sh`，新进程），无回退。

## 深度功能测试（§10.7，2026-10-07）— 村长的疗伤说明被截断

`d/newbie/npc/laocunzhang.lpc`：新手村长讲内功疗伤的那段 `msg`，`"…达到一定等级。\n\n" HIY;` 后面单独一行 `"    更多相关帮助请参阅帮助文件 help force\n\n" NOR;`——多余的 `;` 把最后一句截掉了，颜色也没有还原（`NOR` 在被丢掉的那句里）。接回去（`scripts/lpc_join_cut_strings.py`，现在也认带颜色宏的字符串）。HEAD 与工作树分别加载（新进程）通过。

## 深度功能测试（§10.7，2026-10-08）— 编译警告整理、追杀任务杀手

`scripts/lpc_warnings.py wxddym --fix` 加 `scripts/lpc_fix_no_effect.py --apply`，共改动 2479 个 `.lpc` 和 35 个 `.h`（多为删去未用的局部变量）。HEAD 与工作树分别加载（新进程）：2124 -> 2123 通过，差的两项都不是这次改动造成：`d/migong/lev20/npc/lev3`/`lev5` 两边各有一个批量加载失败（已知的批量假象，单独加载都过），`quest/chousha/killer` HEAD 起就随机加载失败（见下）。改过的头文件的 2627 个包含者 2533 -> 2533 通过。审计列出的“删了但仍读取”都是重建后的声明语句里留下的名字（逐一看过不能编译的那些文件）。
手改：`globals.h` 有 `#define static nosave`，旧 `static` 函数成了 `Illegal to declare nosave function`，按扫描诊断把 10 个文件的 26 处改成 `protected`（master、treemap、questd、dbased、cmwhod 等）；`adm/daemons/natured.lpc` 空语句 `lt[LT_MON];` 删去。启动时警告 60 -> 0；新进程登录到版本验证正常。

追杀任务的三个杀手 `quest/chousha/killer.lpc`、`killer1.lpc`、`killer2.lpc` 的门派表里有本库没有的武功（honghua-shengong、dugu-jiujian、wugong-zhao 等十几种），`F_SKILL` 的 `set_skill()` 遇到就 `error`：`killer` 约一半加载失败，`killer2` 每次都失败。三个文件各加一个 `set_skill()`，跳过本库没有的武功（`map_skill` 随之跳过）；修正后 `killer` 单独加载 8 次全过，`killer2` 由 HEAD 失败变为通过。注意：本库没有地方放置 `quest/chousha/yelao1`（`d/wizard/guest_room` 里那一行被注释掉），`haojie.h` 也只有它在用，这几个杀手目前是休眠内容。
`d/city/task2/shashou.lpc`、`renzhi.lpc` 和 `inherit/char/manager.lpc` 调用 `NAME_D->man_name()` 等，本库的 `NAME_D`（`adm/daemons/named`）是保存玩家名字的，没有这些函数（来自 xkx100 的名字生成器没有带过来）；但没有任何文件生成 `renzhi` 或继承 `manager`，未改，记录在此。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 2 处比较、0 处去后缀（如 `adm/daemons/taskd.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。
使命任务：`adm/daemons/taskd.lpc` `alloc_task()` 的 `room[<2..<1] != ".lpc"` 让每个房间都被拒，`rooms -= ({ room })` 又拿 `zone + 名字` 去减只有名字的列表，于是无限重抽，`taskd` 从来加载不起来——玩家的 `task`、`locate` 指令只显示“这里发现了臭虫”。改正切片和列表（列表空了就停）；真正走房间之后首次冷加载要 5 秒以上，`maximum evaluation cost` 提到 10000000（nt6 原本就是最大值）。新进程建人物后 `task` 列出使命物品、`locate` 可用；HEAD 两者都失败。

- 2026-10-11：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 22 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 1 个，只在 #if 分支用的声明移进分支 2 个文件；改动 22 个文件，HEAD 与工作树各载入一次无回退（22 objects; HEAD PASS 20, tree PASS 20; regress 0; newly loading 0），这些文件的警告 27 -> 4。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 3）

- `clone/obj/genmap.lpc`/`traverser.lpc`：`DEBUG` 是空宏，调用处留下 `("text", n);`；改成空函数 `varargs void DEBUG(string fmt, mixed arg) {}`。
- `d/guiyun/jiuguan.lpc`（12 处）、`*/song/obj/bingfu.lpc`：`query_temp("cai_" + (i + 1, me) + "/name")` 是把 `me->query_temp(...)` 改写成 `query_temp(..., me)` 时括号放错，逗号表达式让键变成 `"cai_" + me + …`，酒馆菜单前移、兵符统军列表都读不到；改为 `query_temp("cai_" + (i + 1) + "/name", me)`。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查

- `include/globals.h` 原档用 `#define replace_program(x) ""` 关掉 replace_program，每个调用展开成孤立的 `"";`（110 条警告）。改为空展开 `#define replace_program(x)`，意图不变。
- `d/maze/` 五个 NPC（孽龙等）：`atoi((userexp, 6000))` 是逗号表达式，本库 `atoi()` 对非字符串返回 0，这一项恒为 0；原意无法确定，删去这一项（行为不变）。
- `cmds/wiz/who1.lpc` 孤立的分隔线字符串、`u/rock/duihuan.lpc` `for (i - 0; …)`，一并改正。
- 47 个对象载入无回退。

- 2026-10-12：`adm/npc/obj/xiang.lpc`、`u/jerry/obj/xiang.lpc` 写着 `int remove() { save(); }`，盖掉了 `feature/move.lpc` 的 `remove(string euid)`——这些存盘箱子/柜子被销毁时不从携带者身上减负重、不清 handing（KB 06 §7.239 变体，nitan_ceshi/tianxiawuxue 同类）。改成 `varargs void remove(string euid) { save(); ::remove(euid); }`。HEAD 与工作树各载入一次，regress 0（载不进的文件在 HEAD 就载不进）。

## 编译警告收尾（2026-10-12）

`scripts/toolkit_fix.sh` 一轮后，用 `scripts/lpc_twin_port.py adopt nitan170911 wxddym --pre e7b0eac1a63~1` 搬来 nitan170911 同日整理里与本库逐 token 相同的 15 个文件（幻境 `fairyland_quest/npc_obj/*` 的重复声明、`template/gem|weapon/*` 的模板表、`clone/obj/genmap.lpc`、`tianshen.lpc`），其余按同样的改法手工补，能编译的文件警告清零。改动的 81 个对象 HEAD 与工作树各载入一次：HEAD PASS 81，tree PASS 81，regress 0。

- `clone/misc/swmuding.lpc`（神木王鼎）：自己声明了一张 `insects` 表，与继承的 `clone/misc/muding.lpc` 的 `insects` 同名，而读表的是木鼎的代码，神木王鼎自己的虫表从来没用上。改名 `sw_insects`，`create()` 里 `insects = sw_insects;`（nitan170911 同修）。
- `clone/xiang.lpc`、`clone/newbox/xiang.lpc`、`clone/vip/xiang.lpc`：`varargs int remove() { saveone(); }` 盖掉了 `feature/move.lpc` 的 `remove(string euid)`，箱子销毁时不减负重、不清 handing；改成 `saveone(); ::remove(euid);`（KB 06 §7.239 变体）。
- `feature/food.lpc`、`feature/liquid.lpc`：`eat`/`drink` 对 `only_do_effect` 的物品 `return ob->do_effect(me)` 当命令结果，基类却是 `void do_effect()`；改 `varargs int do_effect(object me) { ...; return 1; }`，与重载它的 `water.lpc`、`wan.lpc`、`pigpart.h` 同型。
- `d/maze/*/maze.lpc`（9 个）与 `maze/forestnew/maze.lpc`：叶子的 `unique_rooms` 与 `VRM_SERVER` 的同名变量重复，叶子只把它传给 `set_unique_room()`，改名 `maze_unique_rooms`。
- `quest/shenshu/npc/man2.lpc` 前后两份 `order`/`data` 表，后面那份才被读到（`data` 前一份是短的旧稿），删去前一份；`man*.lpc` 的 `kill_ob` 在 `void` 基类上写成 `int`，改 `void`。
- `adm/daemons/fairyland_quest/room_readygo_hj.lpc` 每个名字声明两次的写法合成一次；`u/lonely/obj/roommaker.lpc`、`roommk.lpc` 的重复 `special_props` 删前一个；`d/jerry/job/peng/peng.lpc` 的 `ask_fail` 原型改 `int`（定义在 `dojob.lpc`，返回 1/0）；`u/lonely/obj/user/master.lpc` 两个 `static` 函数改 `protected`。
- 宏重定义 25 处（`BOOK`、`FUBEN_D`、`HISTORY_D`、`ansi2.h` 的 `BEEP`/`HIREV`/`ESC`/`DELLINE` 等）：有意的本地定义前加 `#undef`。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。9 个文件 12 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）；`x op= 浮点` 先把浮点转成整数再运算（系数小于 1 时 x 直接变 0），改为 `x = to_int(x op ...)`：`/kungfu/class/generate/killed1234.lpc`（`exp *=`）、`/kungfu/class/generate/killed1234.lpc`（`pot *=`）、`/kungfu/class/generate/killed1234.lpc`（`weiwang *=`）、`/kungfu/class/generate/killed1234.lpc`（`score *=`）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。
- 2026-10-14：技能文件里 29 处 `int power_point()` 返回浮点，经 int 返回被截断；本库没有调用者，改成 `float` 返回值，保留原数值（KB 04 §6.10）。

- 2026-10-14：36 个文件因 `Type of returned value doesn't match function return type ( int vs void )` 整份不编译：声明为 `void`（或没写类型）的函数却返回值，旧驱动照样把值交给调用者。调用者要用返回值的（add_action 处理函数、命令、辅助函数）改为它实际返回的类型：`changeshape()`。新进程比对 HEAD 与工作树：36 个对象，新增载入 36，回退 0（`scripts/lpc_fix_void_return.py`，KB 04 §6.3）。

- 2026-10-14（补）：上面改成有返回值的函数里残留的空 `return;` 改为 `return 0;`（值不变，消除 `Non-void functions must return a value`）。

- 2026-10-14：27 个文件把 `array` 单独当类型用（`array names;`），本驱动当成普通名字，报 `Illegal lvalue` 整份不编译；改为 `mixed *`，每个声明都带星号（`scripts/lpc_fix_array_type.py`）；2 个文件的函数声明为 `int`（或 `void`）却返回字符串、对象（`int query_seal() { return "…"; }`），旧驱动照样把值交给调用者；改为实际返回的类型（`scripts/lpc_fix_void_return.py`）（KB 04 §6.1、§6.3）。新进程比对 HEAD 与工作树：28 个对象，新增载入 20，回退 0。

- 2026-10-14（更正）：上一条把 `do_lianmo()`、`do_zhujian()` 也改成了 `mixed`/`string`，其实那里返回值的类型是因为前面的错误（未定义的函数）才变成未知，不是真的返回字符串；恢复为 `int`。

## 负数伤害当作消耗（2026-10-15，KB 06 §7.241）

`receive_damage("neili", -52)`、`receive_damage("qi", -12)` 之类把 `add()` 的负数写进了 `receive_damage()`：本库 `feature/damage.lpc` 对负数伤害报错（或归零），练功/运功时报 `F_DAMAGE: 伤害值为负值` 或消耗失效。已改为正数伤害，内力/精力类改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py`）：`/kungfu/skill/duanyun-fu`、`/kungfu/skill/feifeng-whip`。

## 内力/精力当作伤害种类（2026-10-15，KB 06 §7.241 第二类）

本库 `feature/damage.lpc` 的 `receive_damage()` 不接受 `jingli`/`neili`/`force` 等种类，`me->receive_damage("jingli", 30)` 之类在练功、绝招、吸取时报 `F_DAMAGE: 伤害种类错误`。7 处改为 `add(type, -N)`（`scripts/lpc_fix_damage_calls.py` 第二步）。


## 缺失的转世守护进程 `/adm/daemons/scbornd`（2026-10-15）

`SCBORN_D` 在 globals.h 中有定义，原始存档却只有 `help/scborn`，没有守护进程本身。绝招文件在每次施展时都调用 `SCBORN_D->valid_perform()`，`force.h` 的 `valid_public()` 调用 `valid_learn()`，天界入口和通天老仙调用 `check_data`/`check_data2`/`start_scborn`：全部报 `couldn't find object`。新增一个替身 `adm/daemons/scbornd.lpc`：对所有人回答“未曾转世”，转世本身仍不可进行（与存档一致），但上述调用不再报错。

## 其他体系的属性名（2026-10-15，KB 06 §7.241 第三类，`--any-file`）

另有 7 个文件（绝招、状态、物品、NPC 等，不限于 kungfu/skill）来自 gin/kee/sen/force 体系，同样按 kee→qi、gin/sen→jing、force→neili 改名（`scripts/lpc_port_es_props.py --any-file`）。

## 转码吃掉的引号（2026-10-15，KB 03）

原档在右引号前有一个孤立的 GBK 前导字节，转 UTF-8 时连引号一起丢了（如 `return name + HIM "发作身亡了;`），字符串一直延续到后面，文件编译失败：`/inherit/condition/damo`。补回引号（`scripts/lpc_fix_eaten_quote.py`）。其中 `/inherit/condition/damo.lpc` 不能编译时，所有 `damo_*`（达摩）中毒状态都载入失败。

## 寒星掌毒的伤害种类（2026-10-15）

`kungfu/condition/hanxing_poison.lpc` 的 `receive_wound("sheng", ...)`：本库没有 sheng 这一项，报错发生在 `apply_condition(..., duration - 1)` 之前，中毒的人永远不会好。按上下文（另一行是 jing）改为 qi。

## family 映射（再补）（2026-10-15，KB 05 §7.30）

`mapping fam; fam = (mapping)ob->query("family");`（先声明后赋值）和泥潭式的 `query("family", me)` 同样直接取下标：无门派的新人拜师（`attempt_apprentice`/`recognize_apprentice`）、NPC 的 `greeting`、房间的 `valid_leave`、`ask_me` 等报 `Value being indexed is zero`。9 处补上 `if (!mapp(fam)) fam = ([ ]);`（刚 `recruit_apprentice()` 之后的除外）。


## 技能按另一门武功的等级取招（2026-10-15，KB 06 §7.243）

这些技能文件是从别的武功复制改名来的，`query_action()` 仍用原武功的等级查招式表：只会本技能的人等级为 0，取不到招，每次出招都报错。改为读本技能自己的等级（`scripts/lpc_fix_action_level.py`）：`canhe-zhi`、`songyang-strike`、`sougu-yingzhua`、`test`。

## 空手使用兵器绝招（2026-10-15，KB 06 §7.246）

`perform` 指令允许直接点名招式（如 `perform stick.ban`），这些绝招读了 `me->query_temp("weapon")` 却从不检查，空手时 `weapon->name()` 报错（有的已先扣了内力）。在赋值后补 `if (!objectp(weapon)) return notify_fail("你必须手持兵器才能使用这一招。\n");`（`scripts/lpc_fix_perform_weapon.py`）：`daojian-guizhen/xue`、`daya-jian/badao`。

## 把经验、属性、内力当技能读（2026-10-15，KB 06 §7.247）

经验、属性、内力上限不是技能，xkx/ES 的 `query_skill()` 对它们只返回 0（风云的还会去载入同名技能文件而报错）。改为 `query("...")`（`scripts/lpc_fix_pool_as_skill.py`）：`shigu-bifa/dian`（`random(me->query_skill("combat_exp")) > target->query_skill("combat_exp")` 恒为 0 > 0，这一招永远不成功）；`/quest/wudang/song` 生成的任务怪物照抄玩家福缘（`set("kar", who->query_skill("kar"))`，怪物福缘一直为 0）。

## 技能名拼错（2026-10-15，KB 06 §7.249）

`query_skill()` 里的技能名拼错了，或用的是本库改名前的旧名；本库没有这个技能，调用永远得 0：门槛（`< N` 就拒绝）永远过不去，相关功夫或绝招学不了、用不了；内功互斥（`> N` 就拒绝）从不生效；公式里这一项一直是 0。经汉字名（提示文字或中文名词典）或纯拼写差异（`_`/`-`、少一个连字符、相邻字母颠倒）核对后，改为本库的技能名（`scripts/lpc_fix_skill_typo.py`）：`beimin-shengong`→`beiming-shengong`（`tiangang-zhengqi`、`wangran-xinfa`、`妄然心法`）；`choushui-zhang`→`chousui-zhang`（`chousui-zhang`）；`cuhixiao-jifa`→`chuixiao-jifa`（`xiaoao-jianghu`）；`hengshan-jianfa`→`hengshan-jian`（`/d/henshan/tianquan-hole`）；`lenyue-shengong`→`lengyue-shengong`（`lengyue-shengong`）；`matrial-cognize`→`martial-cognize`（`qiankun-danuoyi/yi`）；`qianzhu-wandu`→`qianzhu-wandushou`（`/kungfu/class/emei/zh`）；`yihua-jimu`→`yihua-jiemu`（`yihua-jiemu`）。

## 技能名拼错：技能文件里拼错自己的名字（2026-10-15，KB 06 §7.249）

技能自己的文件（或它的绝招目录）里，`query_skill()` 读的是差一个字母的自己的名字，永远得 0：“基本功夫要高过本技能”之类的限制从不生效，按等级取招、计算伤害的那一项一直是 0。改为本技能的名字（`scripts/lpc_fix_skill_typo.py` 的 self 判据）：`shicheng-liulang`→`shicheng-liulong`（`shicheng-liulong`）；`tiandao-shendong`→`tiandao-shengong`（`tiandao-shengong`）；`xuanyuan-arror`→`xuanyuan-arrow`（`xuanyuan-arrow`）。

## 地图数据库 mapdb 读到只有文件头的 map.o（2026-10-15，KB 06 §7.250）

本库的 `data/npc/map.o` 只有一行文件头：genmap 第一次载入时 `if (!restore()) save();`，地图还没建就存了档，值为 0 的变量不写进去。mapdb 的 `restore()` 读它成功，`map` 却成了 0，`query_room_info()`、`query_room_exits()`、`query_map()` 都对 0 取下标或把 0 交出去：临济庄「幽冥桩」每次都报错。mapdb（`/clone/obj/mapdb.lpc`）加一个 `restore()`：读档后 `map` 不是映射就重置为 `([])`；地图为空时 `query_random_room_path()` 返回 0。地图本身仍需巫师用 genmap 生成。


## 临济庄「幽冥桩」的两处笔误（2026-10-15，KB 06 §7.245、§7.250）

`linji-zhuang/youming`：`killer->querry(...)`、`me->querry(...)` 调用的是不存在的函数，永远得 0，恶人比值只按 PK 数算，改为 `query`；`visit_room()` 先拿 `range` 作判断、后从参数里取 `range`，判断时它还是 0，效果遇到没载入的房间就停，两行取值挪到前面。


## 柔云步法「柔云纵」有时报错（2026-10-15，KB 06 §7.251）

`rouyun-steps/zong` 随机把人送到三个房间之一：精、精力已经扣了，“乘云而去了”也说了，送不过去时人留在战斗里并报错。第三个是巫师的测试房 `/u/deaner/test1`，库里没有；改为 `/d/city/guangchang`（hy、jym 等库原本就用这个）。


## 秋林拾叶「随风而舞」成功时报错（2026-10-15，KB 06 §7.252）

`qiulin-shiye/wu` 把房间的出口映射当数组：`mapping *obb = query("exits", env)`，成功时 `me->move(obb[0])`，映射里没有键 0，移动到 0 报错（没有出口的房间则是对 0 取下标）。改为 yanhuangwuhun 一系的写法：从 `values(exits)` 里随机选一个出口。


## 存档读不出来：转码损坏（2026-10-15，KB 03 §4.4）

`/u/lonely/e2c_dict.o` 在转码时坏了：原档里孤立的 GBK 前导字节被 `iconv -c` 连同后面的引号一起丢掉，`restore_object()` 报 `Illegal mapping format`，读档的对象（玩家、留言板、信件、表情）从空白开始。按 raw/ 原档重新解码（孤立字节丢掉、引号保留），驱动核对全部能读回（`scripts/lpc_save_encoding.py --from-raw`、`scripts/lpc_save_restore_check.py`）。

## family 映射内联取下标（2026-10-15，KB 05 §7.30）

`ob->query("family")["master_name"]`、`me->query("family")["family_name"]`（泥潭式为 `query("family", ob)[...]`）直接对门派映射取下标：没有门派的人（新玩家、叛师者、大多数 NPC）在 NPC 的打招呼和问话、绝招的门派判断、房间的 `valid_leave` 里报 `Value being indexed is zero`，而不是得到拒绝。5 处（4 个文件）改为 dbase 路径查询 `query("family/master_name")`：有门派时值相同，没有时得 0；原有的判断照常生效（`scripts/lpc_fix_family_index.py`）。给映射赋值的写法未动。


## 刀剑归真「天下有血」没有第二件兵器时报错（2026-10-15，KB 06 §7.246）

`daojian-guizhen/xue` 直接读第二件兵器的 `skill_type`，手上只有一件兵器时报错；同目录的 `ben`、`jiu`、`tian` 都先拒绝。补上同样的“你没有同时装备刀剑”拒绝。


## 松风剑法「缠」每次报错（2026-10-15，KB 06 §7.246）

`songfeng-jian/chan` 在给 `weapon` 赋值之前就判断 `weapon->query_temp("noliving")`（本意是 `target`），每次使用都报错。改为 `target`。

## 移进不存在的巫师房间（2026-10-15，KB 06 §7.251）

用完的物品、要“离开”的 NPC、掷在空中的兵器被移进巫师的工作室（`/u/aln/`），本库没有这些房间。本库的 `move()` 用 `call_other(dest, "???")` 载入目的地，找不到文件就报 `call_other() couldn't find object`，后面的语句都不执行：药（人参，`clone/drug/cb_renshen`）吃下后药效已经生效，随后报错：`call_out("destroy", 31)` 没有排上，药一直留在身上，药效过去后可以再吃。1 个文件改为移进本库的虚空房间 `VOID_OB`（`/clone/misc/void`），与原作把它们“停放”在巫师房间的用意相同。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

40 个文件、47 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`）：`carry_object()` 得 0，接着的调用报 `Bad argument 1 to EFUN call_other()`，NPC 根本载入不了，该有它的房间里就少了这个人。多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/kungfu/class/taohua/obj/bupao`、`/kungfu/class/taohua/obj/yuxiao`、`/d/xingxiu/obj/tiegun`）。每处改为 `{ object carried_ob = carry_object(...); if (carried_ob) carried_ob->wear(); }`（`scripts/lpc_guard_carry_object.py`）：NPC 照常出现，只是不带这件东西；文件补回来（或是虚拟对象）照样会带上。载入检查：改动的文件改前能载入 1 个，改后 20 个（19 个原来载入不了），没有退步；其余 20 个另有原因（多为 `set_skill()` 了本库没有的武功）。

## 物品清单把名字的第一个字吃掉（2026-10-18，KB 07 §8.1）

`inventory`、房间的物品列表（`feature/move`）和部分 `look` 把同名物品合并计数，键是 `query("unit") + short()`，只有一件时按 `key[2..]` 去掉量词。量词是一个汉字，在原来的 GBK 里占 2 字节，`[2..]` 正好去掉量词；转成 UTF-8 以后一个汉字只占一个下标，这一刀把名字的第一个字也切掉了（「把长剑」只显示「剑」，带颜色的名字切掉的是转义序列开头）。改为 `[1..]`（`scripts/lpc_fix_unit_cut.py`）：`d/city2/look.lpc`、`quest/quest_jun/look.lpc`。

## 补回丢掉的基类宏（2026-10-18，KB 04 §6.13）

`inherit F_XXX;` 里的宏本库任何头文件都没有定义，报 `syntax error, unexpected L_IDENTIFIER, expecting L_STRING or '('`，整个对象载入不了；宏指向的基类文件本库其实有，别的库都把这个宏定义成同一个路径。在全局头文件 `include/globals.h` 里补上：`MEDAL` → `/inherit/armor/medal`（17 个文件）、`RING` → `/inherit/weapon/ring`（5 个文件）。（`scripts/lpc_restore_macros.py`）改后用 `lpcc` 逐个载入这些对象：22 个里 5 个通过，其余 17 个还有别的错误（`clone/medal/diamond_xunzhang.lpc`：Undefined variable 'TYPE_MEDAL'；`clone/medal/hero_xunzhang1.lpc`：Undefined variable 'TYPE_MEDAL'；`clone/medal/hero_xunzhang2.lpc`：Undefined variable 'TYPE_MEDAL'……）。


## 迷宫首领 NPC 重复继承 NPC（2026-10-18，KB 06 §7.240）

`d/maze/boss/npc/` 下这 8 个首领先 `inherit NPC;` 再 `inherit BOSS;`，而 `BOSS`（`/inherit/char/boss`）本身已经继承 `NPC`：全局变量 `busy`、`interrupt`、`perform_busy`、`override` 等一律 `Redeclaration of global variable`，后面还有 `nomask` 函数被重定义，NPC 载入不了。去掉多余的 `inherit NPC;`（文件里的 `::init()`、`::die()` 现在落到 `BOSS` 上，正是它们原来想调的）：`d/maze/boss/npc/0004/dragon.lpc`、`d/maze/boss/npc/0005/dragon.lpc`、`d/maze/boss/npc/0011/shujing.lpc`、`d/maze/boss/npc/0012/baihuaxianzi.lpc`、`d/maze/boss/npc/0013/leijiu.lpc`、`d/maze/boss/npc/0014/leishen.lpc`、`d/maze/boss/npc/0501/nielong.lpc`、`d/maze/boss/npc/0502/jinyinshe.lpc`。改后载入：8/8 通过。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 404 个对象设了本库没有文件的武功（170 个名字，最多的是 `magic-unarmed`、`magic-sword`、`magic-ice`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：30 个里 24 个通过，其余 6 个停在别的错误上（`clone/guard/baoer`：*No program in object '/clone/guard/baoer'!；`d/city/task1/hua`：*No program in object '/d/city/task1/hua'!……）。（`scripts/lpc_guard_set_skill.py`）

## 补回本库没有的基类文件（2026-10-18，KB 04 §6.15）

下面这些基类本库没有，继承它们的对象（房间、NPC、物品）整批载入不了（`inherit XXX;` 的宏没定义，或者 `inherit "/std/…";` 的文件不在）。同系的库里有同名文件，两库有大量逐字节相同的文件（亲缘关系），所以从那边原样拷来，缺的宏补进全局头文件 `include/globals.h`：`/adm/daemons/wqa_room`（宏 `WQA_ROOM`）←chidi，79 个对象继承它，抽样 8/8 载入；`/inherit/weapon/pike`（宏 `PIKE`）←chidi，20 个对象继承它，抽样 8/8 载入；`/inherit/char/bhnpc`（宏 `BHNPC`）←chidi，3 个对象继承它，抽样 3/3 载入；`/feature/ridding`（宏 `F_RIDDING`）←chidi，2 个对象继承它，抽样 2/2 载入；`/inherit/char/bh_npc`（宏 `BH_NPC`）←tianxiawuxue，2 个对象继承它，抽样 2/2 载入。每个基类补回后单独载入、再抽样载入使用它的对象，基类载不进来或者一个用户也载不进来的就撤掉（本库撤掉了它们，不再补）。（`scripts/lpc_restore_bases.py`）

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 66 处、40 个文件：`yunu-xinjing`→`yunv-xinjing`（9 处）、`yijin-jing`→`yijinjing`（8 处）、`piaoxu-zhang`→`piaoxue-zhang`（6 处）、`shaolin-shnfa`→`shaolin-shenfa`（5 处）、`jinyin-baiguzhao`→`jiuyin-baiguzhao`（4 处）、`yunu-xinfa`→`yunv-xinfa`（4 处）、`changquana`→`changquan`（4 处）、`qiankundanuoyi`→`qiankun-danuoyi`（3 处）等共 25 个名字。（`scripts/lpc_fix_skill_names.py`）

## 调用了父类没有的函数的对象（2026-10-19，KB 06 §7.259）

`::create();`、`::init();`、`return ::buy_object(who, item);` 这类调用写的是父类里有这个函数的版本；本库的父类没有，旧驱动把它当空操作（返回 0），现在的驱动在编译时就报 `Unable to find the inherited function`，整个对象载入不了。单独成句的调用删掉，`return ::f(...)` 改成 `return 0;`（void 函数里是 `return;`），与旧驱动的行为一致。共 6 处、4 个文件：`::do_discard()`（4 处）、`::do_read()`（1 处）、`::do_post()`（1 处）。只改了出错原因全是这一类的文件；还带着别的错误（多半是父类本身没了）的文件没动，等父类补回后再看。（`scripts/lpc_fix_dangling_super.py`）

## set_name 的 id 参数传成字符串（2026-10-19，KB 06 §7.260）

`set_name("海口大碗", "bowl");` 把物品的 id 写成了字符串，本库的 `set_name(string name, string *id)` 要的是数组，驱动在编译时报 `Bad type for argument 2 of set_name ( string * vs string )`，整个物件载入不了；旧驱动不检查参数类型，字符串里照样找得到这个词，物品能用 id 称呼。改成 `({ "bowl" })`，共 2 个文件：`/d/baituo/npc/obj/bowl.lpc`、`/d/baituo/obj/bowl.lpc`。（`scripts/lpc_fix_set_name_id.py`）

## 从 nitan6 移植 dbase 的“对象参数”约定和 simul_efun 兜底（2026-10-19，KB 05 §7.15）

本库的代码到处按 nitan 一系的约定写：`query("id", ob)`、`query_temp("fighting", me)`、`set("x", v, ob)`（第二个/末尾的参数是目标物件，等于 `ob->query("id")`），也到处用 `count_lt()`/`count_add()`、`time_period()`、`to_string()`、`good_bunch()` 这些全局函数。可是本库的 `feature/dbase.lpc`、`include/dbase.h` 还是旧签名 `query(string prop, int raw)`，simul_efun 里也没有这些函数：驱动在编译时报 `Bad type for argument 2 of query ( int vs object )`、`Undefined function query_temp/count_lt/time_period`，老村长、张无忌、拍卖/模块守护进程、降龙掌等一批招式都载入不了（1,425 个文件编译不过，其中 353 个靠这次移植解决）。照 nitan6 的做法移植：`dbase.h` 的原型和 `dbase.lpc` 的 `set/query/delete/set_temp/query_temp/delete_temp` 接受目标物件（`raw_or_ob`：整数是“原始值”标志，物件则转给它自己的 dbase）；`inherit/room/room.lpc`、`adm/daemons/examined.lpc`、`clone/user/user.lpc` 里覆盖这些函数的地方同步改签名；simul_efun 对象 `inherit F_TREEMAP` 并在 `adm/simul_efun/wizard.lpc` 里放不继承 F_DBASE 的对象用的兜底版本（同样带目标物件转发，招式 perform 文件就靠它），新增 `adm/simul_efun/ntefun.lpc`（`count()` 及 `count_*`、`time_period`、`to_string`、`range_random`、`base_dir`、`format_string`、`mapping_eqv`、`bunchp/good_bunch/bad_bunch`）。运行时探针（两个 NPC 互相 `query(…, 对方)`、`set(…, 7, 对方)`、非 dbase 对象裸调用 `query_temp(…, 对方)`）全部符合预期。同批里：移植后新能编译的文件里的 32 个未使用局部变量警告按规矩清掉；`d/zhongzhou/zhongzhoudu.lpc` 缺 `inherit ROOM;`（渡口房间），补上。

## 同一个函数原样贴了两遍（2026-10-19，KB 06 §7.264）

同一个文件里同一个函数被原样贴了两遍（除空白外逐字相同），驱动报 `Redeclaration of function`，整个物件载入不了。删掉第二份及以后的副本，共 1 处：`/kungfu/skill/jiuyin-hamagong.lpc` 的 `main_skill()`。（`scripts/lpc_fix_dup_functions.py`）

## 全局头文件丢了 4 个宏（2026-10-19，KB 04 §6.16）

`/include/globals.h` 里没有定义 `DYNAMIC_D`、`TYPE_MEDAL`、`GUARD_CMD`、`BUFF_STR`，用到它们的物件（名单里 6 个）编译时报 `Undefined variable`/`Undefined function`，整个物件载入不了（编译器在第一个未定义的名字上停下，后面的错误和警告都看不到）。同系的库在各自的头文件里都有这几行：照其中和本库共有文件最多的那个库，原样补到 `/include/globals.h` 最后一个 `#define` 之后，宏体里出现的路径在本库里都存在。补完后名单里有 3 个载入，其余还差别的东西。（`scripts/lpc_restore_defines.py`）

## 和包含文件同目录的头文件，改成引号形式（2026-10-19，KB 04 §6.17）

11 个文件用尖括号写 `#include <hedi.h>` 这类头文件（`12gong.h`、`errs_func.h`、`qizong.h`、`set_del_color.h`、`ultra.h` 等），头文件其实就放在它们自己的目录里。老驱动对尖括号名字也会先找包含文件所在目录，本驱动只找 include 路径，所以报 `Cannot #include ...`，整个物件载入不了。改成 `#include "hedi.h"`（引号形式相对包含文件解析，预加载、`lpcc` 和运行时编译都一样）。（`scripts/lpc_fix_local_include.py`）

## 删掉 exert_function(整数)（2026-10-19，KB 06 §7.266）

`/d/jerry/saveme.lpc`、`/u/jerry/npc/shengji.lpc`、`/u/rock/hlxy/zs.lpc` `create()` 里的 `exert_function(10);` 把整数传给了要字符串的直接调用（让 NPC 闲聊时自己运功），驱动报 `Bad type for argument 1 of exert_function ( string vs int )`，整个 NPC 载入不了。这是存档里的笔误，不知道作者想传哪个字符串，删掉这一句（只影响闲聊时的运功表现）。chidi 的同一个 NPC 早先就是这样处理的。

## die_reason 的参数个数（2026-10-19，KB 04 §6.10）

`/kungfu/condition/damo_luanqi.lpc`、`/kungfu/condition/damo_shangshen.lpc` 里的 `string die_reason()` 覆盖了基类的 `die_reason(string name)`，驱动报 `Number of arguments to 'die_reason' disagrees with previous definition`。补上 `varargs`，调用处不用改；改后与 HEAD 逐个物件对比载入，没有退步。

## 出口指向不存在的房间（2026-10-19，KB 06 §7.257）

下列房间的出口写的文件不存在，而对面恰好只有一个房间的出口指回本房间，所以按对面的房间改正（笔误、大小写、路径少了一级）：

- `/d/huanggon/qihedian.lpc` 的 `south` 出口：`/d/city2/zhengmen` → `/d/huanggon/tinglang3`

改后房间照常载入（与 HEAD 逐个对比，没有退步），出口现在指向存在的房间。

## 区域物件的零碎修正（2026-10-19，KB 06 §7.267–§7.271）

- `feature/dbase.lpc` 的 ZJ 出口提示在目的地不存在时不再中断 `set("exits/…")`（`catch` 住 `data->query("short")`）
- `data/dbased.o` 里 17 个玩家房屋出口的 `.c` 后缀去掉（显式后缀只认 `.c`，文件是 `.lpc`），6 个房屋入口房间（`d/city/jiaowai7` 等）可以载入

逐个物件与 HEAD 对比载入，没有退步。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 玩家打造兵器模板被 NPC 带上（2026-10-19，KB 06 §7.275）

`/d/npc/m_weapon/weapon/m_club.lpc`、`/d/npc/m_weapon/weapon/m_sword.lpc`、`/d/npc/m_weapon/weapon/m_sword2.lpc`、`/d/npc/m_weapon/weapon/m_sword3.lpc`、`/d/npc/m_weapon/weapon/sword.lpc`（共 5 个）的 `create()` 用 `this_player()` 读打造数据（`me->query("weapon/lv")` 等）。NPC 的 `weapon` 属性是兵器文件名（字符串），NPC 在别的 NPC 的命令环境里 `carry_object()` 这个模板时，`set_desc()` 里 `switch (w_lv)` 拿到的是那个字符串，驱动报 `Bad argument 1 to switch`，房间和 NPC 都载入不了（旧驱动里 switch 落到 default）。把 `if (me) {` 改成 `if (me && mapp(me->query("weapon"))) {`，玩家打造的流程不变。

## 玩家打造兵器模板没有打造者时（2026-10-19，KB 06 §7.275）

`/d/npc/m_weapon/weapon/m_staff.lpc`、`/d/npc/m_weapon/weapon/m_whip.lpc`（共 2 个）的 `create()` 开头 `me = this_player();` 之后无条件读 `me->query("weapon/name")` 等打造数据。房间刷新时没有人在场（`me` 为 0），或者 NPC 在别的 NPC 的命令环境里 `carry_object()` 这个模板（NPC 的 `weapon` 属性是文件名字符串），旧驱动里读出来是 0 或字符串，`switch` 照样落到 default；新驱动报 `Bad argument 1 to EFUN call_other()` / `Bad argument 1 to switch`，NPC 和它所在的房间载入不了（`--walk` 普查里一个玩家走进房间就触发）。在 `//读入数据` 之后加 `if (!me || !mapp(me->query("weapon"))) { setup(); return; }`：没有打造者就留一个没有名字的空模板，玩家打造的流程不变。

## 补回本库没有的基类文件，第二轮（2026-10-19，KB 04 §6.15、§6.18）

宏有定义、基类文件却不在档案里：继承它的对象载入时报 `Inherited file '…' does not exist!`，编译扫描看不到这一类（`scripts/lpc_missing_inherits.py` 能列出）。同系的库里有同一个文件，原样拷来（`scripts/lpc_restore_bases.py`）；基类和继承它的对象 include 而本库没有的头文件一起带来。每个基类补回后单独载入，再载入使用它的对象，载不进来、或一个用户也载不进来的撤掉了。

- `/inherit/item/tessera`←nt6nitan6win：25/25 个继承它的对象载入
- `/inherit/room/demonroom`←wdxtym：14/14 个继承它的对象载入
- `/inherit/gems/ring`（宏 `S_RING`）←haiyang2：11/11 个继承它的对象载入
- `/inherit/item/baoxiang`←nt6nitan6win：3/3 个继承它的对象载入
- `/inherit/armor/hairpin`（宏 `HAIRPIN`）←nt6nitan6win：2/2 个继承它的对象载入
- `/inherit/room/restroom_in`←nt6nitan6win：2/2 个继承它的对象载入
- `/feature/vendor_sale`（宏 `F_VENDOR_SALE`）←chidi：1/1 个继承它的对象载入
- `/feature/gems`（宏 `F_GEMS`）←haiyang2：1/1 个继承它的对象载入，同时带来头文件 `/feature/gems.h`
- `/inherit/armor/charm`（宏 `CHARM`）←nt6nitan6win：1/1 个继承它的对象载入
- `/inherit/medicine/pill`←nitan_ceshi：11/11 个继承它的对象载入
- `/inherit/char/npcsave`←chidi：1/1 个继承它的对象载入
- 戒指基类 `inherit/gems/ring.lpc` 的 `init_sockets(object me)` 同样在没有人在场时对 0 调 `query()`，开头加了 `if (!objectp(me)) me = this_object();`；发簪和护身符基类要的 `TYPE_HAIRPIN`、`TYPE_CHARM` 补进 `include/globals.h`（`scripts/lpc_restore_defines.py`）。`d/kaifeng/business.lpc` 继承的仓库基类 `inherit/room/warehouse.lpc`（nt6nitan6win）也试过，基类载得进来，可是这个房间要 `/adm/daemons/businessd`，本库没有，一个用户也载不进来，所以撤掉了。

逐个与 HEAD 对比载入，没有退步。

## 标准整理轮（2026-10-19，`scripts/toolkit_fix.sh`）

本库在新驱动下重扫，机械修复：9 个未使用的局部变量。修后与 HEAD 逐个物件对比载入，没有退步。另有 1 处浮点数赋值要手工改（`lpc_fix_float_hooks.py` 列出）。

## 手工收尾（2026-10-19，KB 04 §6.10）

- `kungfu/skill/xianglong-zhang.lpc`：`int power_point(object me)` 返回 0.8 / 1.0，新驱动编译时把小数截掉；改成 `float`（全库没有调用 `power_point()` 的地方，`scripts/lpc_fix_float_hooks.py`）。

逐个与 HEAD 对比载入，没有退步。

## 补回丢失的标点（2026-10-19，KB 03 §4.6）

转换时丢掉的分号、逗号、引号或文件末尾的 `}`，共 2 个文件，修前 HEAD 载入失败。别的库里同路径的完好副本只比这里少几个标点，按它补回（括号里是那个库）：`/quest/murong/qlist3.lpc`（bixiecanyang）。文件末尾少了 `}`（最后一个或两个字节丢了），补上：`/u/jerry/obj/huwan.lpc`。修后与 HEAD 逐个对比载入：这 2 个物件全部载入，没有退步（`scripts/lpc_restore_from_twin.py`、`lpc_fix_eaten_quote.py --comma`、`lpc_fix_eof_braces.py`）。

## 旧驱动的类型宽松：缺省参数、无类型形参、数组初始化、`class` 变量（2026-10-19，KB 04 §6.19、§6.20）

原来的 MudOS 把调用少传的参数补 0、把没写类型的形参当 `mixed`、不检查变量的声明类型与初始值，也允许变量叫 `class`；这个驱动在编译时全部拒绝，整个物件载入失败。修了 5 个文件：`/clone/misc/pet.lpc`、`/kungfu/class/generate/girl.lpc`、`/u/lonely/banghui/npc/shi1.lpc`、`/u/rock/char.lpc`、`/u/rock/obj/char.lpc`（`scripts/lpc_round_files.py` 的修复轮：调用处补写 `0`、无类型形参补 `mixed`、`string X = ({...})` 补星号、void 函数的返回值，以及 `class` 变量改名 `pick_class`）。逐个文件在 HEAD 和改后载入对比：这些文件里 4 个原来载入失败、现在载入，没有退步。

## 从 `work/` 里删掉 tar 的 `PaxHeader/` 记录（2026-10-19，KB 02 §2.2）

压缩包的制作者把 tar 的 pax 扩展头记录（`49 path = ...`、`20 ctime = ...`，每个不超过 262 字节）当成文件打进了包里，放在 `PaxHeader/` 目录（有的嵌套两层）。转换时 `.c` 结尾的被改名成 `.lpc`，在扫描里成了编译不过的“物件”。这些是元数据，不是 mudlib 内容：1 个文件从 `work/` 删除（`raw/` 里仍然有）。

## `x == "a" || "b"`：后面的字符串常量永远为真（2026-10-19，KB 06 §7.281）

`if (arg == "yuyou" || "yu you")` 里的 `"yu you"` 是非空字符串，永远为真，整个条件对任何 `arg` 都成立；作者要的是每个字符串都和变量比较。具体是：吃任何东西（`eat` 后面不管写什么）都会吃掉紫草。在每个字符串前补上变量和运算符（`scripts/lpc_fix_literal_or.py`；`forrest2.lpc` 是 `dir == "north" && "south"`，手工改成 `(dir == "north" || dir == "south") && ...`）：`/clone/medicine/zicao.lpc`（1 处）。

## `x != "a" || x != "b"` 和 `x == "a" && x == "b"`：同一个值的比较链永远成立/永远不成立（2026-10-20，KB 06 §7.282）

`if (arg != "wan" || arg != "丸") return notify_fail(...)` 对任何 `arg` 都为真，`dir == "south" && dir == "north"` 永远为假：条件下面的守卫要么永远拦、要么永远不拦。作者要的是“既不是 A 也不是 B”（`&&`）或“是 A 或 B”（`||`）。`!=` 链的 `||` 改成 `&&`（仅当条件下面是 `return` 的拒绝/守卫），`==` 链的 `&&` 改成 `||`（`scripts/lpc_fix_cmp_chain.py`）。具体是：`cross pubu`（穿瀑布）永远回答“你要往哪儿穿？”，瀑布后面的密室进不去。改动：`/adm/daemons/ward.lpc`（1 处）、`/d/tiezhang/hhyuan-3.lpc`（1 处）。

## `member_array('/', str)` 改为 `strsrch(str, "/")`：字符字面量的 member_array 按字节搜索（2026-10-20，KB 06 §7.283）

`member_array('/', str)` 里的 `'/'` 是整数，驱动按 UTF-8 **字节**搜索，返回字节偏移（带第三个参数时起点也是字节）；最新的 FluffOS（923cdbc0）在字符串里有非 ASCII 文字时，对每个调用点警告一次（`Warning: member_array(int, string) searches BYTES`）。而 `str[0..idx-1]` 按字符切，中文字符串会在错误的位置截断。改为 `strsrch(str, "/")`（找不到同样返回 -1，按字符计数；`scripts/lpc_fix_member_array_char.py`，JSON 编码器等少数几处手改）。改动：`/adm/daemons/vrm_server.lpc`（1 处）、`/adm/daemons/vrm_server1.lpc`（1 处）、`/adm/daemons/vrm_server2.lpc`（1 处）、`/cmds/arch/sameip.lpc`（1 处）、`/d/zhuanshi/ajszhuang/vrm_server.lpc`（1 处）。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 13 处）。改动：`/adm/daemons/competed.lpc`（2 处）、`/adm/daemons/xinruid.lpc`（2 处）、`/clone/game/mj.lpc`（3 处）、`/clone/game/mjlady3.lpc`（3 处）、`/d/city/npc/xiayuan.lpc`（1 处）、`/d/llzhuang/lou9.lpc`（1 处）、`/quest/shenshu/npc/man.lpc`（1 处）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/single/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 目录读出后的后缀截取宽度（2026-10-20，KB 06 §7.296）

`.c` 改名成 `.lpc` 之后，`get_dir("*.lpc")` 读出的文件名还按两个字符截取（`$1[0..<3]`）：`baguadao.lpc` 变成 `baguadao.l`，用它拼出的路径加载不到对象（故事、战场、事件、帮助、自造物品数据、召唤列表等）。改成 `[0..<5]`（`scripts/lpc_fix_getdir_strip.py`）。改动：`/adm/daemons/battlefieldd.lpc`（1 处）、`/adm/daemons/storyd.lpc`（1 处）、`/adm/single/importer.lpc`（1 处）。

## `get_config(__MUD_PORT__)` 经旧版 `runtime_config.h` 得到字符串（2026-10-20，KB 06 §7.302）

本库的 `include/runtime_config.h` 是老 MudOS 的编号（整数设置从 15 起，本驱动从 256 起），`get_config(__MUD_PORT__)` 读到的是另一项设置（字符串），`(int)` 又只是编译期标注，于是 `socket_bind(fd, LOCAL_PORT())` 报 `Bad argument 2 to socket_bind()`，版本守护进程 `port = get_config(__MUD_PORT__) + VERSION_PORT` 是字符串相加。头文件自己的注释写明 `get_config(__MUD_PORT__) == __PORT__`，所以代码里的这个调用（连同外面的 `(int)` / `to_int()`）改成了驱动的预定义 `__PORT__`（`scripts/lpc_fix_mud_port.py`）。改动：`/adm/daemons/versiond.lpc`（1 处）、`/include/getconfig.h`（1 处）。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库有 2 个 NPC 文件写成 `set("chat_msg", ({ }))`（或 `chat_msg_combat`）并带正的 `chat_chance`（例如 `/d/boss/fo.lpc`、`/maze/sand_dragon/npc/sand_dragon.lpc`），每次心跳有 `chat_chance`% 的概率 `random(0)` 为 0、`msg[0]` 报 `Array index out of bounds`（驱动捕获，心跳继续，但每次一条运行时错误），这个 NPC 在内存里就一直发生。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/clone/guard/baoer.lpc`、`/clone/guard/long2.lpc`、`/d/migong/migong/obj/npc1.lpc`、`/d/migong/migong/obj/npc2.lpc`、`/d/migong/migong/obj/npct.lpc`、`/d/migong/obj/npc1.lpc`（等共 13 个文件）。

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 2 个存档共 4 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/data/bunchd.o`（2 处）、`/data/dbased.o`（2 处）（共 2 个存档）。

## 帮会税 `/cmds/adm/ctom.lpc`：档案里没有帮会地盘模块（2026-10-21，KB 06 §7.344）

`/d/jerry/npc/xiaye.lpc`、`/d/jerry/wei.lpc` 在收钱的 `accept_object()` / 兑换函数里调用 `"/cmds/adm/ctom.lpc"->save_money(..)`（把一半钱记给占着地盘的帮会）。本库没有 `ctom`，也没有 `/clone/misc/area`、`lingpai` 这套帮会地盘模块，玩家付住店钱或兑换时在 `return 1` 之前抛错（客栈老板那一支连 `rent_paid` 都有时来不及设）。调用前加 `file_size("/cmds/adm/ctom.lpc") > 0` 的判断（KB 06 §7.308 的写法），模块以后补上就自然生效。

## 卫国任务的敌兵 `die()`：杀手那一行丢了（2026-10-21，KB 06 §7.348）

日本兵、金兵、蒙古兵、西夏兵的 `die()` 开头 `ob = this_object();` 之后直接 `me->add("combat_exp", ..)`，`me` 没赋值；其他库的同一批文件是 `me = query_temp("last_damage_from");`，补回。改动：`/quest/weiguo/japan/japan1.lpc`、`/quest/weiguo/japan/japan3.lpc`、`/quest/weiguo/jinbing/jin1.lpc`、`/quest/weiguo/jinbing/jin3.lpc`、`/quest/weiguo/menggu/mengu1.lpc`、`/quest/weiguo/menggu/mengu3.lpc`、`/quest/weiguo/xixiabing/xixia1.lpc`、`/quest/weiguo/xixiabing/xixia3.lpc`。

## 干将 `do_finish()`：数据不一致分支里的 `moye` 没赋值（2026-10-21，KB 06 §7.348）

`if (objectp(present("mo ye", environment(this_object())))) moye->delete_temp("item");` 把查到的莫邪丢掉了，`moye` 一直是 0：改成 `objectp(moye = present(..))`。改动：`/adm/npc/ganjiang.lpc`。

## 拼错的 `call_out()` / `input_to()` 目标（KB 06 §7.349，2026-10-21）

计时器或输入提示给驱动的函数名和文件里定义的差一个字母；驱动对不存在的函数静默不理，所以对应的计时从来没有触发过。调用和配套的 `remove_call_out()` 改成已定义的拼法：`ruanweijia` / `yuxiao`：`return_to_zhang` → `return_to_huang`（携带者在战斗时的重试从不发生，宝物一直留在玩家手里）；张无忌：`destrory` → `destroy`。改动：`/clone/lonely/ruanweijia.lpc`、`/clone/lonely/yuxiao.lpc`、`/kungfu/class/mingjiao/zhangwuji.lpc`。

## 守卫 `clone/guard/baoer.lpc`：`do_send()` 里丢了收尾引号，整个文件从来没编译过（2026-10-21，KB 03 §4.6 第五轮、KB 06 §7.349）

`new_id=ob->query("id")+"'s bao er;` 少了字符串结尾的引号：字符串一直读到下一行的引号，后面的汉字全成了 `Illegal character 0xe5`（几千行错误，批量验证器里的表现是“没有答案”）。补成 `"'s bao er";`。文件第一次能编译后带出 11 个 `Unused local variable` 警告（`host_id`、`i`、`obj`、`shape`、`emotes`、`inv`、`msg`、`same_place`、`couple_id`、`couple_name`、`couple`），按 KB 04 §6.10 删掉。wxddym 的 `feature/attribute.lpc` 里 `query_per(string arg)` 要一个参数，`baoer` 里的 `query_per()` 改成 `query_per(0)`（同库的 `clone/misc/pet.lpc` 已经这样写）。文件里的 `do_heji` / `do_lian` / `do_order` / `do_title` / `do_ticks` / `do_sha` / `do_shape` / `do_hulian` / `do_quit` 等处理函数都有定义（静态扫描因为引号没闭合把它们当成字符串里的文字，补引号后运行时 `function_exists()` 全部证实存在），所以这个文件的 `add_action` 不属于死登记，没有动。改动：`/clone/guard/baoer.lpc`。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 80 条注册（59 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/adm/npc/buddha.lpc`（`do_zhuanshide`）、`/adm/npc/referee.lpc`（`do_halt`）、`/clone/drug/guiyuan.lpc`（`do_pour`）、`/clone/drug/huiyang-san.lpc`（`do_pour`）、`/clone/drug/shedan.lpc`（`do_pour`）、`/clone/drug/yangxin.lpc`（`do_pour`）、`/clone/drug/yulu-wan.lpc`（`do_pour`）、`/clone/shimne.lpc`（`do_level_up`、`do_up_skills`、`do_up_tianfu`）、`/clone/巫师.lpc`（`detect`、`int`、`letdie`、`quanjia`）、`/d/beijing/hg_w.lpc`（`do_body`） 等共 59 个文件。最多的函数名：`do_send` 15 处、`do_value` 9 处、`do_buy` 7 处、`do_list` 7 处、`do_pour` 5 处。

## 对象路径里的 `..`：`new(__DIR__ "../obj/x")` 报 `Read access denied`（2026-10-22，KB 06 §7.351）

`__DIR__` 是当前文件所在目录（带结尾斜杠），`__DIR__ "../obj/x"` 就是 `/d/zhiye/npc/../obj/x`；驱动的 `legal_path()` 不接受带 `..` 的路径，`new()` / `load_object()` 直接抛 `*Read access denied.`（实测，`find_object()` 对它答 0）。走库自己的 `carry_object()` / 房间 `objects` 表的路径，库的基类会先规范化，能用；直接把路径交给 `new()` / `clone_object()` / `load_object()` / `move()` 的不行，调用到那一步才报错。改成规范化后的绝对路径（`scripts/lpc_fix_dotdot_dir.py --direct`）：`/d/wudang/npc/xiaocui.lpc`（`__DIR__ "../obj/nuerxiang"` → `"/d/wudang/obj/nuerxiang"`）。

## 缺失物品的 `new()` / `carry_object()` 调用链加了保护（2026-10-22，KB 06 §7.73 补充）

`new(路径)->move(...);` / `carry_object(宏("x"))->wear();` 这类语句，路径指向的文件在这个压缩包里没有：`new()` 返回 0，`->move()` 在 0 上报 `Bad argument 1 to EFUN call_other()`。在 `create()` 里这个对象永远加载不了，在 `reset()` 里第一个缺失物品之后的刷新每次 reset 都被跳过。9 个文件里 14 处（`new`）改成 `{ object new_ob = new(路径); if (new_ob) new_ob->move(...); }`（`scripts/lpc_guard_carry_object.py --new`：路径按这个文件自己看到的宏解析，宏名冲突、虚拟对象路径一律跳过）。 对这 9 个改动文件做加载检查（HEAD 与工作区对比）：HEAD 能加载 9 个，现在 9 个（新增可加载 0 个，回归 0 个）。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/natured.lpc` ← aoxiangtianji：`room_event_fun()`（2 处调用）、`outdoor_room_event()`（2 处调用）；`/adm/daemons/chinesed.lpc` ← fengyun434：`check_control()`（2 处调用）、`check_length()`（11 处调用）、`check_return()`（2 处调用）、`check_space()`（2 处调用）；`/adm/daemons/chinesed.lpc` ← aoxiangtianji：`chinese_period()`（19 处调用）；`/adm/daemons/chinesed.lpc` ← hhsj：`find_skill()`（2 处调用）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 4 个函数没有补（item_desc 2, other 2）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/d/yihua/lianhuachi1.lpc`:`look_CAI`、`/d/yihua/lianhuachi2.lpc`:`look_CAI`、`/quest/shenshu/npc/action.lpc`:`exert_function`、`/quest/shenshu/npc/action.lpc`:`perform_action`。

## 读不到的留言板：`"/clone/board/x"->foo();` 在 `create()` 里报错（2026-10-22，KB 06 §7.357）

xkx 系的房间在 `setup()` 之后写 `"/clone/board/gaibang_r"->foo();` 来加载留言板（`foo()` 本来就没有定义，只为了触发加载）。这个库没有这个文件，`call_other()` 报 `*call_other() couldn't find object '/clone/board/gaibang_r'`，对象留在内存里、`load_object()` 却抛错：玩家第一次走进房间就看到错误，写在 `create()` 中间的还会切掉后半段。`scripts/lpc_fix_missing_foo.py` 把 1 条单独成行的语句（`/clone/board/cxwxm_b.lpc`；`/d/cxwxm/dating.lpc`）注释掉并写明原因（别的房间里同样的语句本来就是作者自己注释掉的）。证明和 45 个库的整体加载检查见 KB 06 §7.357。

## 不带前导斜杠的物品路径：缺失物品的 `new()` / `carry_object()` 调用链加了保护（2026-10-22，KB 06 §7.73 补充）

`carry_object("d/city/obj/jiasha")->wear();` 这类路径不带前导斜杠的写法在这个驱动里按根目录解析（`new("d/city/obj/changjian")` 能加载 `/d/city/obj/changjian`），所以和带斜杠的一样：文件不在压缩包里时 `new()` 返回 0，`->wear()` 在 0 上报 `Bad argument 1 to EFUN call_other()`，整个 NPC 加载不了。此前的保护工具把这种写法当作「相对当前目录，没法判断」跳过了。2 个文件里 2 处（`d/wudujiao/npc/obj/jiandao`）改成带保护的块（`scripts/lpc_guard_carry_object.py`）。 对这 2 个改动文件做加载检查（HEAD 与工作区对比）：HEAD 能加载 0 个，现在 2 个（新增可加载 2 个，回归 0 个）。

## `log/` 下的日志子目录没有人建：写日志的 `write_file()` / `log_file()` 报错（2026-10-22，KB 06 §7.358）

这个库的代码往 `log/` 的 6 个子目录写日志：`log/cmds/file`（`clone/巫师.lpc`）、`log/job`（`kungfu/class/quanzhen/beidou.h`）、`log/mission`（`d/city/task2/renzhi.lpc`）等。压缩包、`git clone` 和站点包里都没有这些目录（本地启动没有写过它们，`gen_keep_dirs.py` 没记），`write_file()` 对不存在的目录抛 `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"`，调用它的函数在写日志那一行中断，后面的奖励、标志、步骤都没有执行。本库的 `log_file()` 是 `write_file(LOG_DIR + file, text)`，目录不存在就抛同样的错误（实测）。把 `log/cmds/file`、`log/job`、`log/mission`、`log/riddle`、`log/super`、`log/user` 记进 `scripts/wasm_keep_dirs.txt`（`scripts/lpc_keep_log_dirs.py`；站点和 pristine 树按它建空目录）。证明（`scripts/lpcc_eval.py`，在 `/adm/daemons` 这类目录下的求值对象里写 `/log/zzdirprobe/...`，新进程）见 KB 06 §7.358 的实测表。

## `(: 函数名 :)` 指针指向本库没有的函数：只含这个指针的行加了注释（2026-10-22，KB 06 §7.355 补充）

`inquiry` / `item_desc` / `chat_msg*` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：用到时（`ask`、`look`、NPC 闲聊）驱动抛 `*Undefined lfun pointer called: 函数名`，这一拍心跳的后半段被跳过。这些函数没有可以补回的来源（别的库同一路径的文件里没有，或者它还要用本库没有的东西），所以 2 个文件里 2 行只含这个指针的行（`"CAI": (: look_CAI :),`）加了注释，原文保留并写明原因，这一项当作没有这个话题 / 物品 / 闲聊条目（`scripts/lpc_fix_dangling_lfun.py`；`#include` 的文件在库里缺失的对象、指针不在整行上的写法没动）。 前提（`function_exists()`）和加载检查（HEAD 与工作区对比，本库改动的 `.lpc` 文件）的结果见 KB 06 §7.355：没有一个回归。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 23 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）；各派掌门的辈分判断（`name[0..1] == "澄"`）永远不成立；NPC 的称呼和提示里取到两个字而不是一个字。

本库 23 处（18 个文件）：拼名字的赋值 15 处、与汉字常量比较 7 处、`to_chinese()[..]` 1 处。例：`name[2..3]` → `name[1..1]`（`/d/biwu/da-mo.lpc:152`）；`name[0..1]` → `name[0..0]`（`/kungfu/class/emei/tobebonze.h:40`）；`chk[0..1] == "你"` → `chk[0..0] == "你"`（`/adm/npc/ganjiang.lpc:537`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：18 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 18 处（9 个文件）：`if ((strlen(name) < 4) || (strlen(name) > 12)) {`（`/adm/npc/luban.lpc:1735`）；`if( (strlen(name) < 8) || (strlen(name) > 20 ) ) {`（`/clone/guard/baoer.lpc:1769`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 10 个文件；`channeld` 同盟 / 门派标题 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 血条 / 表情标题按字节算显示宽度（2026-10-23，KB 06 §7.365）

老档把汉字当两字节：`bar_string[0..(val * N / max) * 2 - 1]` 把「格数」换成字节下标，半格血条在本驱动（按字符算区间）上会整条画满；巫师表情 `edemote` 的 `repeat_string("─", 13 - (strlen(emotion) / 2))` 也会少减汉字宽度。`scripts/lpc_fix_display_pad.py`：去掉 CJK 血条 / 空白条上的 `* 2`（`jings`/`qis` 赋值和 `blank_string3[0..(23-a)]` 的 23→11 一并改），表情标题去掉 `/ 2`；ASCII 空格的 `none_string` / `empty_string` 仍保留 `* 2`（一格两个空格）。本库 21 处（3 个文件）。证明（`lpcc_eval.py` hhsj）：`tribar_graph(6,9,12)` 在 HEAD 画出整条 12 个■，改后为 6 个■+3 个□；麻将 `strlen(tempB)/2` 是两字符牌码，未改。


## 中文名 / 验证码仍按 GBK 取「两字节一字」（2026-10-23，KB 06 §7.373）

`pname = pname[(random(sizeof(pname)) & 0xFFFE)..<1]; pname = pname[0..1];` 在按字符计下标时会取出两个汉字。`scripts/lpc_fix_pname_slice.py` 去掉掩码并把收尾改成 `[0..0]`（`pname`/`pname2`/`sec_name`/`str`/`str1`）。本库 6 处。证明：nt1 生成名长度 2–4；HEAD 常见 3–5。



## yuanwai 孤儿 call_out announce_success（2026-10-27，KB 06 §7.349 Also）

`d/changan/npc/yuanwai.lpc`（及 aoxiangtianji 的 `d/city` 副本）在 `check_daughter` 里 `call_out("announce_success", …)`，但本文件从未定义该函数；同系也无实现。到点会 *Undefined function*。`cry_daughter` 已完成认亲与赠书，删除这对 `remove_call_out`/`call_out`。证明：扫描 HIT call_out→announce_success 且无定义；改后残渣 0。

## 深度功能测试（2026-10-27，§6.25 zhongling tell_object 引号错位）

`d/wanjiegu/npc/zhongling`（及同路径副本）的 `tell_object("who, 钟灵脱下一双绣花鞋。\n")` 把对象参数写进了字符串；改为 `tell_object(who, "…")`。证明：原文错位；改后加载，语料残渣 0。

## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## securityd 的存档 read 表丢了：`Domain` 身份读 `/d/` 下的文件回 0，1 处（2026-11-02，KB 06 §7.374）

老驱动时代管理员把 `securityd.lpc` 的 read 规则存进了 `data/static/securityd.o`，档案里没有这个存档：凡不是 wizard / room / NPC / item 的对象（euid 是 `Domain`，来自 `/d`、`/obj`、`/clone` 的 `creator_file()`）现在什么都读不到——`read_file()` 直接回 0（读被拒绝不报错，只是回 0）。红楼梦 / 西游记的书章（`d/obj/books-nonskill/hmeng*.lpc` 的 `start_more(read_file(..))`）空白，诗社连加载都过不去，迷宫房间拿不到地图。本库 1 处（1 个文件）：`adm/daemons/securityd.lpc`。`scripts/lpc_fix_read_trust.py` 在 `valid_read()` 的 `if (!euid) return 0;` 之前加一条带标记的规则：`Domain` 对象可以读 `/d/` 下的文件，每个对象可以读自己旁边的文件（`__DIR__ "maze.map"`）；`/data`、`/adm`、`/log`、`/u` 照旧。证明：求值对象放在 `/d/` 下的目录（euid `Domain`），改前 `read_file` 回 0，改后回文件首行；HEAD / 工作树加载对比 0 退步。

## 深度功能测试（2026-11-09，NECKLACE 薄别名 §6.15/§6.16）

多项项链继承未定义的 `NECKLACE`；颈部本体在 `/inherit/armor/neck`。薄别名 `necklace.lpc` 并补宏。证明：6/6 PASS。

## 深度功能测试（2026-11-09，WAREHOUSE 收养 §6.15）

`d/kaifeng/business` 继承缺失的 `/inherit/room/warehouse`。从 nt6 收养 `warehouse.lpc` 与 `price.h`。证明：warehouse PASS；business 续缺 `businessd` 另案。

## 深度功能测试（2026-11-09，INLAID 收养 §6.15/§6.16）

`clone/enchase/*` 共 80 个镶嵌物 `inherit INLAID;`，宏与 `/inherit/item/inlaid` 均缺失（本库已有更完整的 `TESSERA`/`tessera.lpc`，但宝石/符文/骷髅仍走 `is_inlaid()` 路径）。从 yhwhckdm 收养 `inlaid.lpc`，并在 `globals.h`/`globals1.h` 补 `#define INLAID "/inherit/item/inlaid"`。证明：`lpc_listcheck` 81/81 PASS（含本体），HEAD 0 → 树 81 newly loading，0 regress。


## 深度功能测试（2026-11-09，new/bow 薄别名 §6.15）

`clone/weapon/new/{pangu,tianshen}-gong` 继承同目录缺失的 `bow`；本体在 `/clone/weapon/bow`。薄别名。证明：HEAD 1 PASS / 3 FAIL → 树 4 PASS。


## 深度功能测试（2026-11-09，npcskill 薄别名 §6.15）

questguai 继承缺失的 npcskill 路径；同库另有可用本体。薄别名：/quest2/npcskill → /quest/npcskill。证明：别名路径 HEAD FAIL → 树 PASS（questguai 本身仍可能缺 name.h，另案）。

## §7.61 `message()` exclude 默认 0（2026-11-10）

根包装 `efun::message(..., exclude)` 在三参呼叫时把 `exclude` 默认成整数 0，驱动拒收。改为 `exclude || ({})`（KB 06 §7.61）。

## toptend 缺目录：enter_world 写排行榜抛错（2026-11-10，KB 05 §7.11）

`adm/daemons/toptend.lpc` 的 `topten_save` 对 `/data/topten` 或 `/topten` 做 overwrite `write_file`，目录 gitignore 未入档；新人 `enter_world` 触发时抛 *Wrong permissions … No such file or directory*，master 刷「臭虫」WARNING。`scripts/lpc_fix_topten_dir.py`：补 `create()`（`seteuid(ROOT_UID); mkdir(...)`）+ `assure_file(f_name)`，并写入 `wasm_keep_dirs`。xfbhh 抽检：无 keep 目录冷启动后登录写出 rich/exp/…，无 debug.log。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug（归档端口 40189，临时测试端口 49519）。`scripts/mudclient.py` 走指尖协议握手（`123456789abcd` → `id║密码║x║email` → `男性║1║测试` → 世外桃源），执行 `look`/`score`/`quit`，驱动 stdout 与 `debug.log` 均 0 错误/警告。本轮无新编程缺陷。

## `adm/daemons/toptend.lpc` 空榜单与 `sscanf` 崩溃修复（2026-11-15，KB 06 §7.385）

- 通过 `scripts/lpc_fix_topten_guard.py --apply` 将 `topten_query`/`topten_del`/`topten_add` 内的 `file_size(...) == -1` 改为 `<= 0`，补充 `- ({ "" })` 与 `topten_del` 后 `stringp()` / `!sizeof(astr)` 空表保护（空表复用原建榜语句）。已验证 `lpcc_eval.py` `load_object("/adm/daemons/toptend")` 编译加载通过，且实测 0 字节榜单对照修复有效。

## `sefun::cat()` 缺文件与目录保护修复（2026-11-15，KB 06 §7.388）

- `adm/simul_efun/file.lpc` 中的 `cat()` 未对其 `read_file()` 返回值判空（存在前置 `seteuid()`、`file_size()` 上限、`SECURITY_D->valid_read()` 或局部变量赋值，因而绕过了早期的裸体正则），缺失文件、目录或不可读时返回 `0` 并送入 `write()` / `receive()`；已通过 `scripts/lpc_fix_cat_unchecked.py --apply` 补全 `|| ""` 保护。
- 验证：`lpcc_eval.py` 缺失文件/目录 `cat()` 探针加载通过（`ZZT e1=0 e2=0`，无非字符串送入 `receive_message()`），`scripts/lpc_fix_cat_unchecked.py` 幂等复扫剩余 0。

## `clone/npc/warcraft.h` `efun::set` 与状态显示修复（2026-11-19，KB 06 §7.392）

- 修复 `clone/npc/warcraft.h` 中 `do_shape()` 的无副作用三元表达式（`actions == "follow" ? "仅跟随" : "保护";` 补全赋值 `actions = (...)`）及 `set()`/`add()` 中不存在的 `efun::set()` 调用（改为 `::set(idx, para, ob)` 与 `::set(prop, old + data)`；注：`warcraft.lpc` 另有前置缺失 `full_self`/`add_skill` 编译错误未在本轮扩展范围）。
- 验证：`play_boot.sh` + `play_stop.sh`（端口 `40189`）启动与停止正常；`scripts/lint.py` 零告警。

## `family` 映射未判空索引修复（2026-11-19，KB 05 §7.30）

- 通过 `scripts/lpc_fix_family_guard.py --apply` 为 `9` 个 `.h`（`/d/mingjiao/npc/menzhu.h`、`/d/mingjiao/npc/tangzhu.h`、`/d/mingjiao/npc/zhangqishi.h`、`/kungfu/class/mingjiao/fawang.h`、`/kungfu/class/mingjiao/shizhe.h`、`/kungfu/class/shaolin/cheng.h`、`/kungfu/class/shaolin/dao.h`、`/kungfu/class/shaolin/hui.h`、`/kungfu/class/shaolin/qing.h`） 中未判空直接索引 `["family_name"]`/`["generation"]` 的 `query("family")` 局部变量补充 `if (!mapp(...)) ... = ([ ]);` 防护，避免无门派玩家触发 `*Value being indexed is zero.`。
- 验证：全语料相关含头文件 `.lpc` 宿主与修改后 `.lpc` 共 `1,247` 目标经 `lpcc` 差分编译全部通过（`regressions=0`）；代表实测 `hy2002` `kunlun-zhang->valid_learn`、`bixiecanyang` `cheng.h`、`bxsj` `pfm_control.h` 均由 `--head` `*Value being indexed is zero.` 转为 `err=0`；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。

## `call_out` / `input_to` / `add_action` 缺失回调与房间语法修复（2026-11-19，KB 06 §7.349）

- `/kungfu/skill/bluesea-force/perform/hai.lpc` 将 `call_out("hai_end", ...)` 对应的误抄函数名 `void bian_end` 改为 `void hai_end`（修复 `no_exert` 状态与恢复提示永不提前触发）。
- 验证：全批 `32` 馆 / `34` 文件 `lpcc` 差分编译全部通过（`ok=34, regressions=0`）；代表 `lpcc_eval.py` 实测 `nitan6` `hai_end`（`no_exert` `30->0`）、`hxxtjqb` `remove_broken_weapon`（`w_after=0`）、`cctx` `neishi`（`*No program -> loaded` + `do_circle`）、`dtxyzjb` `qnbank1`（`*No program -> loaded` + `do_deposit`）；`lpc_format_changed.py`、`scripts/lint.py --files` 与 `10/10` 实库 `play_boot.sh`+`play_stop.sh` 均通过。
## `->query*()` 拼写错误修复（2026-11-19，KB 06 §7.397）

- 全语料排查无定义函数调用（`call_other` 静默返回 `0`），修正 `/kungfu/class/tangmen/tangfei.lpc`、`/kungfu/skill/beidou-zhenfa.lpc`、`/d/emei/obj/tianxiang-gao.lpc`、`/adm/fubend.lpc` 等共 `7` 个文件 中的 `->qurey`/`->qeury`/`->quert`/`->queyr`/`->quety_temp`/`->querk_skill`/`->quert_respect`/`->query_tmp`/`->quary`/`->queryr`/`->quer` 等拼写错误为标准方法名，消除功能失效或条件误放行问题（保留原文件行尾）。
- 验证：全批 `698` 文件（`691/698` 编译通过、`7` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`dtxywzxzb` 非蜀山 `valid_learn` 由 `1` 转为 `0`，`fqyy2` `qurey=0 -> query=50`）；`scripts/lint.py`（新增 `query-method-typo`，共 `69` 条规则）全库与 `--fast` 零错误零告警；`10` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/kungfu/skill/lingshe-zhangfa.lpc`、`/quest/quest4/zuji.h`、`/quest/quest4/haojie.h`、`/quest/chousha/yelao1.lpc` 等共 `8` 个文件 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（并顺手将 `lingshe-zhangfa.lpc` 中的 `"linshe-zhangfa"` 修正为 `"lingshe-zhangfa"`）（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## 扩展 `->delete_temp`/`->start_busy`/`->*_condition` 等拼写错误修复（2026-11-19，KB 06 §7.399）

- 扩扫 `->delete_tem`/`->strat_busy`/`->start_bus`/`->receive_damgae`/`->recive_damage`/`->receive_woud`/`->query_conditon`/`->apply_conditon`/`->clear_conditon`/`->query_skill_perpare`/`->start_perfrom`/`->is_figting` 等无定义拼写错误（避开真实方法 `del_temp` 与 `start_exert`），统一修正 `/kungfu/skill/pixie-jian/perform/po.lpc`、`/kungfu/skill/pixie/po.lpc`、`/kungfu/skill/pixie/perform/po.lpc`（共 `3` 个文件） 中的错误调用为标准方法名（保留原文件行尾）。
- 验证：全批 `130` 个 `.lpc` 差分编译通过 `115/130`（`15` 处 `wenfang*` 为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`aoxiangtianji` `clear_conditon` `10 -> 0`、`bxsj` `cond_typo=0 -> cond_fix=5` 且 `del_typo=1 -> del_fix=0`、`chidi` `busy_typo=0 -> busy_fix=1`）；`scripts/lint.py`（共 `70` 条规则）全库与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## 技能 `call_out` 失效/缺失回调修复（2026-11-19，KB 06 §7.400）

- `/kungfu/skill/beidou-zhenfa.lpc` 比照 `kungfu/class/quanzhen/beidou.h` 补全 `void destruct_me(object me)`（加 `objectp(me)` 守卫）（保留原文件行尾）。
- 验证：全批 `36` 文件 `lpcc` 编译全部通过（`36/36`）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 验证 `nitan6` `beidou-zhenfa`（`--head` `fn=0 after=1` → `after=0`）及 5 组技能加载正常；`lpc_scan_callout_targets.py` 对应 `6` 类路径剩余 `0` 命中；`scripts/lint.py`（新增 `skill-dead-callout`，共 `71` 条规则）零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## `feature/team.lpc` 缺失 `set_lord()`/`query_lord()` 认主机制修复（2026-11-20，KB 06 §7.412）

- `/feature/team.lpc`（`F_TEAM`，由 `CHAR` 继承）原改写后遗漏 `lord` 变量及 `set_lord(object ob)`、`query_lord()`，导致驯兽/坐骑/白驼蛇类等调用静默失效；现按原修饰符补全 `lord` 声明、`int set_lord(object ob)`（含自设报错与 `return 1;`）与 `object query_lord()`。
- 验证：`lpcc_eval.py` 实测 `set_lord(this_object())` 后 `query_lord()` 正确返回宿主（`ok=1 same=1`），`lpc_format_changed.py --apply` 零重排，`scripts/lint.py`（新增 `missing-team-lord` 规则，共 `83` 条规则）与 `--fast` 零错误。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/adm/daemons/skillsd1.lpc`、`/clone/jrfl/chishi.lpc`、`/clone/weapon/flute.h`、`/clone/节日福利/chishi.lpc`、`/d/city/leitai.lpc` 等共 `21` 个文件 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## 单行 `#define` 字符串未闭合修复（2026-11-20，KB 04 §6.33）

- 修复 `/include/globals.h:165` 中 `#define HISTORY_D "/adm/daemons/historyd` 缺少闭合 `"`（导致 `/adm/daemons/skillsd1.lpc:1374` 等引用的文件编译报错），补全闭合引号并保留原 CRLF 行尾。
- 验证：`lpc_format_changed.py --apply` 13/13 头文件零重排；`lpcc_eval.py` 验证通过（`wxddym` `/adm/daemons/skillsd1` 加载正常、`xkxc98sj`/`xkxz2` `F_ITEMMAKE` 由 `--head` 语法错误转为 `"/feature/itemmake.lpc"`、`kxkj`/`kxkj1`/`kxkjii2` `PANTS`、`fengyun434`/`fysjmb`/`xsfyssjb` `ansi4.h`、`wuhanzhan` `ansi1.h` 及 `silberland` `PMMASTER` 均通过）；`scripts/lint.py`（新增规则 #86 `unclosed-define-string`）`13/13` `HEAD` 正例与工作树/`silberland/work/sys/terminal.h` 反例单测通过，全库 `--all` 与 `--fast` 均 `0` 错误 `0` 告警；`13/13` 馆 `play_boot.sh`+`play_stop.sh`（端口 `47531..47543`）全部正常且 `ZERO_DRIVERS`。

## 代码位置全角标点与全角空格修复（2026-11-20，KB 04 §6.34）

- 修复 `/include/common.h` `mapping common_list` 等代码位置 `886` 处全角空格 `\u3000` → ASCII 空格（保留注释文本与 LF 行尾）。
- 验证：`lpc_format_changed.py --apply` `32` 文件中 `26` 处重排（`0` 错误、盲区与 CRLF/LF 一致，其余 `6` 份历史未排版 `common.h` 保持原样）；`lpcc_eval.py` 验证 `23/23` 无前置报错文件（含 `hhsj`/`nitan170911`/`nitan6`/`wxddym` `<common.h>` `ZZT common=13 max=0 list=13` 及各剧情/NPC/房间/技能文件）均由 `--head` `Illegal character` 编译失败转为 `PASS`，`nt6`/`nt6nitan6win`/`xfbhh` `<common.h>`、`wqfy`/`zzfy`/`zzfy3` `/include/npc/npcd.lpc`、`wqfy` `newvoted.lpc` 与 `kxkj`/`kxkjii2` `new-pope.lpc` 均已消除全部全角字符语法报错（仅余既有的 `static`/缺失 `NPC_D`/文末缺 `}`/`notify_fail(command(...))` 问题）；`scripts/lint.py`（新增规则 #87 `fullwidth-code-punct`）通过 `32/32` `HEAD` 正例、工作树与 `sjpl2`/`sjplii` `welcome0.lpc` 反例单测，全库 `--all` 与 `--fast` 均 `0` 错误 `0` 告警；`14` 馆代表 `play_boot.sh`+`play_stop.sh`（端口 `47551..47564`）全部正常且 `ZERO_DRIVERS`。

## 武功随机着色脚本破坏引号修复（2026-11-21，KB 04 §6.38）

- 修复 `/kungfu/skill/zhuihun-biao.lpc` 第 30 行由 `order[random(13)]` 着色脚本导致的词中引号破坏，还原为 `"「小鬼闹花灯」" NOR `（保留原 CRLF 行尾）。
- 验证：`lpc_format_changed.py --apply` 确认全批 `33` 份文件零重排（`hymud` 5 份保持历史未格式化 `KEEP`，`5` 份 CRLF 与 `28` 份 LF 原样保留）；`lpcc_eval.py` 验证代表 `HEAD` 均报编译错且修复后全数 `33/33`（包括 `shenmo` 全部 `9` 份）干净加载 `PASS`；`scripts/lint.py`（新增规则 #92 `broken-order-color-quote`）通过 `33/33` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 零错误零告警；全批 `8` 馆（端口 `47611..47618`）逐一通过 `play_boot.sh`+`play_stop.sh` 启动验证且 `ZERO_DRIVERS`。

## 2026-11-21 颜色宏字串缺失闭合引号修复（KB 04 §6.43）

- 修复 `/d/migong/lev17/dong70.lpc` 第 `7` 行 `set("short", GRN"海之礁岛NOR);` 缺失的 `NOR` 前闭合双引号（保留原 CRLF 行尾）。
- 验证：`lpc_format_changed.py --apply` 确认全批 `20` 份文件零重排且保留原行尾；`lpcc_eval.py` 实测 `20/20` 目标全数干净加载 `PASS`（`haiyang2`/`hy5`/`sje`/`shenzhou`/`tianxiawuxue`/`shenmo`/`kxkj` 等均由 `--head` 编译报错转为 `ok=1`）；`scripts/lint.py`（新增规则 #100 `unclosed-color-nor-quote`，`KB 04 §6.43`）通过 `8/8` `HEAD` 正例、`3/3` 反例、`--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`9` 馆代表（`haiyang2`/`hy5`/`hhsj`/`kxkj`/`shenmo`/`shenzhou`/`sje`/`tianxiawuxue`/`wxddym`，端口 `47512..47520`）通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-21 未闭合 @HEREDOC 文本块修复（KB 04 §6.44）

- 修复 `/d/dragon/outlet.lpc`、`maze/dragon/outlet.lpc` 与 `newmaze/dragon/outlet.lpc`（共 `3` 文件）`突然无数棵参天大树中出现了一条小径，似乎是出口！LONG);`（及 `/d/dragon` `！?LONG);` 误字）未换行导致 `End of file in text block` 编译失败。
- 验证：`lpc_format_changed.py --apply` 确认全批 `34` 份文件零重排且保留原行尾；`lpcc_eval.py` 实测 `34/34` 目标（`es1_win` 3、`esI` 2、`njhhdxdes2hx`、`yhyxcs`、`yxxcii` 及 `23` 馆 `26` 份 `outlet.lpc`）全部由 `--head` `End of file in text block`/`*No program` 转为干净加载 `PASS`（`ok=1`）；`scripts/lint.py`（新增规则 #101 `unclosed-heredoc`，`KB 04 §6.44`）通过 `8/8` `HEAD` 正例、`3/3` 反例、`--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`es1_win`/`esI`/`hhsj`/`nitan6`/`njhhdxdes2hx`/`nt1`/`shenmo`/`wxddym`/`yhyxcs`/`yxxcii`，端口 `47521..47530`）通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-21 同行相邻 LPC 函数调用缺少分号 `;` 与连带缺号截断修复（KB 04 §6.48）

- 修复 `/d/maze/khkc/npc/1fuben.lpc:35` 中 `set_skill("finger", 200) set_skill("dodge", 200);` 缺少分号导致的编译阻断（保留 CRLF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对本批格式化目标完成排版（`2` 份 `girl.lpc` 与 `wqfy` `2` 份均 `0` 错误，其余历史未格式化文件保持 `KEEP` 与原 CRLF/LF 行尾）；`lpcc_eval.py` 实测全批 `28` 份文件全部消除原 `syntax error, unexpected L_DEFINED_NAME` 与连带编译报错（`27/28` 成功 `load_object` `PASS`；`shenmo` `/sjsh/u/stey/u/cnd/shushan/npc/linyueru` 编译与 `create()` 通过并推进至既有缺失携带物 `/d/obj/weapon/whip/qingfeng`）；`scripts/lint.py`（新增规则 #107 `missing-call-semicolon`）通过 `16/16` `HEAD` 正例、`osb/obj/lib/qtyper.lpc` 与 `7/7` 反例，`--rule missing-call-semicolon --all --jobs 8`、`--changed HEAD` 与 `--fast`（`107` 条规则）均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；全部 `24` 馆（端口 `47571..47594`）均通过 `play_boot.sh`+`play_stop.sh` 启动测试且 `ZERO_DRIVERS`。

## 2026-11-23 `qujing-gunfa.lpc` 空手解引用 `query_temp("weapon")->query("name")` 崩溃修复（KB 04 §6.56）

- 修复 `/kungfu/skill/qujing-gunfa.lpc:125,128` `query_action(object me, object weapon)` 中未判空直接内联解引用 `me->query_temp("weapon")->query("name")` 致空手触发 `*Bad argument 1 to EFUN call_other() Got: int(0)` 崩溃的缺陷：优先取形参 `weapon` 并补 `objectp()` 判空守卫（无兵器兜底 `"长棍"`，保留原 LF 行尾）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc_eval.py`（`hell` 及 `6` 馆代表）`query_action(me, 0)` 返回有效招式映射 `PASS`；`scripts/lint.py`（规则 #117 `qujing-gunfa-weapon-name`，共 117 条）`--changed HEAD` 与 `--fast` 零错误零告警。

## 2026-11-23 `dodgebook.lpc` 注释折行与 `party.lpc` 映射漏逗号编译阻断修复（KB 04 §6.59）

- 在 `/quest/shenshu/npc/party.lpc:77` `"qingyun-shou": 100` 后补齐缺失逗号 `,`（保留原 CRLF/LF 行尾与 `KEEP` 状态）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc_eval.py`（`hy5`/`haiyang2`/`hymud`/`niaoren`/`wdxtym`/`wxddym` 代表）全数由 `--head` 报错转为干净加载 `PASS`；`scripts/lint.py`（新增规则 #120 `dodgebook-party-syntax`，共 120 条）`--changed HEAD` 与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh`（端口 `47701..47706`）均通过且 `ZERO_DRIVERS`。

## 2026-11-23 `present(query("baixing", environment(this_object())))` 错位括号修复（KB 04 §6.71）

- 修复 `/kungfu/class/generate/slough_killed.lpc`、`/kungfu/class/generate/slough_killer.lpc`、`/u/lonely/quest3/slough_killed.lpc`、`/u/lonely/quest3/slough_killer.lpc`（共 `4` 份）中 `die()` 错把 `environment(this_object())` 放进 `query()` 括号内的缺陷，更正为 `present(query("baixing"), environment(this_object()))`（保留原 LF 行尾与 `KEEP` 状态）。
- 验证：`lpc_format_changed.py` `36/36` `0` 重排；`lpcc --batch`（`12/13` 馆 `32/32` 零错零告警 `PASS`，`wxddym` 另缺 `slough.h`）；`lpcc_eval.py` 差分实测 `nitan3` `4/4` 由 `--head` 报错转为 `PASS`、`nitan6` `2/2` `PASS`；`scripts/lint.py`（新增规则 #132 `nitan-present-baixing-paren`，共 132 条）`--changed HEAD` 与 `--fast` 零错零告警；`check_ntfs_paths.py` 零问题；`6` 馆代表（`nitan3`/`nt1`/`nte`/`nitan6`/`hhsj`/`xfbhh`，端口 `47831..47836`）均通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-24 `d/city/task1/npc.h` `accept_hit` 类型错配修复（KB 04 §6.78）

- 将 `/d/city/task1/npc.h` 的 `int accept_hit(string arg)` 改为 `int accept_hit(mixed arg)`，解决 `accept_kill(who)`/`accept_ansuan(who)`/`accept_touxi(who)` 传入 `object who` 触发的 `Bad type for argument 1 of accept_hit ( string vs object )` 编译阻断（保留原 LF 行尾）。
- 验证：`lpcc --batch` 全批 `9` 馆抽检逃犯 NPC 零错零告警 `PASS`；`scripts/lint.py`（规则 #139 `task1-npc-accept-hit-type`，共 139 条）`--changed HEAD` 与 `--fast` 零错零告警；`5` 馆代表（`xkx100`/`xiakexing100`/`nitan6`/`hhsj`/`wxddym`，端口 `47901..47905`）均通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。
- 2026-11-24（KB 04 §6.88）：修复 `/d/npc/robber.lpc:93` 向 `is_killing(string)` 误传 `this_player()` 阻断编译（改为 `this_player()->query("id")`）；`lpcc --batch` 零告警通过，新增回归规则 `fqyy-robber-gaochang-shopman`。
- 2026-11-24（KB 04 §6.90）：修复 `/d/city2/npc/jianjun.lpc` 缺失 `int count;`、`/d/city/npc/tianshi.lpc:49` 重复声明形参 `object ob;`、`/kungfu/skill/tangmen-throwing/san.lpc:46` 误写 `++`、`/clone/npc/killer.lpc:22` 缺失分号及 `/npc/feizei14.lpc:51-53` 残留 `}
)
);` 阻断编译；`lpcc --batch` 5/5 零告警通过，新增回归规则 `jianjun-count-wxddym-blockers`。
- 2026-11-25（KB 04 §6.95）：修复 `/cmds/usr/checkskill.lpc` `mixed *value;` 声明在 `replace_string()` 触发类型错误阻断编译（改为 `mixed value;`）；`lpcc --batch` 零告警通过，扩展回归规则 `nitan-checkskill-mixed-array`。
- 2026-11-25（KB 04 §6.104）：引入缺失的 `/include/wanted.h` 解锁 `/d/mingjiao/hdg/shanbi.lpc`（`Cannot #include wanted.h`）；`lpcc --batch` 与 `lpcc_eval.py` 由 `--head` `FAIL` 转为零错零告警 `PASS`，`play_boot.sh`+`play_stop.sh`（端口 `48064`）通过且 `ZERO_DRIVERS`。

## 2026-11-27 巡捕/四大捕快 `do_kill()` 裸 `kill` 崩溃修复（KB 06 §7.420）

- 修复 `d/city/npc/jinglei.lpc`、`d/npc/baoyu.lpc`、`d/npc/jinglei.lpc`、`d/npc/kuangfeng.lpc`、`d/npc/shandian.lpc` 的 `do_kill()` 在未判空 `arg` 前直接调用 `present(arg, environment())`，导致玩家在同房间输入裸 `kill` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (!arg || !environment()) return 0;`（`patrol-do-kill-null-arg`）。

## 2026-11-28 大小还丹 `do_put()` 裸 `put` 崩溃修复（KB 06 §7.426）

- 修复 `clone/drug/dahuan-dan.lpc`、`clone/drug/xiaohuan-dan.lpc` 的 `do_put()` 在未判空 `arg1` 前直接调用 `present(arg1, this_player())`，导致携带丹药输入裸 `put` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (arg1 && present(arg1, this_player()) == this_object())`（`huan-dan-do-put-null-arg`）。

## 2026-11-28 牌桌 `clone/game/pai.lpc` `do_press()` 裸 `press` 崩溃修复（KB 06 §7.430）

- 修复 `clone/game/pai.lpc` 的 `do_press()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s %d", id, n)`，导致牌局中输入裸 `press` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s %d", id, n) != 2)`（`game-pai-do-press-null-arg`）。

- **2026-11-28（KB 06 §7.433）**：修复试剑山庄对讲机 `walkie-talkie.lpc`（1 份，2 处）中 `do_set()`/`do_turn()` 未判空 `arg` 即调用 `sscanf(arg, ...)`，补齐 `!arg ||` 判空保护，防止裸 `bet`/`assign`/`init`/`turn` 触发 `*Bad argument 1 to sscanf` 崩溃。

- **2026-11-28（KB 06 §7.435）**：修复 `/clone/drug/pldan.lpc` 破立丹 `do_ebl(string argg)` 未判空 `argg` 即调用 `sscanf(argg, ...)` 的裸 `enter` 崩溃，在 `sscanf()` 前补齐 `if (!argg) return notify_fail(...);`。

- **2026-11-28（KB 06 §7.437）**：修复 `/d/city/task2/renzhi.lpc` 人质 `do_steal(string arg)` 未判空 `arg` 即调用 `sscanf(arg, ...)` 的裸 `steal` 崩溃，在 `sscanf()` 前补齐 `if (!arg) return 0;`。

- **2026-11-28（KB 06 §7.442）**：修复大富翁卡片 7 份 `quest/game/obj/*_card.lpc`（含 `/d/game/obj/average_card.lpc` 等）`do_use(string arg)` 未判空 `arg` 即调用 `sscanf(arg, ...)` 的裸 `use` 崩溃，补齐 `arg &&` 判空保护。

### 2026-11-29 弓箭 `bow*.lpc` `do_she()` 裸指令空参修复（§7.448）
- 修复 `/quest/zhuzao/weapon/bow/bow1.lpc`、`/quest/zhuzao/weapon/bow/bow2.lpc`、`/quest/zhuzao/weapon/bow/bow3.lpc` 等 7 个文件 中 `do_she(string arg)` 未判空直接调用 `sscanf(arg, "%s %d", what, n)` 导致装备长弓后裸输 `she` 触发 `*Bad argument 1 to sscanf` 的运行期报错；改为 `if (arg && sscanf(arg, "%s %d", what, n) == 2)` 使其安全返回提示。

## 深度功能测试（2026-11-29 Readiness Pass Wave 15）

- 修复死出口：`d/reborn/jitan5.lpc`（嵩山祭坛）将指向不存在 `/d/kunlun/kunlun3` 的 `north` 出口还原为 Nitan 同系标准出口 `down -> /d/songshan/fengchantai`（与 `fengchantai.lpc` 上行入口配对），解锁连通区域使可达房间由 `1019` 升至 `1872`，`lpcc` 零告警。
- 复验通过：本馆使用 `ZJKEY` 协议（由网页 ZJ 适配器对接，KB 01 §1.7）；可达房间加载 `1872/1872`、对象 `779/779`、`0` 死出口，全指令加载 `95/95`，裸指令 `0` 报错。

## 跨馆巡检联动修复（2026-11-29 Readiness Pass Wave 16）

- 同步修复 `adm/daemons/equipmentd.lpc` `create_dynamic()`：`TEMPLATE_D->create_object()` 返回 `0` 时补齐 `if (objectp(ob))` 防护，避免 `ob->set_color()` 空对象调用崩溃，`lpcc` 零告警。

### 2026-11-30 跨库同源修复（Readiness Pass 2 Wave 3）

- 同步修复 `cmds/usr/show.lpc` 的 `do_show_eye()` 中 `if (!ob)` / `if (!objectp(ob))` 缺少 `return;` 导致的空对象 `call_other` 崩溃（与 `dtxyzjb/cmds/usr/show.lpc` 同源），`lpcc` 编译 `0` 警告。

### 2026-11-30 跨库同源修复（Readiness Pass 2 Wave 5）

- 同步修复：`adm/daemons/{questd,taskd}.lpc` `dyn_quest_list()` `load_object()` 空对象保护（规则 `#240` / KB 06 §7.458）。

## 深度功能测试（2026-12-01，Readiness Pass 2 Wave 15 实机全指令与战斗巡检）

- 使用 `scripts/play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat` 巡检：本馆为指间 ZJKEY 协议适配馆，无实机运行时错误。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`0v/0err(norobot)`）：clean (norobot) + clone.lpc。
- 同步修复 `cmds/wiz/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 13 跨馆 `clone`/`call` 总清扫）

- 同步修复 `cmds/*/clone.lpc` 在 `file->name(1)` 返回 `0` 时调用 `filter_color()` 报错的问题（KB 06 §7.476 / Rule #258 `clone-filter-color-null-name`）。

## Readiness C2 Wave 23 深度复测（2026-12-20）

- `play_survey.py --relogin`：`stuck`（`ZJTMPSAY "未知错误，请重试。。。"`，`adm/daemons/logind.lpc:149,169,189`，预期指间客户端登录协议，保留原设计）。
- `lpc_reach_census.py`：`1872` 房间 / `779` 对象 / `0` 死出口（起点 `/d/city/kedian`）。
- `lpc_warnings.py`：`24974` 编译通过 / `762` 失败；`19` 条警告全部位于不可编译文件（`0` 独立警告）。
- 结论：clean（ZJ 专用客户端协议库），无源码改动。
