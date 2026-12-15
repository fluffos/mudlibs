# spacemud -- porting notes

Source: `gh repo clone limalib/spacemud` (HEAD `f4428ee`, 2026-08-30).
1,786 files under the repo's `lib/` directory (the mudlib root --
`adm/`, `bin/`, `resources/`, and the top-level docs/license files are
project scaffolding, not part of the mudlib, and were not converted).
Slug `spacemud`, number 957, port 40259. Description: "A Space themed
mudlib that uses the LIMA Mudlib without modifying it."

## -1. This lib makes a REAL outbound network connection at boot (Intermud-3), like `imud`

`daemons/imud_d.lpc` (loaded via `data/config/preload`, i.e. every
normal boot, not just on demand) hardcodes a REAL public Intermud-3
router address -- `#define ROUTER "*dalet"` / `#define ROUTER_ADDRESS
"97.107.133.86 8787"` -- and its `create()` calls
`trigger_reconnect("router")` unconditionally, i.e. it attempts a real
outbound `socket_connect()` to a live third-party host on the public
internet the moment the daemon loads, exactly the class of side effect
AGENTS.md §2.3 documents for `imud` (161). Confirmed during this
session's testing: `data/i3_errors` accumulated a real
"not-allowed: Not in allow list for elephant_link" response from the
live router, meaning the connection genuinely succeeded and exchanged
real traffic with the public I3 network (that file was deleted before
committing, along with other session-local runtime-log cruft -- see
the save-state cleanup note near the end of this file). **This means,
like `imud`, `spacemud` should NOT be swept into high-frequency
automated re-boot loops** (long-sit boot watches, round-two/round-
three re-test cron, etc.) the way the rest of this corpus safely can
be -- each boot is a real network event against a real third party
that briefly registers this host's public IP under the mud's name on
the live I3 mudlist. Unlike `imud`, this is NOT the lib's whole
point (Intermud is a minor background feature here, not the point of
the archive), so if this ever becomes a problem for repeated
CI-style testing, commenting out `/daemons/imud_d` in `data/config/
preload` would be the least invasive way to disable it without
touching the daemon's own code.

## 0. Driver build: reuses `~/src/fluffos-lima`, no new worktree needed

This is a THIRD Lima-lineage archive in this collection (after
`libs/lima` and `libs/wilderness`, see AGENTS.md §7.46). Its own
`secure/check_config.c` was diffed line-by-line against both:

- Against `libs/lima`'s `check_config.lpc`: identical flag list, only
  cosmetic string/version differences (this fork's own updated banner
  text and FluffOS-version gate). In particular `#ifdef
  __ARRAY_RESERVED_WORD__ need("#undef ARRAY_RESERVED_WORD")` --
  same requirement as `libs/lima`'s modern fork.
- Against `libs/wilderness`'s check_config (the ~2000-era snapshot
  that needs the OPPOSITE `ARRAY_RESERVED_WORD` direction): different.

Confirmed empirically too: `~/src/fluffos-lima/build-debug/src/
options.autogen.h` already defines `__NO_LIGHT__`/`__NO_ADD_ACTION__`/
`__NO_WIZARDS__`/`__PACKAGE_PARSER__`/`__PACKAGE_CONTRIB__` and
does NOT define `__ARRAY_RESERVED_WORD__`/`__OLD_ED__`/
`__PACKAGE_UIDS__`/`__CAST_CALL_OTHERS__`/`__NO_ENVIRONMENT__`/
`__OLD_RANGE_BEHAVIOR__` -- exactly what this lib's `check_config.lpc`
needs. **No third worktree was built; `config.fluffos` and
`scripts/lpcc_check.sh` both point at
`~/src/fluffos-lima/build-debug/src/{driver,lpcc}`, same as
`libs/lima` itself.** Corpus-wide corroboration: no bare `array`
declarations exist anywhere in this repo (the `ARRAY_RESERVED_WORD`
bug class documented for `libs/wilderness` doesn't apply here -- this
codebase already uses `mixed *` throughout, consistent with being a
modern fork of the same lineage as `libs/lima`, not the old snapshot).

Compile sweep: `LPCC=~/src/fluffos-lima/build-debug/src/lpcc bash
scripts/lpcc_check.sh libs/spacemud/config.fluffos libs/spacemud/work`,
wrapped in `(ulimit -v 8388608; ...)` per the standard memory-heavy-sweep
precaution.

## 1. Conversion

Pure UTF-8 archive already (`iconv -f UTF-8 -t UTF-8` round-tripped
clean on every byte-flagged file; the only non-ASCII bytes found were
genuine multi-byte UTF-8 -- a currency symbol `¤`, `±`, and an accented
`é` in a room description). `scripts/convert_lib.sh` ran with `UTF-8`
as the source encoding (rename + reference-fixup only, no transcode):
1,400 `.c` files renamed to `.lpc`, 112 literal `.c"` references fixed,
10 local angle-bracket `#include`s converted to quotes, 7 files hit by
the `static`->`nosave` sweep.

- **Same `finger_d` extension-missing-duplicate trap as `libs/lima`/
  `libs/wilderness` (AGENTS.md §4.2 item 5)**: `secure/daemons/
  finger_d` (no extension) and `finger_d.c` (renamed to `.lpc`) are
  different content -- the extensionless one has an older,
  single-character multi-user-aware version; `git log` confirms the
  `.c`-suffixed file was touched by real commits (`Reformatted all .c
  files with VS Code for consistency`, `First attempt for multi
  character support in finger`) while the extensionless one hasn't
  been touched since the original `lima_v1_fluffos.zip` import. Driver
  path resolution only ever reaches the extension-bearing file, so the
  bare-named one was dead on any driver, past or present. Deleted.
- **Same `static`->`nosave` false-positive collisions as `libs/lima`/
  `libs/wilderness`, same shared files**: `include/global.h`'s
  `#ifndef __SENSIBLE_MODIFIERS__` compatibility shim (dead code on
  this driver) had its own `static` RHS tokens corrupted to `nosave`;
  reverted for source fidelity. Two more genuine string-literal false
  positives, confirmed by diffing against the pre-conversion raw copy:
  `domains/std/lima/workroom_ob.lpc`'s "a burst of *static* darts"
  (the exact same Lima Bean workroom scene `libs/lima`'s own notes
  flag) and `domains/common/item/ship_nav.lpc`'s "a *static* electronic
  sound" (this one is spacemud's own bespoke content, not shared with
  Lima). Both restored. `std/modules/m_rstview.lpc`'s `decls` array
  literal (a list of LPC declaration keywords used by its own
  source-formatting logic, containing the literal string `"static "`)
  and `domains/omega/room/floor8/n_coffice.lpc`'s "the occasional
  crackle of *static* from [maintenance radios]" were two more real
  string-literal hits, both restored.
- `obj/secure/shell/shellfuncs.lpc`/`shellvars.lpc` were flagged by
  the raw-vs-converted diff heuristic but turned out to already use
  `nosave` natively in the original source (no `static`->`nosave`
  substitution actually happened there) -- a false alarm in the
  detection method, not a real conversion issue.

## 2. §7.46 confirmation: same flags as `libs/lima`, not `libs/wilderness`

See §0 above -- the load-bearing finding of this onboarding's driver
setup. Recorded here too since it's the first concrete confirmation
that AGENTS.md §7.46's "check each `check_config.lpc` individually,
don't assume the direction from a prior lib" advice cuts BOTH ways: a
new archive can also turn out to match an EXISTING worktree exactly,
saving a fresh build.

## 3. Real programming bugs found and fixed (new catalog entries: AGENTS.md §7.166, §7.167)

Full writeups are in AGENTS.md itself (§7.166 and §7.167) since both
are driver-dialect-adjacent bug CLASSES likely to recur in other libs,
not one-off content issues. Summarized here with the spacemud-specific
impact:

1. **`daemons/method_d.lpc` and `daemons/space_d.lpc` both call one of
   their own `check_privilege()`-gated mutators directly from
   `create()`** (AGENTS.md §7.166) -- `check_privilege()`'s design
   requires a real connected `this_user()` at the end of the call
   chain if the object-privilege walk doesn't resolve earlier, which
   never exists at boot. Confirmed via a temporary `debug_message()`
   instrumenting `all_previous_objects()` inside `check_privilege()`:
   the failing stack was exactly `({simul_efun, method_d-or-space_d
   (self), master})`, no user frame. Masked from ordinary boot logs by
   `secure/master.lpc`'s `preload()` wrapping every preload
   `load_object()` in a bare `catch()` -- the thrown `error()` never
   surfaces, it just silently aborts partway through `create()`.
   - `method_d.lpc`: `load_config_from_file()` (which populates the
     `methods` mapping used by `m_complex_exit.lpc`'s `set_method()`
     for door/elevator "go" verbs) called `add_method()`/
     `add_method_equivalents()` directly -- **every single boot, the
     `methods` mapping stayed permanently empty**, and `log/runtime`
     showed `*Cannot set method 'go'. Method is either too ambiguous
     or should be added to METHOD_D` for every complex-exit door and
     elevator in the game (confirmed for `service_hatch`,
     `elevator_door`, and more, all cascading from the same root
     cause). This is a SPACEMUD REGRESSION, not a stock-Lima bug --
     `libs/lima`'s own `method_d.lpc` hardcodes its `methods` mapping
     as a literal (no config-file loading, no `add_method()` calls at
     boot at all), so it never hits this trap; spacemud's author
     rewrote it to load from `/data/config/methods` and introduced the
     always-fails privilege check in the process.
   - `space_d.lpc`: `create()` called `generate_starsystems()`
     directly when `starsystems` was empty -- **the procedural
     universe never got generated on any fresh install.**
   - Fix (both): route the boot-time call through `unguarded(1, ( :
     function, args... : ))`, the SAME mechanism `M_DAEMON_DATA`'s own
     `save_me()`/`restore_me()` already use in this exact codebase for
     this exact "trusted self-action, no live user" scenario. Verified
     live: after the fix, `log/runtime` is empty across a fresh boot
     (no more `Cannot set method`), `data/daemons/space.o` gets a
     real, populated `starsystems` mapping, and `data/daemons/
     method.o` gets a real, populated `methods` mapping -- confirmed
     the door/elevator "go" verb works navigating through the space
     station's maintenance corridors in a live playthrough.
2. **`daemons/crafting_d.lpc`'s `create()` used `materials == ([])`**
   (mapping IDENTITY equality, not value equality -- AGENTS.md §7.167a)
   to decide whether `load_config_from_file()` (which parses
   `/data/config/crafting-materials`, a real, correctly-populated
   config file listing `metal`/`textile`/`plastic`/`mechanic`/etc.
   material categories) needed to run. `([]) == ([])` is `0` on this
   driver (confirmed with an isolated one-file `debug_message()` test
   -- mappings and non-empty arrays compare by reference, only
   zero-length ARRAYS get a lucky pass via a shared-singleton
   optimization). Since `materials` is a saved/restored variable that
   starts genuinely empty (`([])`) on a fresh install, the identity
   check was ALWAYS false and the config never loaded, on ANY boot,
   ever -- **every `set_salvageable()` call anywhere in the codebase
   (every weapon/armor built with `std/modules/m_salvageable.lpc`)
   threw `*Invalid salvage type: X` and aborted that object's
   `setup()` partway through**, for every category (not just
   "textile", which is just the first one any given object happened
   to reference) -- a severe, corpus-wide breakage confirmed via
   `log/runtime` showing the identical error for chainmail, swords,
   `hyperspace_hoodie` (omega's own bespoke armour), and more, all
   cascading from this single root cause. Fixed with `if
   (!sizeof(materials))`, the idiom this SAME codebase already uses
   correctly elsewhere (`space_d.lpc`'s `!sizeof(keys(starsystems))`,
   `method_d.lpc`'s `!sizeof(keys(methods))`). Verified live: a fresh
   `data/daemons/crafting.o` now contains all 9 material categories
   including `textile`, and a live playthrough's `get chainmail
   shirt` + `salvage chainmail shirt` in the armour-tutorial room
   correctly yields "a copper scrap, a lead scrap, and a steel scrap".
   By far the single highest-impact fix this session (fixed the ENTIRE
   crafting/salvage feature, not one item).
3. **`std/modules/m_frame.lpc`'s `first_colour()`/`last_colour()`
   crash on the built-in "none" colour theme** (AGENTS.md §7.167b) --
   a bespoke ASCII-frame colour-theme system spacemud added on top of
   Lima (no stock-Lima equivalent; `include/frame_themes.h` and this
   module's colour-handling functions don't exist in `libs/lima`).
   `explode(hcolours[0], ",")[0]`/`[< 1]` assumed `explode()` always
   returns at least one element, but `hcolours[0]` is legitimately the
   empty string `""` for the built-in `"none"` theme, and `explode("",
   ",")` returns a ZERO-element array on this driver (confirmed with
   an isolated test) -- `[0]`/`[< 1]` then throws `Array index out of
   bounds`. `"none"` is the DEFAULT `frame_colour` for any connection
   whose telnet negotiation doesn't report `xterm`
   (`obj/secure/shell/shellvars.lpc`'s `default_variables()`), i.e.
   any plain/non-MTTS client -- not a misconfiguration, an ordinary
   case. Reproduced live: the raw scriptable test client (which
   doesn't negotiate MTTS) crashed with `*Array index out of bounds`
   in `log/catch` the very first time it pressed `s` (select
   character) in the account menu, corrupting the character-list
   screen (`obj/usermenu/usermenu.lpc`'s `list_chars()`, which builds
   its header row via `last_colour()`). Root-caused by temporarily
   instrumenting `first_colour()` with a `debug_message()` dump of
   `hcolours`/`this_user()->frames_colour()`, then confirming
   `explode("", ",")`'s return shape with an isolated one-file test.
   Fixed by guarding on `sizeof()` of the exploded result before
   indexing, returning an empty colour tag (`""`) when the theme's
   colour string is empty -- matches the evident intent of the `none`
   theme (no colour codes at all). Verified live: after the fix and a
   driver restart, a brand-new character's very first `s` press in
   the account menu renders the character table correctly with no
   crash.
4. **Stale path reference after spacemud's own `domains/std/`
   reorganization**: `domains/std/school/R/object01.lpc`/`object02.lpc`
   (tutorial rooms) still referenced `"/domains/std/map"` in their
   `set_objects()` mappings, but spacemud moved this object (along
   with a whole batch of other generic props -- `backpack`, `candle`,
   `dead_adventurer`, `dock`, `gate`, etc.) into a new `domains/std/
   object/` subdirectory that doesn't exist in stock Lima. Grepped
   every one of the ~19 relocated object basenames against the whole
   tree; `map` was the only one with a stale reference (the others
   were all updated correctly during whatever refactor moved them).
   Fixed both references to `"/domains/std/object/map"`. This is the
   same *shape* of bug AGENTS.md §7.159 already catalogs (a directory
   reorganization leaving one reference pointing at the old location),
   just a different concrete instance.
5. **Two American/British spelling typos in new content**:
   `domains/std/guild/yakitori/armor/uniform.lpc` (a real, new item in
   spacemud's own delivery-guild content) had `inherit ARMOR;` (should
   be `ARMOUR` -- this whole codebase, like stock Lima, consistently
   uses the British spelling: `include/mudlib.h`'s `#define ARMOUR
   "/std/armour"`, `std/armour.lpc`, `set_armour_class()`) and, once
   that was fixed, `set_armor_class(10)` in the same file's `setup()`
   (should be `set_armour_class`, the function `std/modules/
   m_damage_sink.lpc` actually defines). Both are one-off typos in a
   single new file, not a corpus-wide pattern -- grepped the whole
   tree for both `set_armor_class`/`inherit ARMOR\b` and found no
   other instances.
6. **A superfluous, non-existent `#include <menu.h>`** blocked two
   real `omega` items outright: `domains/omega/item/control_terminal.
   lpc` and `communication_panel.lpc` both `#include <menu.h>`, but
   this header doesn't exist anywhere in this repo (`libs/lima` DOES
   ship one, defining just `MENU`/`MENU_ITEM` as aliases for `class
   menu`/`class menu_item`) -- and neither file actually uses `MENU`/
   `MENU_ITEM`/`class menu` anywhere (confirmed by grep: the only
   `MENU`-token hits anywhere near player-facing menu objects like
   `ship_nav_menu.lpc` are inside a COMMENTED-OUT line). A pure
   leftover from development, safe to delete outright rather than
   restore the missing header. This cascaded into 5 more room compile
   failures (`w_hall3`, `maint2`, `maint6`, `maint7`, `maint12`, all of
   which `set_objects()` one of these two items) -- all resolved by
   the same one-line fix per file.
7. **A call to a function that was never implemented anywhere**:
   `domains/common/item/electronic_door.lpc`'s `setup()` called
   `set_strength_vs_override(10 + (random(5) * 10))`, but no such
   function is defined ANYWHERE in the codebase (grepped for
   `vs_override`/`override.*strength` corpus-wide: zero other hits).
   The feature it would gate -- an "override electronics" skill/
   command (`cmds/guild/lfe/override.lpc` calls `ob->override_unlock()`/
   `ob->override_failed()` on lockable/turret objects) -- is ALSO
   entirely unimplemented (no `override_unlock()`/`override_failed()`
   defined anywhere either), confirming this is genuinely unfinished,
   never-completed WIP content, not a typo with an obvious intended
   fix. Per AGENTS.md §7.51's precedent (delete calls to a genuinely
   unavailable, non-invented feature rather than guessing at behavior)
   removed the call with an explanatory comment, rather than inventing
   the missing mechanic. This one call was blocking the ENTIRE
   `electronic_door` object from compiling at all (not just the
   override feature), so removing it restores basic door/lock
   functionality for every electronic door in the game.

## 4. Confirmed pre-existing stock-Lima gaps, left alone (same verdict as `libs/lima`'s own onboarding)

A residual ~23-file tail remains in `lpcc_check.sh` after all of the
above (down from an initial 83). Every remaining failure was diffed
directly against `libs/lima/work`'s equivalent file (where one exists)
or checked against `libs/lima/NOTES.md`'s own documented, deliberately-
unfixed gap list -- confirming these are shared stock-Lima content
issues (or in two cases, structurally-identical variants under a
renamed path), not spacemud regressions, and following the SAME
"content/design judgment, don't touch" verdict `libs/lima`'s own
onboarding already reached:

- `std/behaviour/test.lpc` (`inherit` after a global-variable
  declaration -- illegal on this driver) -- byte-identical to
  `libs/lima`'s own copy, an unreachable scratch/test file with no
  inbound references anywhere.
- `std/modules/m_react.lpc` (used by `domains/std/attic/{beavis,
  butthead}.lpc`) -- a genuine pre-existing type bug (`x++` on a
  string) PLUS a same-line-heredoc-start compile error (fixed
  trivially, matching `libs/lima`'s own `troll.lpc` fix, since it's
  safe and correct regardless) that still doesn't fully resolve the
  file because of a SECOND, deeper heredoc issue (the closing `END;`
  marker isn't at column 0) layered on top of the type bug --
  `libs/lima`'s own copy has the identical unfixed state (confirmed:
  `libs/lima/work/std/modules/m_react.lpc`'s `ret = @END object
  actor;` line is untouched there too) and its own NOTES.md explicitly
  dismisses this as "content archival, not on the core-gameplay
  path" since `beavis`/`butthead` are two easter-egg NPCs, unreferenced
  by anything reachable in either lib.
- `WWW/cgi/{autodoc,mudinfo}.lpc` -- byte-identical to `libs/lima`'s
  own copies (a heredoc-end-not-at-column-0 issue and a `mixed array
  data;` old-style array declaration respectively, both AGENTS.md-
  catalogued classes); `http_d` (the only daemon that would ever load
  these) is commented out in `data/config/preload` in both libs.
- `obj/secure/mailers/{mailer,Mh,standard}.lpc` -- byte-identical
  logic to `libs/lima`'s own copies (a missing `trim_spaces()`
  function plus a "functional using a local variable" driver
  restriction); `libs/lima/NOTES.md` explicitly dismisses fixing this
  as guessing at unwritten behavior rather than a clear typo fix.
- `secure/daemons/ftp_d.lpc` -- byte-identical "functional using a
  local variable" issue to `libs/lima`'s own copy; `ftp_d` isn't in
  either lib's default preload list.
- `contrib/{bboard,marriage,roommaker,transient_effect}/*` -- the
  archive's own `contrib/` (optional/contributed extensions,
  byte-identical to `libs/lima`'s copies for every file checked,
  including `contrib/marriage/finger_d.lpc`'s well-known missing
  `class finger` `spouse` member). `contrib/bboard/news_d.lpc`'s
  runtime `*Permission denied: /data/news/news_d.o` and `contrib/
  board.lpc`'s/`contrib/boards/board.lpc`'s missing inherited files
  (`/open/hiccups/bboard`, `/transient_effect`) confirm this content
  was never fully wired up even in the archive it came from.
- `domains/std/room/labyrinth/0,0.lpc` and `domains/std/room/caves/
  Sloping_Tunnel.lpc` -- not present in `libs/lima` under these exact
  paths, but structurally the same "incomplete tutorial-area content"
  class `libs/lima/NOTES.md` already calls out generically for
  `domains/std/school/`/`domains/std/rooms/{caves,labyrinth}`
  (referencing a nonexistent sibling room / an undefined
  `set_default_exit()` helper respectively) -- i.e. the SAME
  never-finished demo content class, just spacemud's own copy of it.
- `domains/std/object/portable_board.lpc` -- `inherit BOARD_OB;` where
  `BOARD_OB` is never defined as a macro anywhere; byte-identical bug
  to `libs/lima/work/domains/std/objects/portable_board.lpc` (note the
  path itself changed from `objects/` to `object/` in spacemud's own
  reorg, same as the `map.lpc` case in §3.4 above, but this ONE
  reference was never going to resolve either way since the target
  macro doesn't exist in either lib).

## 5. On-sight checklist (§2.2) results

- `secure/master.lpc` has real `load_object()`/`valid_override()`
  implementations (a proper capability-based master, not a from-
  scratch stub) -- no `get_root_uid()`/`get_bb_uid()` (intentional,
  see `libs/lima/NOTES.md`'s architecture writeup: this whole mudlib
  family doesn't use the uid security model at all).
  `valid_override()` already uses the 3-arg signature.
- No hardcoded `MUD_PORT`/`PORTNO`, no `shutdown`/`rm()`/`unlink()` in
  the security daemon outside `valid_*` checks.
- No `private`/`nomask` `command_hook` issues, no bare `array`
  declarations (confirmed corpus-wide, see §0), no `switch { default:
  }` grammar-strictness hits, no `efun::set/query/delete()` legacy-uid
  calls.
- `ed_start()`/`ed_cmd()` used by `trans/cmds/{locate,grep,replace}.lpc`
  -- fine under this build's `#undef OLD_ED` (same as `libs/lima`).

## 6. Playthrough verification

Full registration-to-gameplay round trip run live against
`~/src/fluffos-lima/build-debug/src/driver` via `scripts/mudclient.py`
(a raw scriptable telnet client, more reliable for pacing than
`tmux_mud.sh` for this many sequential prompts):

1. Fresh account registration: name (`Is 'X' correct?` confirmation,
   alphabetic-only name validation confirmed both accept and reject
   paths), password (5+ chars, confirmed twice, mismatch-retry path
   not separately re-tested but code-reviewed), gender/email/real
   name/homepage/referral question sequence (all six matching
   `libs/lima`'s own documented flow).
2. Character creation via the account menu's `c` (spacemud's own
   bespoke `Spacemud User Menu`, not stock Lima's `obj/usermenu/
   usermenu.lpc` menu chrome, though it reuses the same underlying
   `create_char()`/`select_char()` logic): character name, gender
   (1/2/3 numeric menu), race (typed name, both a rejected `1` numeric
   guess and an accepted `human` verified).
3. `s` (select character) -- reproduced the §7.167b crash on the
   FIRST test run (before the `m_frame.lpc` fix was live), then
   re-verified clean on a fresh character after the fix + driver
   restart.
4. `p` (enter game) -- lands in the Grand Hall (Lima's own
   wizard-guild start room; first character gets `AUTO_WIZ`'d per
   Lima's documented, intentional behaviour, exactly as `libs/lima`
   itself does).
5. `look`/`score`/`inventory`/`who` -- all correct (ASCII-art frames
   render properly with a real xterm-negotiating... actually
   NON-negotiating raw client, confirming the `none`-theme fix handles
   the no-colour path correctly end-to-end, not just in isolation).
6. `goto /domains/omega/room/floor1/wakeup_room` (admin teleport, used
   deliberately to reach the space-themed content directly rather than
   walking the whole Lima demo map first) -- lands in "A small recovery
   room" with the space-station framing text and an NPC (Dr. Green).
   `open door` + `south` successfully moves into "North Hallway" (one
   of the `method_d`-gated complex exits -- exercises the §7.166 fix
   live), then further `south`/`south` through two more maintenance
   corridor rooms, all rendering correctly with zero errors in
   `log/runtime`.
7. `goto /domains/std/school/R/chainmail01` (the armour-building
   tutorial room) -- `get chainmail shirt` + `salvage chainmail shirt`
   correctly yields "You salvage a copper scrap, a lead scrap, and a
   steel scrap from the chainmail shirt." (exercises the §7.167a
   crafting_d fix live, end to end).
8. `quit` -- clean, `[announce]` channel correctly broadcasts the
   departure, returns to the account menu (Lima's own quit semantics:
   returns to account menu rather than a full disconnect).

`log/runtime` and `log/catch` are empty after this whole session (the
only entries logged during the WHOLE onboarding process were the ones
diagnosed and fixed above, plus the residual §4 stock-Lima gaps
surfaced by `RST_D`'s own one-time boot-time documentation scan, which
is cosmetic and doesn't affect gameplay).

**Committed save state cleanup**: the verification pass above used a
throwaway account (whose character happened to be the first ever
entered into the game, and so was auto-promoted to admin per
`sw_body.lpc`'s `sw_body_handle_new_logon()` -- admin status is
tracked via `secure_d`'s own persisted `domainlists`/`domains` data,
keyed on account userid, not simply "the very first character ever
created"). Before committing, all of that throwaway account/character/
shell-state data (`data/{links,players,wshells}/*/*.o`) and `secure_d`'s
own accumulated privilege state (`data/secure/{access,access_backup}.o`,
which has no shipped default in the raw archive -- it's entirely
runtime-generated on first boot) were deleted and the driver restarted
clean, then ONE canonical `fluffos`/`Mud12345` account was registered
from scratch through the full flow end to end (confirming, again, that
the §7.167b character-select fix holds and that a truly fresh
`secure_d` state correctly re-grants admin to this first-ever
character) -- matching `libs/lima`'s and `libs/wilderness`'s own
`fluffos` admin-seed convention. The other daemon-level save files
generated during testing (`data/daemons/{crafting,method,space,
messages,damage,help,imud,last_login,rst}.o`, `data/secure/daemons/
user.o`, `data/news/*`, `data/referrals`) carry no player-identifying
data and are the correct, fixed, first-boot-generated state (the
whole point of the §7.166/§7.167a fixes above) -- left in place rather
than deleted.

WASM status: not attempted this session (native-only, matching this
session's scope) -- would need the same `emcmake`-plus-`local_options`
treatment `libs/lima`'s own WASM pass would need, left as future work.

## WASM pass (2026-09-03): lima custom driver, playable

`secure/check_config.lpc`'s flag list is identical to `libs/lima`
(including `#undef ARRAY_RESERVED_WORD`), so this lib reuses the
already-committed `scripts/custom_drivers/lima_swmud/` WASM driver
rather than needing a third worktree. Confirmed live against
`~/src/fluffos-lima/build-wasm/src` via `scripts/wasm_client.js`:

- Shared default WASM driver is the wrong binary for this lib (same
  `check_config` gate as lima). The lima-flavor driver boots clean.
- `/daemons/imud_d` still fails to compile `obj/secure/socket.lpc`
  (`socket_address`/`socket_write` undefined -- no `sockets` package
  in the WASM build). Same graceful preload-skip class as lima; does
  not block boot, login, or play.
- Scripted session: `fluffos` / `Mud12345` → user menu `p` → Grand
  Hall room text → `look` → `score` (Wizard / Level 1 panel) → `quit`
  ("You have left Spacemud.").

`build_site.sh`'s `custom_driver_dir_for()` now maps `spacemud` onto
the lima/swmud custom driver so the live play page does not silently
serve the shared binary. `wasm_status` was already `playable` (the
2026-08-31 site-deploy unblock); this pass is what actually makes
that badge true for the browser.

## §10.7 deep functional test (2026-08-31, round two)

Full continuous playthrough on `~/src/fluffos-lima/build-debug/src/driver`
(admin `fluffos` + a fresh throwaway mortal registration, `Zara`/
`Test12345`, human female, deleted after use), going beyond onboarding's
own bug-fix verification to re-confirm the §7.166/§7.167 fixes hold,
exercise a real economy vendor, real limb-based combat, and a fresh
guild system onboarding hadn't reached at all. Note: **each driver boot
makes a real Intermud-3 network connection** (§-1 above) -- this
session's testing needed 2 boots total (initial + one final fix-
verification/long-sit reboot), not a high-frequency loop.

### Bug found and fixed: joining the only real, wired-up guild in this archive (`yakitori`) always failed with a raw daemon error instead of subscribing the new member to their guild channel

`std/modules/m_guild_master.lpc`'s `guildmsg_welcome()` (run every time
a player successfully joins a guild) unconditionally calls
`CHANNEL_D->cmd_channel(which_guild, "/on")` to auto-subscribe the new
member to that guild's own chat channel -- but `cmd_channel()`'s `/on`
handling only works if the named channel was already registered as one
of `daemons/channel_d.lpc`'s bootstrap `permanent_channels` (the same
list `"wiz"`/`"admin"`/`"gossip"`/etc. are auto-created from at daemon
boot); if not, it just prints `'<name>' does not exist. Use /new to
create it.` and returns -- a message meant to guide a WIZARD manually
creating a brand-new channel, not something an ordinary guild-joining
player should ever see. `"yakitori"` (the delivery guild reachable via
`domains/std/guild/yakitori/room/lead.lpc`'s Mr Nakamura, the ONLY
`M_GUILD_MASTER` instance anywhere in this archive that's actually
placed in a room rather than left as unplaced template content) was
simply missing from that bootstrap list -- confirmed live: every
`Can I join yakitori?` conversation choice printed the raw daemon error
instead of a working channel subscription, for every single joining
player, unconditionally. Root-caused by reading `guildmsg_welcome()`'s
own `CHANNEL_D->cmd_channel()` call, then `daemons/channel/cmd.lpc`'s
`/on` branch (`if (!ci) { printf("... does not exist ..."); return; }`),
then `daemons/channel_d.lpc`'s own `create()`, which auto-creates every
channel in one hardcoded mapping. Fixed by adding `"yakitori":0` to
that mapping (flag `0` = an ordinary, unrestricted channel, matching
`"gossip"`/`"newbie"`, not `CHANNEL_WIZ_ONLY`/`CHANNEL_ADMIN_ONLY` like
`"wiz"`/`"admin"`). This is a one-line missing-config-entry fix
restoring what the guild system's own code already assumes exists,
not an invented feature. Verified live: pre-fix, rejoining the guild
printed `'yakitori' does not exist. Use /new to create it.`; post-fix
(after a fresh driver boot, since `permanent_channels` is itself a
persisted daemon variable that only re-initializes from the hardcoded
default when empty), the identical rejoin correctly printed `You are
now listening to 'yakitori'.`

### Bug found and fixed: two off-by-2 slice bugs in `daemons/guild_d.lpc`'s own directory-scanner "skip the base template file" checks, both permanently broken since they can never match

`load_missions()`/`load_favours()` each scan a guild content directory
for `.lpc` files, skipping the one abstract base-template file that
ships alongside the real per-mission/per-favour subclasses
(`std_mission.lpc`/`std_favour.lpc`, neither of which carries the
`// MISSION:`/`// FAVOUR:` name comment the scanner looks for in every
OTHER file). Both skip-checks compare a fixed-length string SLICE
against the full template filename: `item[ < 14..] == "/std_mission.lpc"`
(a 16-character string) and `item[ < 13..] == "/std_favour.lpc"` (a
15-character string) -- since a slice can never equal a string of a
different length, NEITHER check can ever be true, so the template file
always falls through and gets processed as if it were real content,
missing its required name comment, and printing `Missing '// FAVOUR:'
string for '.../std_favour.lpc'.` / `Missing // MISSION: string for
'.../std_mission.lpc'.` to whatever player happens to trigger `GUILD_D`'s
lazy first load (confirmed live: entering the `yakitori` guild room for
the first time -- the room's own `set_which_guild()` call in
`guild_lead.lpc`'s `setup()` lazily loads `GUILD_D` -- printed the
`FAVOUR` message directly into the room's own text, exactly the kind of
lazily-loaded-daemon failure §10.0's long-sit boot watch exists to
catch, except surfaced here by ordinary room entry instead). Both are
narrow, one-file, mechanical off-by-2 typos (the intended length is the
literal string's own `strlen()`), not a systemic corpus pattern (this
file is the only place either idiom appears) -- fixed by correcting the
slice lengths to 16/15 respectively. Verified live: `update
/daemons/guild_d` (recompile + full reload, re-running `create()`,
hence `load_missions()`/`load_favours()`) produced no output at all
post-fix, versus the pre-fix `Missing '// FAVOUR:' ...` line appearing
immediately on the equivalent recompile beforehand.

### What was tested and confirmed working

- **Fresh mortal registration** (`Zara`, human female): full flow
  (name confirm -> gender menu -> race picker, `list`/`help race`
  available) through to character creation and entering the game --
  **every new character (not just the account's first) is
  automatically granted "guest wizard" status** (`#define AUTO_WIZ` in
  `include/config.h`, confirmed), matching stock Lima's own documented
  demo-mud design (a coding-tutorial mudlib, not a `wilderness`-style
  from-scratch game) -- this is intentional, shipped behavior, not a
  bug, and it means genuine MORTAL death is not reachable for any
  ordinary player in this archive's shipped config (see Death/respawn
  below).
- **Re-confirmed the onboarding-found fixes hold under fresh play**:
  the §7.166 `method_d`/complex-exit fix (`open door` + `south` through
  the maintenance corridors from `wakeup_room` works cleanly, no
  `Cannot set method 'go'` errors); the §7.167a `crafting_d` fix
  (`get chainmail shirt` + `salvage chainmail shirt` in the armour
  tutorial room correctly yields scrap materials); the §7.167b
  `m_frame.lpc` "none"-theme crash fix (the ASCII-frame `score` card
  renders correctly via this session's non-MTTS-negotiating raw
  client, the exact condition that used to crash).
- **Shop/economy, list rendering confirmed, full paid transaction NOT
  reached**: `domains/omega/room/floor3/canteen_area_sw`'s vendor NPC
  (Liam Johnson) correctly lists 7 real menu items with credit pricing
  (`list` command) and correctly refuses a purchase for insufficient
  funds (`buy #1` -> "Sorry, that costs ..., which you don't have!");
  this vendor has no `set_will_buy()` (sell-only), and no admin
  money-grant command or clonable coin-with-setup-args shortcut was
  found in the time available to fund a real purchase (unlike
  `libs/wilderness`, which has a simpler `clone`+`sell`-to-vendor loop
  that this codebase's own vendor doesn't support) -- flagging as
  **budgeted, not fully exercised**, per this project's explicit
  shop/economy fallback.
- **Real combat, limb-based wound system**: no safe-sparring dummy
  exists anywhere in this archive (grepped for the `accept_fight`
  pattern, zero hits, confirmed honestly) -- fought a `large space
  roach` (`domains/omega/mob/space_roach.lpc`, `max_health = 5*size`,
  a small/weak reachable mob) at full admin health. Confirmed the
  limb-targeting damage system works correctly under real, sustained
  combat (individual limb HP tracking, "cannot use $limb anymore"
  disabling, no crash even with torso HP down to 2) and that the
  wizard-death-immunity check fires correctly ("If you were mortal, you
  would now no longer be mortal.") rather than crashing or silently
  no-oping.
- **Guild acquisition, organic path**: `talk to nakamura` -> conversation
  menu -> "Can I join yakitori?" successfully joins (exercises both
  fixes above). No separate admin-shortcut join command was found or
  expected to exist (guild membership is tracked via
  `std/body/guilds.lpc`'s `add_guild()`, invoked here only through the
  guild master's own conversation flow) -- documented honestly rather
  than inventing a shortcut.
- **`quit`, log grep, reconnect after a real gap**: `Zara`'s full
  session (registration -> Grand Hall -> canteen shop -> `quit`)
  reconnected correctly after the driver's final fix-verification
  reboot with full position/state preserved ("You have reconnected.");
  `fluffos`'s own multiple tmux-session reconnects across this whole
  testing session all preserved state (guild membership, health)
  correctly. `work/log/{runtime,catch}` never grew beyond empty for the
  entire session except the two now-fixed daemon `write()` messages
  (neither of which was ever a real `error()`-level crash).
- **Long-sit boot watch (native equivalent of §10.0)**: rebooted fresh
  with both fixes applied, opened one idle raw-socket connection at the
  login-name prompt, sat through a full ~220-second window. Zero growth
  in `work/log/runtime` (nonexistent throughout) and zero unexpected
  entries in `work/log/i3_errors` beyond the already-documented,
  expected `not-allowed: Not in allow list` I3-router response (§-1)
  -- no additional lazily-triggered daemon failures surfaced.
- **Death/respawn**: **not reachable this pass** -- every character in
  this archive's shipped config is auto-granted wizard status (see
  Fresh mortal registration above), and wizards are explicitly immune
  to real death ("If you were mortal, you would now no longer be
  mortal.", confirmed live during the roach fight). Demoting a
  character to true mortal status to force a real death sequence was
  judged out of scope for the time available (would require deciding
  how/whether to alter shipped security-daemon state, not just play the
  game) -- flagged honestly as unreachable-by-design rather than
  silently skipped, distinct from a code bug.

## 深度功能测试（§10.7，2026-10-04）— `#pragma no_warnings` removed, every compile warning fixed

`include/mudlib.h` (every file that includes it) and the three example rooms `domains/std/room/{Attic,Church,wiz_hall}.lpc`
opened with `#pragma no_warnings`. With the pragma gone a scan on the Lima-family driver build
(`~/src/fluffos-lima/build-debug/src/lpcc`) showed 746 distinct diagnostics (1377 of 1400 files compile). Now: 22, all
errors, in the 23 files that still do not compile; **0 warnings**.

The same four root causes as `libs/swmud` (KB 04 §6.10; this lib is the older Lima base, so most module variables are
public rather than private):
- `lpc_warnings.py spacemud --fix` (69 `varargs`, 44 bare returns, 109 unused locals, 2 escapes) and
  `lpc_fix_unused_init.py` did the mechanical classes.
- **Dependencies a module brings along.** `m_npcscript` inherited `M_ACTIONS`, which every conversation, accountant and
  vendor NPC already has (`canteen_sales`, `alexia_novak`, `doc_williams`): it declares `start_actions()` and
  `stop_actions()` instead, and `robert` (which had nothing else) inherits `M_ACTIONS` itself. `m_assistance`
  inherited `M_MESSAGES`, which `ADVERSARY` has: a prototype for `targetted_action()`. Leaves that listed a module twice
  or that their base already provides lost the extra line (`zara_nebulon` had `M_ACTIONS` twice, the omega `greeter`
  after `M_CONVERSATION`, `delivery_boy` `M_ASSISTANCE` twice, `hint_token`, `radio`, `material_spawner` and `loot_chest`
  `M_GRAMMAR`).
- **Names that met in one class**, renamed on the module side with a prefix: `base` (`m_exit`, `m_complex_exit`,
  `room/exits`, `m_exit_obj` -- the 13 vehicle and furniture classes under `non_room`), `default_desc`, `fluid_disturb`,
  `spell.lpc`'s `skill_used`/`magic_skill_used` (`COMBAT_SPELL` inherits `SPELL` and `M_DAMAGE_SOURCE`),
  `m_throwable`'s `skill_used`, `m_drinkable`'s `taste_action`, `m_blockexits`' `env` and `move_hook`, `m_wander`'s
  `move_hook`, `m_npcscript`'s `debug`, `m_mdview`'s `keywords`, `m_conversation`'s `stats` (a table of stat names that
  met the real `stats` of every adversary), the behaviour cluster's `queue`, the adversary's `no_heals`, `frames.lpc`'s
  `colours` and `test_dummy`'s `target`; `guild_d` lost a dead duplicate of `guild_favours`.
- **155 `F() inherited from both A and B` overlaps** in 67 leaves are named (`lpc_name_winner.py`; its block went inside
  `body.lpc`'s `#ifdef USE_GUILDS` and was moved out by hand: the tool does not look at preprocessor nesting). Twelve
  of those leaves had one small `mudlib_setup()` replace a real one, so they ran without it: the three omega mobs
  (`adversary` + `m_wander`: no combat config), `aria_voss`, `alexia_novak`, `canteen_cleaner` (`living`), `bank_accountant`
  (`adversary`) and the four food leaves plus `decay_food` (`food` + `m_decay`: `m_edible`'s setup). They call every real
  setup now, in inherit order.
- `body/cmd.lpc`'s `nomask do_game_command` moved to a wrapper in `std/body.lpc` (it collides with `M_ACTIONS`);
  `do_smell()` and `do_listen()` answer `1` in the base room, the spaceship and `swamp1` like the yakitori rooms and the
  `smell` verb expect; `npcship.lpc`'s `stat_me()` returns the ship map (the `stat` command prints a returned string and
  said "No information available" after the map was written); nine `?:` that returned a string or `1` are `if`/`return`;
  `(: "say Are you Mr. Stevens?" :)` and `(: "<res>" :)` are plain strings (`add_pattern()` and `evaluate()` take them);
  `do_effect`, `update_ansi` and `string x...` rest parameters agree with their definitions; nine files' local fixes were carried from
  `libs/swmud` with `lpc_twin_port.py adopt`.

Live on a pristine tree with the Lima driver as `fluffos`/`Mud12345` (the character-select menu takes `p`): `look`, `score`,
`history`, and clones of `bank_accountant`, `lunar_lurker`, `hamburger`, `backpack`, `greeter` (Kimby Watson, who
greets), `water`, `alexia_novak`. Not mine, seen on the way: cloning `delivery_boy` stops in `m_guild_member.lpc:79`
(`foreach` over an unset array, the same at HEAD); `m_damage_source.lpc`'s `query_magic_skill_used()` returns
`skill_used` and writes it from the magic one.

Left: the 23 files that do not compile -- the CGI scripts, the two `contrib` boards (`set_in_room_desc()` takes a string),
the marriage `finger` pair (a `finger` class without `spouse`), `m_react.lpc`, `portable_board.lpc`, a cave room
(`set_default_exit()`), the mailer (`trim_spaces`), `ftp_d.lpc` and `std/behaviour/test.lpc`.

## 2026-10-04 (later) — two deleted locals declared again

`scripts/lpc_audit_removed_locals.py` over the warning sweep found two locals that the unused-variable pass had deleted
although an inactive branch reads them: `cmds/player/hp.lpc` `string shield;` (read under `#ifdef LIMB_SHIELDS` and
`#if ADVANCEMENT_STYLE == ADVANCEMENT_RIFTS`; declared again under `#if defined(LIMB_SHIELDS) || ADVANCEMENT_STYLE ==
ADVANCEMENT_RIFTS`) and `secure/user/login.lpc` `string *foo;` (inside `#ifdef WELCOME_DIR`). A build that turns either
option on compiles again. The scan is unchanged: 1377 files compile, 23 do not, 22 diagnostics, 0 warnings.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 here-document block(s) repaired (0 with the terminator glued to the last text line, 1 with it indented), so `End of file in text block` no longer hides the room or object behind them: `std/modules/m_react.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-04）— paths named in another case

The archive comes from a case-insensitive host: files are stored as `BAGUA0.lpc`, `longjing.C`, `d/SHAOLIN/`, the code names them in lower
case (`__DIR__ "bagua0"`, `"tea/longjing"`, `"/d/shaolin/..."`), so the rooms, NPCs and items behind them could not be loaded (a `.C` file is
not an `.lpc` file; KB 03 §4.5). `scripts/lpc_case_paths.py --convert --apply spacemud`: 1 file(s) renamed to lower case (`.C` -> `.lpc`,
`.H` -> `.h`) and 0 path reference(s) in 0 file(s) rewritten to the new spelling; 0 skipped, 0 ambiguous. Load check of the 0 objects that were renamed, edited or name a renamed path (HEAD against the working tree, an object is the same under any spelling of its path): 0 PASS -> 0 PASS, 0 that loaded before fail now, 0 more load.

1 files moved (1 `.lpc`); mostly under `domains/std/room` (1). A rescan with `scripts/lpc_warnings.py spacemud` is still due: the renamed files are compiled for the first time.

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 43 sites in 17 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value); `x op= <float>` converted the float before the operation (zeroing `x` for a factor below 1) and is now `x = to_int(x op ...)`: `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/daemons/loot_d.lpc`（`count *=`）, `/std/modules/m_durability.lpc`（`current_max_dura *=`）. Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).
- 2026-10-14 (same rescan, by hand; this lib needs the Lima-configured driver, so its scan uses `~/src/fluffos-lima/build-debug/src/lpcc`):
  - `daemons/space_d.lpc` `dist_color()` computed `max -= min - 0.01` into an `int` and then `distances[to_int(floor(dist / max * 11))]`. With an int `max` that is an integer division, so the index was 0 or 11, and 11 is past the end of the 11-colour table. A float `span = max - min + 0.01` restores the gradient.
  - The lima fixes apply here too:
    - `daemons/loot_d.lpc`: `count *= level / 16.0` gave no loot below level 16;
    - `std/adversary/condition.lpc`: the drunk stance penalty 1.2 was an int;
    - `std/container.lpc` and `std/fluid.lpc`: masses were held in ints.
  - **Gameplay-visible:** the star map's distance colours, low-level loot, the drunk penalty, and the capacity check for light items.
  - The 18 changed objects load, with no regressions.

- 2026-10-14: `std/behaviour/test.lpc` declared `string s` above its `inherit` (`Illegal to inherit after defining global variables`); the declaration now follows the inherit (`scripts/lpc_fix_inherit_order.py`). Checked with the Lima-configured lpcc: no regressions.

## 深度功能测试（2026-10-21，play 扫描）：以第一个注册的管理员跑 160 个命令，控制台一条已记录的

用 lima 专用驱动启动，注册流程（姓名、`y`、密码两遍、`male`、邮箱、真名、主页、来源问题）之后菜单里 `c` 创建角色（姓名、性别 `1`、种族 `human`），`s` 选中，`p` 进游戏；`scripts/play_sweep_lib.py spacemud --no-boot --account NAME:Test1234`：158 行，17 条发现，控制台一条：`mail` 载入 `/obj/secure/mailers/mailer.lpc` 时 `Undefined variable 'trim_spaces'` 和 “Illegal to use local variable in a functional”，就是上面记录的与 `libs/lima` 相同的邮件程序问题（整个仓库没有 `trim_spaces`），没有改。其余是 `needed-escape` 和一条 `stuck-reconnect`。

## Remaining constant assignments used as conditions (2026-10-27, KB 06 §7.290 Also)

`usermenu` `dec = "y"` in a yes/y chain and `m_set` `if (set = "")` became `==` (`lpc_fix_cond_assign.py`; KB 06 §7.290 Also).


## 深度功能测试（2026-11-09，hiccups/bboard 薄别名 §6.15）

`contrib/bboard/exampleboard` 继承缺失的 `/open/hiccups/bboard`；本体在同目录 `contrib/bboard/bboard`（Hiccups@RoE）。薄别名 `open/hiccups/bboard.lpc` → `inherit "/contrib/bboard/bboard"`。证明（LIMA 系专用 lpcc）：HEAD 1 PASS / 2 FAIL → 树 3 PASS（bboard / exampleboard / 别名）。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug（`fluffos-lima` 驱动），归档端口 40259。`scripts/play_login.py` 注册并执行 `look`/`quit`，驱动 stdout 与 `debug.log` 无新增错误/警告。本轮无新编程缺陷。

## Wave 6 邮件系统 `trim_spaces` 修复与全扫验证（2026-12-15，`fluffos-lima`）

- 基线以 `$HOME/src/fluffos-lima/build-debug/src/{driver,lpcc}` 实测：登录注册 `21` 步 / 重登 `3` 步均 `0` 报错，`combat` `5` 候选/`2` 战/`0` find，`walk` `2` 房/`3` 步/`0` find；但 `mail` 命令及 `lpcc` 在 `obj/secure/mailers/mailer.lpc:174,179` 因 `Undefined variable 'trim_spaces'` 报错并触发第 179 行 functional 级联错误。经排查，`fluffos-lima` 内置了 `trim()` efun（本库 `std/grid_server.lpc` 与 `std/modules/m_react.lpc` 已直接使用 `( : trim:)`）。
- 修复 `obj/secure/mailers/mailer.lpc:174,179`（保持 LF 行尾）：将两处 `( : trim_spaces:)` 改为 `( : trim:)`。
- 验证：`fluffos-lima lpcc` 复扫 `1,381` 编译 / `20` 失败（error 文件 `11 → 10`，`mailer.lpc` 干净编译），**`0` real warnings**；修改后 `play_sweep_lib.py spacemud --shapes quick` 实测 `162` 动词 `632` 行共 `39` findings（`38 needed-escape` + `1 stuck-reconnect` 在 `news` 订阅提示），`mail` 正常进入提示并可退出，**`0` console / `0` screen**。
