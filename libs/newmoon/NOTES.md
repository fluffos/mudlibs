# New Moon (1994) — FluffOS Port Notes

Onboarded from the community-donated `nm4dos.zip` / `nm4dos.txt` archive (issue `#34`, May 1994 MS-DOS New Moon release `LIB3/`).

## Provenance & Tree Restoration

- Extracted `777` source, virtual-item, header, and data files (`598` `.lpc`, `79` `.h`, `42` `.wep`, `39` `.arm`, `19` text/data files), excluding `48` original MS-DOS executables, swap/object saves, and logs; saved `nm4dos.txt` as `doc/readme_nm4dos.txt`.
- Restored DOS 8.3 paths and `.c` source extensions to lowercase Unix `.lpc`/`.h`/`.wep`/`.arm` filenames (including `d/home/city/townhall/corridor{1,2,3}.lpc` and `std/weapon_mess.lpc`), rewritten internal `.c` load/inherit strings, and verified UTF-8 + LF line endings across all files.

## FluffOS Compatibility Port

- **Modifiers & preprocessor**: converted `static` variables to `nosave` (`191`) and functions to `protected` (`124`) across `93` files; stripped `#pragma save_binary` (`51` files); converted `#ifdef 0` to `#if 0`; guarded `VERSION`/`MUD_NAME` in `include/std.h`.
- **Master & simul_efuns (`secure/`)**: added FluffOS `valid_override()`, `domain_file()` `/` fallback, `.lpc`-aware `valid_save_binaries`/`creator_file`; removed the empty DOS `event()` stub so FluffOS `efun::event()` drives `say`/`tell_room`/`inform`; updated `varargs void cat()`, added MudOS-compatible `varargs int tail()`, guarded `delete()`/`slice_array()` against non-array `0`, and guarded `replace()` against non-string `0` arguments; added `if( !efun_defined(...) )` guards.
- **Virtual `.wep`/`.arm` compiler (`/global/virtual/`)**: updated `server.lpc`, `c_compiler.lpc`, and `compiler.lpc` to recognize `.lpc` via an `"lpc"` method and write temporary virtual sources under `/tmp/vo_<n>.lpc`, plus renamed reserved `class` identifiers to `ob_class`/`L_CLASS`/`L_NEW`.
- **Action dispatch & login (`/std/basic/extra_look.lpc`, `/global/{psoul,player}.lpc`, `/secure/login.lpc`)**:
  - Original 1994 DOS Mud passed integer action priorities (`10000`, `-1`, `-10000`, `5`, `1`) as the third argument to `add_action()`. Updated `dosmud_action()` to translate `""` catch-all actions (`"*"`) to FluffOS `V_NOSPACE` (`2`), `'` and `:` prefixes to `V_SHORT` (`1`), and named/expanded actions to `0`, and ordered `start_player()` registrations for FluffOS LIFO dispatch (`lower_check` -> `soul_com`/`parse_comm` -> player/living commands -> `drunk_check`). Without this, `drunk_check(0)` crashed every command inside `replace()`.
  - Updated `secure/login.lpc:get_capitalize()` to accept `"y"`/`"yes"` as keeping default capitalization `[Name]` alongside `<Enter>` or custom casing.

## Compile, Diamond & Runtime Fixes

- **Batch compilation (`lpcc --batch libs/newmoon/config.fluffos`)**: `567 PASS / 32 FAIL` across all `.lpc` files, with **`0` non-unused-local warnings** across all `567` passing files (`Unused local variable` warnings on boot/room/shop/combat/money/board runtime paths were also cleared).
- **Fixed variable & diamond conflicts**:
  - `/std/living/living.lpc`: forwarded `adjust_money()`, `query_money()`, `query_money_array()`, and `query_value()` to `money::` (inventory coin object) rather than `container::` (`/std/basic/misc`), plus forwarded `print_object()` and combined `query_init_data()`.
  - `/std/living/mon_actions.lpc` & `/obj/monster.lpc`: renamed `mon_actions::spells` (`mixed*`) to `mon_actions` to stop colliding with `/global/spells.lpc::spells` (`mapping`), and forwarded `query_spells()`/`query_actions()` in `obj/monster.lpc`.
  - Resolved redeclarations in `global/{player,creator,wiz_file_comm,le,more_string,pweath}.lpc`, `failsafe/le.lpc`, `std/living/force.lpc`, and `obj/misc/lift_button.lpc`; resolved remaining diamonds and return/type mismatches in `std/living/armour.lpc`, `std/room.lpc`, `obj/{armour,weapon,container}.lpc`, `obj/misc/{race_chooser,board_mas}.lpc`, `obj/handlers/{bing,login_handler,quest_handler}.lpc`, `std/{pub,effects/poisons/hp}.lpc`, `global/{player,wiz_file_comm,more_file}.lpc`, `failsafe/{container,wiz_cmd_normal,object,property,read_desc,extra_look,id}.lpc`, `net/inetd.lpc`, and `d/home/city/{mast3,crowsnest,traderswalk14,monsters/{corpse_dog,horse,dewilt}}.lpc`.
- **Heliopolis path & missing-content guards**:
  - Fixed `d/home/city/diamondstreet5.lpc` & `newbieshopstore.lpc` (`newbieshop` -> `newshop`), `d/home/city/pebblestone10.lpc` (`policestation1.c` -> `policestation`), and `d/home/city/monsters/grandbom.lpc` (`ITEMS+"necklace"`).
  - Guarded unbundled items/directories gracefully in `std/race.lpc` (missing `/d/guilds/*` falls back to `/std/guilds/standard`), `d/home/city/monsters/{body_guard,raffy}.lpc`, `d/home/city/traderswalk2.lpc` (`/d/home/desert/items/caravan`), `d/home/city/watchmakershopstore.lpc` (`/w/{kryten,bass}/...`), and `global/help.lpc` (missing `/doc/Help/` prints command usage instead of calling `delete(0, ...)`).

## Live & WASM Verification

- **Native boot & survey**: `Accepting telnet connections on 0.0.0.0:40406` / `Initializations complete.` with `0` boot errors and empty `log/debug.log`; character creation (`sweepzq`), `.o` save persistence (`/players/s/sweepzq.o`), `look`, `i`, `score`, `who`, `help`, `skills`, `quit`, and `--existing` relogin all succeed cleanly.
- **Walk, shop & combat probes**: `play_walk_probe.py` traversed `5` connected Heliopolis/Diamond Street rooms in `18` moves with `0` findings; `equip`, General Store `list`, and multi-round Diamond Street combat (`kill beggar`, `kill man`) ran cleanly with `0` runtime errors.
- **WASM smoke test (`wasm_client.js`)**: exited `0` after full character registration, equipping starter `.wep`/`.arm` virtual gear, walking Heliopolis Inn -> Diamond Street -> General Store (`list`) -> Diamond Street, and `quit`, with runtime empty dirs registered in `scripts/wasm_keep_dirs.txt`.

## Intentionally Unbundled / Non-Standalone Files (`32` `lpcc` `FAIL`s)

Kept unfabricated to preserve archive authenticity:

- `13` master include fragments under `/secure/master/` (`create_dom_creator`, `creator_file`, `permission`, `preload`, `snoop`, `valid_exec`, `valid_hide`, `valid_ident`, `valid_read`, `valid_save_binaries`, `valid_seteuid`, `valid_write`, `ve` — compiled inside `/secure/master.lpc`).
- `8` `/std/` templates/unused stubs (`std/creator/workroom.lpc`, `std/dom/{common,loader,master}.lpc`, `std/room/bingles.lpc`, `std/commands/teach.lpc`, `std/skills_new.lpc`, `std/tmp.lpc`).
- `11` unbundled optional subsystems/external domains: `/d/home/city/observatory.lpc` (inherits `/d/flaz/spaceport/observatory`), `/global/failsafe.lpc` (missing `/failsafe/{living,handle}.new`), `/global/virtual/tmp_file.lpc`, `/obj/roomgen.lpc`, `/net/obj/webster.lpc` (missing `/net/inherit/telnet`), and `6` `/net/` Gopher files (`net/{daemon/{gopher_ask,gopherd},gopher/{finger_user,who},obj/gopher,virtual/gopher_read}.lpc` missing `gopher.h`).
- In `/d/home/city/`, a few unbundled secondary destination rooms referenced by optional exits (`mainstreet5`, `bigshipdeck2`, `mast2`, `smallshiphold`, `musicshop/music_shop`, `/d/home/ferry/`, `/d/underdark/`) were likewise omitted from the original DOS archive and left unfabricated.

## Readiness C2 Wave 29 (2026-12-20)
- `play_survey.py --relogin`：`in`（`6` 步，`0` 运行期错误；含历史 `Unused local variable` 编译警告）。
- `play_sweep_lib.py --shapes one`：`0` 行 / `0` findings（`FINAL {}`）。
- `lpc_warnings.py`：`567` 编译通过 / `32` 失败；`179` 条独立警告均为历史 `Unused local variable` 提示，保留原样。
- 结论：clean，无源码改动。

## Zero-Warning Cleanup (2026-12-21)
- `lpc_warnings.py newmoon --fix --rounds 3`：清理 `181` 处未使用局部变量，并将 `global/auto_load.lpc`（`s1`/`s2`）、`std/pub.lpc`（`error`/`food`）、`d/home/city/arena/hall.lpc`（`i`）的 5 处条件编译分支变量移入对应 `#if 0` / `#ifndef AUTOMATIC` / `#ifdef THIS_CODE_REALLY_SUCKS` 块内。
- `lpc_warnings.py` 复测：`567` 编译通过 / `32` 失败，`0` 条独立警告（较前 `179 -> 0`）。
- `play_survey.py --relogin`：`in`（`6` 步，控制台警告 `65 -> 0`，`in:0`）；`play_sweep_lib.py`：`0` findings（`FINAL {}`）。
