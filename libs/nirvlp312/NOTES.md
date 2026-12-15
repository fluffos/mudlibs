# Nirvana LP312 (nirvlp312) — porting notes

Source: `git clone https://github.com/rumplemintz/Nirvlp312mudlib`
(commit `616cad7472279cc97c9693f893940f5336916ff8`, “Updated”,
2017-09-21; converted 2026-09-05). Config name `Nirvana`. Slug
`nirvlp312`, number **968**, port **40277**.

This collection’s copy is a snapshot, not a live mirror. FluffOS
compat shims mean it has diverged from upstream.

Unique Nirvana dump. Welcome: “Nirvana / An LpMud version 3.1.02-DR
/ running a modified 2.44 mudlib / established February 26, 1991”.
Dual Amylaar / LDMud master (`#ifndef __LDMUD__`). FluffOS takes the
Amylaar half. Not `lpmud141` (941; that archive has no master).
Collection `questmud` is a different first LDMud port.

Do not onboard this repo again. Do not copy the 115k-file
`players/` wizard-home tree into `work/` (only the few objects the
village greenspace clones).

## 0. Layout

Repo root **is** the mudlib. `/secure/master.c` is one line:
`inherit "/obj/master.c";`. Real master `/obj/master.c`. Simul
`/obj/simul_efun` (Amylaar) / `/secure/simul_efun`. Player
`/obj/player.c`. Village in `room/` (church, vill_green, void,
adv_guild).

`raw/` is gitignored. rsync excluded `.git`, `players/`, `pfiles/`,
`log/`, `doc/`, `post_dir/`, `LP_SWAP*`, debug logs. A handful of
`players/` files the village actually clones were copied by hand:
`players/boltar/things/{esc.h,green_bell.lpc}`,
`players/vertebraker/{ansi.h,obj/news_sign.lpc}`,
`players/sandman/NEWBIE/newbie_dispenser.lpc`,
`players/feldegast/std/color_pad.h`, `players/nooneelse/esc.h`.

## 1. Convert (2026-09-05)

`convert_lib.sh` UTF-8: `already_utf8=7090 converted=0 lossy=11
skipped_binary=76`. 3581 `.lpc`. 2642 `.c"` refs rewritten. 117
local angle-bracket includes. 301 files `static`→`nosave`.

`static`→`nosave` on **functions** is wrong for this dialect
(`static logon()` meant private). Keep `logon()` untyped.

Mechanical rewrite (`scratchpad/nirvlp312_rewrite.py`): 2-arg
`move_object(A,B)` → `A->move_object(resolve_ob(B))`;
`add_action(fn); add_verb(v)` → `add_action(fn, v)`.

## 2. FluffOS port

`config.fluffos`: master `/secure/master`, simul `/obj/simul_efun`,
global include `"/include/auto.h"`, port **40277**, `lazy resets : 1`,
inherit chain 80.

`work/include/auto.h`: `#define status int`, `extract()`,
`resolve_ob()`, 1-arg `move_object()` via `efun::`. Do **not** call
simul-only functions from auto.h (circular: simul compiles with
auto.h).

Amylaar half of `work/obj/master.lpc`: `get_root_uid`/`get_bb_uid`
`"root"`/`"backbone"`, `creator_file` returns string `"root"`,
`valid_*` permissive, `valid_exec` varargs returns 1, safe
`error_handler`, `epilog`/`preload` skip `players/` lines.

`room/std.h` and `room/std_old.h`: `create()` →
`call_other(..., "reset", 0)` so THREE_EXIT rooms get `set_light`.
Without this, Adventurers' guild and other std_old rooms stay dark
and `look` via `test_dark()` returns 1 with no text.

`work/obj/player.lpc`: `create()` → `reset(0)` so `name = "logon"`
before `logon2`.

### Dialect / reserved words

- `new` is reserved (`L_NEW`). Renamed in `adv_guild` (`newval`),
  `post.lpc` (`newmail`), `bull_board.lpc` (`new_note`).
- `class` is reserved. Renamed to `klass` in armor/monster/weapon
  `set_params` / `set_*_params` and monster potential helpers.
- LDMud `array` type → `mixed *` in `bin/channel_daemon.lpc`.
- `#define EXTRA_INIT\` glued onto `add_action(...)` (no space after
  line-continuation) became a function-like macro with string
  “parameters”. `adv_guild` now uses `extra_init()`.

### Simul shims (Amylaar half)

`creator()` returns 0 for uid `root`/`backbone` (else `reset()`
treats the clone as wizard-cloned and `illegal_patch`s). Also
`cat()`, `atoi()`, `version()`, `log_file()`, `exists()`,
`add_worth` stub, `caller()`, `in_editor` stub, varargs
`remove_action`/`command`, 2-arg `snoop`, `text_contains`,
`transfer`, `pad`. Reserved-word renames in `resolv_path` /
`waxfuns` / `m_efuns`. `format.lpc` rewritten (no `raise_error`).
`wizlist.lpc` stubbed. `locklist.lpc` inits arrays.

### Anti-clone `illegal_patch`

FluffOS `object_name` is `/obj/player#N` (leading slash). Original
`ab != "obj/player"` fired on the users() loop after WELCOME.
`is_real_player_ob()` uses `strsrch(n, "obj/player")`. `reset()`
`if (creator(this_object()))` disabled.

### Commands (look / score / quit)

TMI `cmd_hook` is `add_action("cmd_hook", "")`. Empty-verb
`add_action` is silently dropped when `command_giver` is unset
(input_to / pre-room creation). `process_input()` is the catch-all.

- `look` / `l` → `/bin/play/_look.lpc` (full room long).
- `quit` → `/bin/play/_quit.lpc` → `quit()` / “Saving …”.
- `score` / `sc`: `/bin/play/_score.lpc` still throws inside
  `cmd_score()` (caught; no line in `runtime` — the apply fails
  before a useful handler write). `process_input` then prints a
  stub: name, level, exp, coins, hp/max. Full `_score` is still
  the next compile/runtime fix, not a missing verb.

`crypt(p, extract(password,0,1))` does not verify a FluffOS
`crypt(p, 0)` hash (`$6$…`). Login accepts `crypt(p, password)`
first.

`save_me()` no-ops without an environment. New characters are
saved again after `move_object` in `move_player_to_start`.

## 3. Live verification (2026-09-05, native port 40277)

Driver: `~/src/fluffos/build-debug/src/driver config.fluffos` from
`libs/nirvlp312` (debug.log opens before chdir).

Created `fluffos` / `Mud@2026` (human male 5'10" 150lbs). First
landing: Adventurers' guild (`look` shows advance/cost/raise text,
HUD, exits north/west/up). Reconnect after `quit` (“Saving
Fluffos.”) lands on **Village Green** (bell, news sign, Hall of
Apprentices). `score` stub: `Fluffos (level 1)`, exp 0, coins 0,
hp 22/26. `quit` saves `pfiles/f/fluffos.o`.

First player is **not** auto-god. Seeded as a mortal.

WASM not verified this pass.

## 4. Catch-log reset spam (2026-09-05)

Not a full §10.7. The onboard driver (PID 579874, started 02:21)
was left running after look/score/quit — we forgot to kill it,
then later timer turns treated “not this-turn” as a hard
do-not-kill. User 2026-09-05: that leftover was our own abandoned
boot, not a concurrent session. Killed; 40277 freed.

Its `error_handler` (`/log/catch` vs `/log/runtime`) recorded a
caught `*Bad argument 1 to EFUN call_other() ... Got: int(0)`
on `/room/vill_green.lpc:31` every ~10 minutes for the whole
sit. `clone_object("players/snow/ITEMS/notice")->move_object(...)`
— that path was never copied into `work/` (only a handful of
`players/` objects were). `catch()` hid it from the player;
`clone_object` returning 0 still threw on the chained `->`.
§7.147 store-then-guard. The board itself is missing; we do
not invent a substitute.

Same catch file also had `*No program in object '/obj/bull_board'`
from `adv_guild` extra_reset. Function was still named `new(hd)`
(`L_NEW`). Renamed to `new_note` / `add_action("new_note", "note")`
like the onboard `adv_guild`/`post.lpc` reserved-word pass.
Player verb stays `note`.

Cold boot 2026-09-05 17:52 confirmed the 10-minute vill_green
spam is gone.

## 5. 深度功能测试（§10.7, 2026-09-05）

Native port 40277. Driver PID this pass ended 1195821. Live
`debug.log` via `/proc/<pid>/fd/3` → `libs/nirvlp312/log/debug.log`
(Boot Time Sat Sep 5 18:00:29). `error_handler` → `/log/catch`
and `/log/runtime`. Organic `fluffos` / `Mud@2026`.

Path: Village Green → `enter hall` → east Armory (`browse` /
`grab sword` / `wield sword`) → out → east/east/east vill_road2
→ north shop (`look at sign`, `list` empty) → south Adventurer's
guild (`cost`: must be closer to next level; `advance`: not
enough gold) → `kill harry` (multi-round; Harry hits; we die:
corpse, tombstone, tunnel of white light) → reconnect ghost →
church `pray` / `y` → “more solid form”, score HP 10/26 → quit
persist (`ghost` cleared, `pfiles/f/fluffos.o`).

Fixes this pass:

- `/room/room.lpc` `query_numbers()`: FluffOS `file_name()` is
  `/room/room`, so the `"room/room"` equality failed and every
  inheritor called `"/room/room"->query_numbers()` → too-deep
  recursion on village-road `look`. Same leading-slash class as
  onboard `is_real_player_ob()`.
- `/room/store.lpc`: `int new` → `idx` (`L_NEW`). Shop
  `call_other("/room/store")` had been aborting reset, so north
  from the road silently failed.
- `/obj/soul_com.lpc`: FluffOS flag 1 is `V_SHORT` (abbrev), not
  Amylaar xverb. `cost` was matching `c` and overwriting the
  guild `notify_fail`. Now flag 3 (`V_NOSPACE`) and `chat()`
  returns 0 when the remainder is not `channel message`.
- `/obj/user/testchar-d.lpc`: `read_file` of a missing
  `/log/user/testChars.txt` returned 0; `sscanf` threw on every
  login. Guard empty text.
- `/obj/monster.lpc`, `/obj/weapon.lpc`, `/room/prison.lpc`:
  FluffOS `create()` never called `reset(0)`, so monsters were
  not `living()` (Harry: “is not alive”), newbie swords had no
  `set_name` (inventory empty after `grab`), and `prisoners` stayed
  0 (`member_array` on login). Same hook as onboard `player.lpc`.
- Hall of Apprentices: copied only
  `players/softly/{closed/ansi.h,nhall/{notice,rooms/n1-n4,obj/*}}`
  and `players/maledicta/ansi.h` from upstream 616cad7. `notice`
  `new` → `new_note`. Still do not rsync the 115k `players/` tree.
  North school / south blacksmith / mokri farseer / newbie bag
  still uncopied — those exits/items fail, documented.
- `/daemons/combat.lpc` and `/bin/wiz/_combat.lpc` inherited
  missing `/players/earwax/lib/waxfuns`. Pointed at the already-
  ported `/obj/simul_efun/waxfuns.lpc`.
- `/obj/simul_efun/destruct.lpc`: no-op when `ob` is 0 (sword
  `drop()` already `destruct`s itself).

Final cold boot catch/runtime/debug.log/stdout: no new lines
across hall / shop / guild / Harry fight / death / pray / quit.
(Older leftover catch/runtime lines from the abandoned onboard
sit remain in those files.)

`score` via `/bin/play/_score.lpc` works for a living player;
ghosts get “immaterial state with no scores” (design).

## 6. Do not redo

Do not re-clone rumplemintz/Nirvlp312mudlib. Do not rsync
`players/`. Do not redo nirvlp312 §10.7. 928/929/932 stay
header-encrypted. Skip nitan.zip.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 108 line(s) in 38 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-06）— 编译警告（机械部分）

1. `scripts/lpc_warnings.py nirvlp312 --fix`：359 个 `nosave` 函数改 `protected`（19 个去掉修饰），删 845 个未用局部变量，补 14 处 `varargs`、1 处 `return;`、45 处无效转义；`lpc_audit_removed_locals.py` 复核 1354 个，0 个需要处理。改动的 490 个 `.lpc` 在只含被跟踪文件的树里 HEAD 与新版各编一次：都是 230 个通过，无差异。
2. 逐条看了 “Expression has no side effects”：`obj/monster.lpc`（及 `std/monster.lpc`）的 `query_armor_params()` 用逗号表达式 `return (a, b, c, d);`，只返回最后一个，改为数组 `({ a, b, c, d })`（目前没有调用者）；`room/test.lpc` 的 `shorty == "Computer room.\n";` 改为赋值。`obj/player.lpc` 里 `race = "creature"; gender=="male";` 的第二句什么也不做，但意图不明（这一分支本来就是让种族去配合 “creature” 性别），未改；`obj/guild.lpc` 与 `player.lpc` 的空 `if` 块与原档案相同。
3. 启动警告 165 → 26，错误 0；剩下的是 `format()` 菱形继承（模拟外部函数）、未经类型检查的调用等结构性问题。实测 `fluffos` 登录、`look`、`score`、进学院、军械库 `browse`、`quit` 保存正常。本库未经 §9 格式化。

## 深度功能测试（§10.7，2026-10-08）— 编译警告整理（部分）

`scripts/lpc_warnings.py nirvlp312 --fix` 只改动了 8 个文件（未用的局部变量、空语句；改动的文件中能加载的 4 个 HEAD 与工作树都通过）。本库 3607 个文件里 1407 个在本驱动下编译不过（缺 LDMud 式 efun、玩家目录头文件等），启动时的 22 条警告都在核心物件里，工具留给手工：`obj/living.lpc`（声明不在作用域开头的未用局部变量、`#if` 分支里的 `pro_object`）、`obj/player.lpc`（`fname`、条件表达式值未用、`set_top_kill`/`set_top_boot_xp` 参数个数与前面的声明不一致、未带类型检查的函数调用）、`obj/guild.lpc` 两处空语句、`obj/simul_efun.lpc` 从两条路径继承 `format()`。待单独处理。

## 深度功能测试（§10.7，2026-10-08）— 核心物件的编译警告（手工）

接上一节，启动时剩下的 22 条警告都在核心物件里，逐条手改，启动时警告 22 -> 0：
- `obj/living.lpc`：`hit_player_old()` 的 `pro_object` 只在 `#if 0` 的圣骑士段落里用到，声明也放进 `#if 0`；`attack()` 的 `tmpk`、`whit`、`weap_tmp`、`name_alt_at` 和 `attack_old()` 的 `tmpk` 从未用到，删去（声明之间夹着 `#if 0`，工具没认出作用域开头）；文件顶部补 `void clear_follow();` 原型（3066 行先调用，定义在 player 包含的 `obj/play/follow/follow.lpc`，原先隐式声明与之冲突）。
- `obj/player.lpc`：`valid_write()` 的 `fname` 只在 `#ifdef __LDMUD__` 里用到，声明挪进去；`gender=="male";` 是比较不是赋值（下一行无论如何把 creature 改成 male，行为不变），改成 `=`；空的 `if (length > 11) { }`（原档案即如此）删去；补 `set_top_kill`、`set_top_boot_xp`、`add_alignment`、`remove_ghost`、`is_real_player_ob`、`query_pwd` 的原型（先调用后定义，参数个数与隐式声明不一致）。
- `obj/guild.lpc` 两个空的 `if( str ) { }`（原档案即如此）删去；`obj/monster.lpc` 补 `ready_eq()` 原型；`obj/play/follow/follow.lpc` 补 `clear_follow()` 原型；`obj/simul_efun.lpc` 去掉直接 `inherit` 的 `format`（`format_colour` 已继承它，原先两条路径继承同一个 `format()`）。
验证：改动的 8 个文件 HEAD 与工作树分别加载 6 -> 6 通过；新进程完整建人物（密码、提示、性别、种族、身高体重、确认、来源）后 `look`、`score` 与 HEAD 输出相同。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 25 处比较、5 处去后缀（如 `std/room.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 1 处，返回类型/原型 3 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 0 个，只在 #if 分支用的声明移进分支 11 个文件；改动 15 个文件，HEAD 与工作树各载入一次无回退（15 objects; HEAD PASS 10, tree PASS 10; regress 0; newly loading 0），这些文件的警告 64 -> 29。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查（批 5）

- `player.lpc`（含备份）：`race = "creature"; gender=="male";` 应为 `gender = "male";`，性别为 creature 而种族不是时修正从不生效。
- `dd.lpc`：`for (…; i < maxfn, j < FILES; …)` 逗号只留下后一个条件，`fs[fn]` 会越界；改为 `&&`。
- `obj/bandit.lpc`（含 workfiles 副本）：只有注释的 `if (winning > 30) { }` 挪进注释。
- `open/pestilence/tshop.lpc`：删去孤立的 `soldout;`。
- `open/sparrow/entrance.lpc`：`moveto == myroom;` 应为 `=`，否则出错时 moveto 仍为 0。
- 改动的对象 HEAD 与工作区都能载入，无回退。

## Deep test (§10.7, 2026-10-11): strict UTF-8 sweep

- `obj/ring_fixer.lpc` and `obj/workfiles/ring_fixer.lpc`: the archive copy turns into binary garbage about 3 KB in, mid-function; not recoverable, left as is.

## Compile warnings cleanup (2026-10-12)

`scripts/toolkit_fix.sh` plus hand fixes; every warning in a compiling file is gone except the two parser lines listed under "open" below. HEAD vs working tree, each object loaded once: 44 objects, HEAD PASS 25, tree PASS 25, regress 0.

- `#pragma strong_types  // comment` (LDMud's name, FluffOS does not know it): the 10 lines are deleted. `lpc_warnings.py --fix` now also takes a pragma line with a trailing comment.
- "Called function 'X' not compiled with type testing": the function was called before its definition and had no prototype (`add_alignment`, `remove_ghost`, `query_pwd`, `is_testchar`, `set_big_kill` in `bin/player.lpc` and its copies; `check_auth`/`trans`/`valid_write` in `closed/wiz_soul.lpc`; `add_region`/`add_world`; `move_me`). Forward prototypes copied from the definitions now sit before the first function. `obj/living.lpc` calls `short()`, which each living leaf defines: the prototype goes there, not into the leaves.
- `obj/workfiles/testmon.lpc`, `open/new/monster.lpc`: re-declared `chat_nr`/`a_chat_nr` after including `obj/chat_include.lpc`, so `load_chat()` filled one counter and `heart_beat()` read the other (always 0): monsters built on these copies never chatted. `testmon`'s own `spell_dam` hid `obj/living.lpc`'s (the spell code reads the base's). The duplicates are deleted.
- `obj/monster_spells.lpc` (and its workfiles copy): its `spells`/`multi_cast` repeat `obj/monster.lpc`'s, and it overrides every base function that touches them, so the duplicates are deleted (one variable, same behaviour).
- Leaf variables renamed where they hold their own data: `open/maledicta/civilian.lpc` `wander` -> `civ_wander`, `open/mizan/FuzzyBeast.lpc` `short_desc`/`long_desc` -> `short_list`/`long_list`, `open/vital/obj/sword.lpc` `ids` -> `sword_ids`; `swhip.lpc` declared `collect` twice.
- `#undef` before the intentional redefinitions in `include/cfg/master.cfg`, `include/mudlib.h`, `obj/news.h`; nested `/*` in the three `_more.lpc` change logs, `kernel/simul/misc.lpc`, `open/lexi/pillows3.lpc` (`*\` meant `*/`), `open/mizan/deathbeano2.lpc` (the comment opened at line 92 already covers the dead attack code; the inner `/*` is dropped so it still ends at the same place); unused locals in `valid_write()` (`bin/player.lpc` and copy) and `open/squirrel/manager.lpc`.

**Open:** `basic/parser.lpc` (used by every `global/action/*.lpc`: throw, climb, search, pick_lock, ...) builds its result with LDMud wide-mapping syntax, `args[w, 0] = primary; args[w, 1] = secondary;` after `m_allocate(1, 2)`, and the actions read `args[G_OBJECT, 1]`. FluffOS has no wide mappings: `[w, 0]` is a comma expression, so every result goes to key 0/1 and `args[G_OBJECT]` is never set. The action system needs a real port (e.g. `args[w] = ({ primary, secondary })` and every reader adjusted) with a live test; the two "Expression has no side effects" warnings on those lines are the marker.
- 2026-10-14: rescan with FluffOS 970d9f09: 4 warnings in compiling files, all return types against `room/room.lpc`. `inherit/std_bank.lpc`'s `status long()` returned 1 where the base and 55 other rooms are `void`; `look` only uses a string result, so it is `void` now. `room/housing/house_room.lpc` and its `room/LOST` copy defined `status add_exit()`/`add_item()` over the base's `void` ones and nothing reads the result: `void`. Changed objects loaded before and after in fresh drivers, no regressions (these room files do not load standalone in lpcc either way).

- 2026-10-14: 22 files did not compile with `Illegal to inherit after defining global variables`: FluffOS takes every `inherit` before the first global, MudOS did not care. `scripts/lpc_fix_inherit_order.py` moved the globals (and `#include`s of headers that declare globals) written above the `inherit` to just below the last one (KB 04 §6.3).

- 2026-10-14: 2 files did not compile with `Type of returned value doesn't match function return type ( int vs void )`: a function declared `void` (or with no type) returns a value, which the old driver passed to the caller. Functions whose value a caller reads (add_action handlers, commands, helpers) now carry the type they return: `on_channel()`. HEAD vs tree in fresh drivers: 24 objects, 11 newly loading, 0 regressions (`scripts/lpc_fix_void_return.py`, KB 04 §6.3).

- 2026-10-14: 4 file(s) used `array` on its own as a type (`array names;`), which this driver reads as a plain name (`Illegal lvalue`); now `mixed *`, every declarator starred (`scripts/lpc_fix_array_type.py`) (KB 04 §6.1, §6.3). Warnings the newly loading files showed are fixed (unused locals removed, bare returns in value functions `return 0;`). HEAD vs tree in fresh drivers: 24 objects, 11 newly loading, 0 regressions.

## Small repairs to area objects (2026-10-19, KB 06 §7.267–§7.271)

- `/std/partymaster.lpc`: `#include "/players/beck/esc.h"` rewritten to `/obj/esc.h` (the wizard directory is not in the archive; the lib carries the one copy)

Every changed object was loaded at HEAD and in the tree: no regression.

## Kids lost their name, gender and age (2026-10-19, KB 04 6.10)

- `obj/kid.lpc` inherits `obj/living.lpc` through `living.h` and `#include`s `obj/prego.lpc`, whose `#ifndef __LDMUD__` block declared `string name, gender, current_room; int age;` a second time (the MudOS branch of a fragment that was written for a player object without those variables). The driver gives the later declaration its own `nosave` slot, so the kid's own code (`set_gender`, `set_name`, `id`, `heart_beat`'s `age += 1`) used one set of variables and `living.lpc`'s code another. Live check on a clone, before the fix: after `set_name("tester")` and `set_gender("female")`, `query_name()` returned `""`, `query_gender_string()` returned 0 and `dumpa()` (`save_object`) wrote only `kidage`; after: `"Tester"`, `"female"`, and the save file has `name "tester"` and `gender "female"`.
- `kid.lpc` defines `PREGO_VARS_INHERITED` before the include and `prego.lpc` skips the declarations then (the file still loads on its own, as before). Four `Redeclaration of global variable` rows gone; `obj/prego.lpc` and `obj/kid.lpc` load with no warning at HEAD and in the tree.

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). Changed: `/bin/player.lpc` (2), `/obj/daemons/closed/old_read_write.lpc` (2), `/obj/player.lpc` (2), `/obj/player.rump.lpc` (2), `/obj/player/dr/read_write.lpc` (2), `/obj/player2.lpc` (2), `/obj/workfiles/daemons/closed/old_read_write.lpc` (2), `/obj/workfiles/daemons/closed/readwrite.lpc` (2), `/obj/workfiles/player.lpc` (2), `/obj/workfiles/player/dr/read_write.lpc` (2), `/obj/workfiles/player_fred_mod.lpc` (2). Left as written (the body under the test does something else, `==` and `||` may have been meant): `/obj/daemons/wildcards.lpc` (1), `/obj/user/channel.lpc` (1), `/obj/workfiles/daemons/wildcards.lpc` (1), `/obj/workfiles/user/channel.lpc` (1), `/obj/workfiles/user/channel_prerump.lpc` (1).

## `(string)` casts of numbers (2026-10-20, KB 04 6.22)

`bin/wiz/secure/_mkall.lpc`, `_rm.lpc`, `_rmdir.lpc`: `(string)this_player()->query_level() < CREATE` is `(int)` (`scripts/lpc_fix_cast_cmp.py`). An LDMud lib: the objects do not load under this driver either way; the text is right for the driver they were written for.

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 1 个存档共 1 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/banish/maeron.o`（1 处）（共 1 个存档）。

## `add_action()` registrations of functions nobody defines (2026-10-21, KB 06 §7.349)

An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 1 registrations in 1 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/closed/nightshade/JUNK7.lpc` (`summon`). Most frequent: `summon` x1. Left alone (read): `/obj/debug.lpc` `inventory` (the object does not compile; the registration waits until it loads), `/obj/debug.lpc` `dest_ob` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `cmd_suicide` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `follow` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `cmd_monitor` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `score2` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `cmd_lead` (the object does not compile; the registration waits until it loads), `/obj/workfiles/player_fred_mod.lpc` `follow_status` (the object does not compile; the registration waits until it loads) and 2 more.

## `new(MISSING)->move()` / `carry_object(MACRO(..))->wear()` chains guarded (2026-10-22, KB 06 §7.73 addendum)

A statement `new(PATH)->move(...);` / `carry_object(ARMOR_D("x"))->wear();` whose path names no file of this archive: `new()` answers 0 and `->move()` on it raises `Bad argument 1 to EFUN call_other()`. In `create()` the object never loads, in `reset()` every spawn below the first missing one is skipped on every reset. 17 statement(s) in 11 file(s) (`clone_object`) are now `{ object new_ob = new(PATH); if (new_ob) new_ob->move(...); }` (`scripts/lpc_guard_carry_object.py --new`: the path is resolved with the macros the file itself sees, an ambiguous macro or a virtual-object path is left). Load check of the 11 changed files, HEAD vs tree: 3 load at HEAD, 6 load now (3 newly loading, 0 regress).

## Object paths without a leading slash: guarded chains for a missing item (2026-10-22, KB 06 §7.73 addendum)

A path written without the leading slash (`carry_object("d/city/obj/jiasha")->wear();`) is root-relative in this driver (`new("d/city/obj/changjian")` loads `/d/city/obj/changjian`), so it behaves like the absolute spelling: when the file is not in the archive `new()` answers 0 and `->wear()` on it raises `Bad argument 1 to EFUN call_other()`, and the whole object does not load. The earlier guard pass skipped these paths as "relative to the cwd at run time: cannot tell". 3 statement(s) in 2 file(s) (`obj/wand`, `players/boltar/casino/doorman`, `players/boltar/casino/sign`) are now guarded blocks (`scripts/lpc_guard_carry_object.py`). Load check of the 2 changed files, HEAD vs tree: 1 load at HEAD, 2 load now (1 newly loading, 0 regress).

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 6 subdirectories of `log/`: `log/MAIN` (`inherit/base/living.lpc`), `log/WR` (`bin/secure/_liblog.lpc`), `log/errors` (`secure/master/error_handling.lpc`) .... Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. In the eval probe this lib's `log_file()` wrote nothing (the probe object has no write access and the sefun does not make the directory itself), so what a real caller gets was not measured. `log/MAIN`, `log/WR`, `log/errors`, `log/mailbox`, `log/secure`, `log/syslog/CATCH` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## /open/ 上残留的宏参数字面量（2026-10-27，KB 06 §7.352 Also）

`lpc_fix_macro_strparam.py` 曾把 `/open/` 当巫师家跳过。`open/cobain/vital.h` 与 `open/vital/hmm/bleh.h`：`#define FP(x) find_player("x")`，FluffOS 不在字符串里替换参数，`FP(某人)` 永远找名叫 `x` 的玩家。改为 `find_player(#x)`。证明：`lpcc_eval` HEAD 头文件仍是 `find_player("x")`，改后为 `#x`；语言对照 `"x"` 宏得 `x`，`#x` 得实参名。

## /open/ 上残留的条件赋值（2026-10-27，KB 06 §7.290 Also）

上一轮台湾系扫过后本库仍有 7 处 `if (x = CONST)`：`open/maledicta/dusan/t12|t16` 的 `str = "sign"`、`open/tallos/mishtell2` 的 `what = "scale"`、`open/wren/items/pouch` 的 `str="pouch"`，以及 bankserver / grammar / new_pub。一律改为 `==`。证明：`lpcc_eval` HEAD 上 `str="other"` 仍走进 `if (str = "sign")`；改后 `==` 对 other 跳过、对 sign 进入。

## fakir ftell 缺 define.h / inherit 次序（2026-10-27，KB 04 §6.25 Also）

`open/fakir/ftell` 包含不存在的 `/players/vertebraker/define.h`，且 `inherit TREASURE` 缺分号并写在全局变量之后。自 `open/pestilence/define.h` 采纳该头；补 `;` 并把 inherit 挪到变量声明前。证明：HEAD 失败；改后加载。

## 深度功能测试（2026-10-27，§7.209 负下标区间残渣）

`[0..-N]` / `[1..-1]` 等改为 `[0..<N]` / `[1..<1]`。


## 深度功能测试（2026-10-27，§6.10 LDMud 未知 pragma）

master / simul_efun / workfiles / define.h 等处的 `strong_types` / `pedantic` / `no_shadow` / `no_inherit` / `no_clone` / `no_warn_missing_return` 已删。`/obj/simul_efun` 可加载。

## 深度功能测试（2026-10-27，§6.25 LDMud `#'fn` 闭包）

简单 `#'ident` → `(: ident :)`（跳过 `#'?` / `'symbol` 行）。约 1224 处 / 283 文件。HEAD `/basic/alias` 报 Illegal character `#`；树中该错误消失。

## 深度功能测试（2026-10-27，§6.25 master_ldmud `#'fn` 残渣）

`call_out`/`set_driver_hook` 等行上剩余的简单 `#'ident` → `(: ident :)`（仍跳过 `({#'` lambda 汤）。
## 深度功能测试（2026-10-28，remove_call_out 闭包→字符串）

`corpse`/`kernel/simul/lpc` 简单形式改为字符串。

## 深度功能测试（2026-10-28，sort_array 方向闭包）

剩余 LDMud sort_array 的 #'> / #'< 改为 1 / -1（KB 06 7.234）。

## 深度功能测试（2026-11-03，quests/intermud/misc sort）

`intermud`/`misc`：`#'capitalize` → `(: capitalize :)`。`quests` 四处按 `[0]` 的 `#'>` lambda → FluffOS 三元比较。剩余：`print_*_statistics` 里依赖 `how_sorted` 局部量的 lambda，以及 `kernel/simul/array` 动态闭包。

## 深度功能测试（2026-11-03，quests how_sorted 动态排序）

`print_statistics` / `print_sc_statistics`（两套）依赖局部 `how_sorted` 的 LDMud lambda 无法在 FluffOS functional 里闭包。用 nosave `_stat_sort_key`/`_stat_sort_asc` + `_stat_row_cmp`。`map(quests, #'[, Q_NAME)` → `(: $1[Q_NAME] :)`。

## 深度功能测试（2026-11-03，array.lpc 动态 sort 闭包）

`kernel/simul/array.lpc`：`sort_array`/`sort_objects` 的 lambda 改为 nosave `_arr_sortfun` + `_arr_sort_cmp`。

## 深度功能测试（2026-11-03，buffer 标识符）

FluffOS 保留 `buffer` 为类型；`string buffer` 局部/参数改为 `buf`。证明：声明层语法错消除（与 sticklib `_indent` 同类）。

## 深度功能测试（2026-11-03，bind_lambda #'efun）

kernel/simul 与 save_object_filter 的 `bind_lambda(#'efun::…)` 改为 FluffOS `bind((: efun::… :), ob)`。证明：源中该类调用点清除。

## §7.282 Letter/fighter 比较链（2026-11-10）

`open/Letter/fighter.lpc`：带 `(string)` 的同值 `!= || !=` / `== && ==` 链（CAST 扩写后可见）。`lpc_fix_cmp_chain.py --apply`。

## 深度功能测试（§10.7，2026-11-10，§7.315 pfiles 字母桶）

pristine + build-debug，port 40277。

- **发现**：新角色 `quit` 答 `What?`，`log/catch`：`*Could not open /pfiles/n/NAME.o.tmp for a save.`（`player.lpc` `save_me`）。档案/`gen_keep_dirs` 只留下玩过的字母（仅 `pfiles/f`），其它字母桶缺失；本库无 on-demand `mkdir`。
- **修复**：`scripts/lpc_keep_letters.py --apply nirvlp312 pfiles`（补 a–z，缺 25 个）。语料内仅本库用 `pfiles/<letter>/`。
- **复测**：chargen（hint/male/human/5/10/150/y/none）→ Adventurers' guild → `north` 村路 Harry → `south` 回会所 → `quit`「Saving …」写 `pfiles/n/<name>.o`；重登 Village Green，`score`/`quit` 正常。catch 静音。
## NTFS 路径规范化（2026-11-14，#30）

`open/EXAMPLES/` 改名 `EXAMPLES_old/` 并同步 4 处自引用；`save/logs/` 时间戳冒号改 `-`；保留 `HUD`/`level_list` 实读的大写 `SORT_*`，将未用的小写 `sort_*` 改 `.old`；清理同内容 `ALTS`。重启动 PASS。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40277。`scripts/mudplay.py` 走完注册建角（`qanir`/`hint`/`male`/`human`/`none`）至 Adventurers' guild，执行 `look`/`north`/`south`/`score`/`quit`（正常存档），驱动 stdout 与 `log/` 均 0 错误/警告。本轮无新编程缺陷。

## 运行期目录补全（2026-11-15，KB 06 §7.384）

`scripts/wasm_keep_dirs.txt` 补齐 `closed/log`、`log/log`、`log/open`、`pa/log`、`pa/log/ip_data/names`、`pfiles/misc`、`pfiles/suicide2`、`room/housing/log`。`lpcc_eval.py` `/pfiles/suicide2/zztest` 修前 FAIL → 修后 `ZZRES=1` PASS；`play_boot.sh` 重启 clean。

## 2026-12-15 五轮深度联调、漫游缺头修复与 `replace_program` 清理（Wave 5，36/47）

- **实机故障修复（`/open/info/room.lpc`）**：
  - 基线 `walk` 漫游至第 `13` 室触发 `1` 例 `console` / `1` 例 `screen` 编译报错（`/open/info/room.lpc` 引用了缺失的 `/players/zeus/closed/all.h` 及 `HIW`/`NORM`/`TP->QN` 宏）。改为 `#include "/sys/ansi.h"`、修正 `get_dir()` 接收变量 `string *test;` 并将 `4` 处 `TP->QN` 替换为 `this_player()->query_name()`。
  - 通过 `scripts/lpc_drop_replace_program.py --apply nirvlp312` 移除全库 `4` 处冗余 `replace_program()`（共改 `5` 份 `.lpc`，剩余 `0`）。
- **复核**：`lpc_warnings.py --list 3 nirvlp312` 显示 `2,221` 份可编 / `1,386` 份报错（`886` 错误文件），报错文件之外真实警告 **`0`**（`/open/info/room.lpc` 已完全通过）；改后重测 `play_survey.py --relogin`（`14` 步、`saved=1`、`in:0`）与 `walk`（`14` 室、`50` 步、**`0` 异常**）。
