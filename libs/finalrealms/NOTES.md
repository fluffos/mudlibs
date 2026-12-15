# Final Realms -- porting notes

Source: `git clone https://github.com/quixadhal/fr` (commit `16308bd`, cloned
2026-08-25). Slug `finalrealms`, number 168, port 40216. Mudlib root is the
clone's `mudlib/` subdirectory (`mudos/` alongside it is a bundled v21.7b21
MudOS driver source tree, ignored -- this project uses its own driver).
Original repo history stops in 1998 (`git log -1` on the clone shows a
1998-11-10 commit date), making this the oldest-vintage lib onboarded this
session -- a genuine late-generation classic MudOS mudlib (not a CD-driver
codebase like `genesis`), so the compat gap with FluffOS was narrower than
`genesis`'s in kind (no `&operator`/`@` composition, no uid:euid string-pair
model) but the archive itself had more incidental bitrot/lost-content gaps.

## 1. Conversion

`scripts/convert_lib.sh` on `raw/mudlib` -> `work`: all-ASCII source (0
lossy conversions except 4 pre-existing corrupted bytes in two duplicate
`ave8.c` files and two already-empty `intermud.o` save files), 3273 files
renamed `.c`->`.lpc`, 2933 literal `.c"` references fixed, 6 local
angle-bracket includes converted to quotes, 7 files `static`->`nosave`.

## 2. Compile-time driver-compat fixes

- **`switch` with only `default:`** (AGENTS.md §6.3): `secure/simul_efun/
  mud_long_name.lpc`'s `switch (mud_name()) { default: ... }` -- collapsed
  to a plain `return`.
- **`status` as a legacy type keyword**: this MudOS-era codebase uses
  `status` (an old LPmud alias for `int`, signalling boolean intent) as a
  return/parameter type throughout -- FluffOS has no such type at all, so
  every use was a hard "unexpected L_IDENTIFIER" parse error. Swept
  `\bstatus\b` -> `int` across the 16 files that used it as a genuine type
  (verified none of the ~90 other `status` hits repo-wide are type
  positions -- the rest are English prose in comments/strings/identifier
  substrings like `"ansi-status"`, left untouched).
- **`add_item()`/`add_feel()` declared `string`, called with an array**:
  `std/room.lpc`'s `add_item(string str, string desc)` and `std/senses.lpc`'s
  `add_feel(string feel, string feel_desc)` were both declared narrower than
  the type their own bodies actually branch on (`setup_item()`/`feels[]`
  handling already used `pointerp()`/`mixed` internally) -- 1200+ and 190+
  call sites respectively pass `({"a","b"})`-style arrays (the documented
  "give many items the same description" idiom). Widened both to `mixed`.
  `add_feel()` specifically had a pre-existing internal inconsistency: its
  own forward declaration already said `mixed`, only the definition said
  `string`.
- **Missing base case for the `int_query_static_auto_load`/
  `query_dynamic_auto_load`/`init_static_arg`/`init_dynamic_arg` `::`-chain**:
  `obj/weapon.lpc`, `obj/armour.lpc`, `std/chest.lpc`, `obj/label.lpc` each
  define these and call `::`-qualified versions of themselves to walk up to
  a parent's saved state, but no ancestor anywhere in this codebase ever
  defined a base case -- "Unable to find the inherited function". Added
  no-op/empty-mapping terminators to `std/item.lpc` (the common ancestor).
- **`condition::create()` calling a function that doesn't exist**:
  `obj/weapon.lpc`/`obj/armour.lpc`'s `create()` both call
  `condition::create()`, but `std/basic/condition.lpc` never defined one.
  Added a no-op `create()` there.
- **2-arg integer `exp(base, exp)` power function**: `obj/weapon.lpc`'s
  `set_value()` calls `exp(2, enchant-1)` expecting this codebase's own
  historical integer-power helper (`std/basic.old/misc.lpc`'s `int exp(int
  x, int y)`, "added by dank Feb 23, 93") -- but that file is in the dead
  `.old` tree, not part of the live inherit chain, and this driver's real
  `exp()` efun is the 1-arg float natural exponential. Added a small
  `private int int_pow(int x, int y)` helper directly in `obj/weapon.lpc`
  (the only live call site) rather than reviving the dead file.
- **`lowest_cond` used but never declared**: `obj/weapon.lpc`'s and
  `obj/armour.lpc`'s `query_dynamic_auto_load()`/`init_dynamic_arg()` both
  read/write a `lowest_cond` global that was never declared anywhere in
  either file -- "Undefined variable". Declared `int lowest_cond;` in both
  (342 downstream call sites across 133 weapon/armour-derived files were
  affected by the `obj/weapon.lpc` half alone).
- **Missing `ROOM`/other path macros in several newbie-zone `path.h`
  headers**: `d/newbie/grads/rooms/path.h` and its `cave1/` sibling never
  defined `ROOM` (every other zone's `path.h` does, e.g. `d/newbie/elf/
  rooms/path.h`) even though `add_exit(...)` calls in that zone's rooms use
  it; `d/newbie/new_halfelf/rooms/path.h` had `ROOMS` but not `ROOM`
  (`guild.lpc`/`shop.lpc` use the singular). `d/newbie/grads/npcs/` and
  `d/newbie/grads/temp/` had no `path.h` at all ("Cannot #include path.h"),
  as did `d/newbie/newelf/` (top level) and `d/newbie/newelf/npcs/`. Added/
  extended `path.h` in each, mirroring the sibling that already had one;
  `grads/npcs/wizard.lpc`'s `OBJ+"fr_arrow_learnable.lpc"` clone target
  doesn't exist anywhere in this archive (lost content, not this port's
  doing) -- `OBJ` itself still needed a definition to compile, so it's
  pointed at this zone's own (currently nonexistent) `obj/` directory,
  matching the convention other zones' path.h files use; the clone simply
  fails gracefully at runtime exactly as it would have upstream.
- **Missing per-domain `log/` directories**: `secure/master/error_handler.
  lpc` computes `"/d/"+domain+"/log/debug.err"` for any uncaught error
  inside domain code, but NONE of the four domains (`mudlib`, `vehicle`,
  `newbie`, `heaven`) shipped a `log/` directory (`newbie` had a `logs/`,
  plural, which doesn't match) -- every domain-code runtime error crashed
  the error handler ITSELF while trying to log the original error
  ("Wrong permissions for opening file ... for append", "No such file or
  directory"), masking the real error behind a secondary one. This is a
  previously-documented "lpcc-vs-live-driver artifact" pattern for this
  project, but it also affects a REAL boot (any domain-code runtime error,
  not just lpcc), so it's a genuine structural gap, not just a sweep
  artifact. Created `d/{mudlib,vehicle,newbie,heaven}/log/` (with
  `.gitkeep`).
- **`d/heaven/heaven/*` rooms inherit `/std/room` directly instead of
  `/std/shield_room`**: every admin-zone room in this directory (`ave1`
  through `ave16`, `admin2`, `admin3`, `entry`, `ntower1`, `palace1`,
  `palace2`) calls `shield_it(SHIELD, ...)` in `init()`, but `shield_it()`
  is only defined in `/std/shield_room.lpc` (itself a thin wrapper around
  `/std/room`) -- a pre-existing content bug (wrong base class), not
  something this port introduced, but compile-blocking regardless. Swapped
  the `inherit` in the 19 live files (`room/admin/heaven.nothere/*` has an
  identical-looking but entirely unreferenced duplicate set -- see \S4 --
  left untouched).
- **`std/newbieguild.lpc`'s `reset()` crashing every newbie-guild room**:
  `clone_object("/obj/misc/board")` can return 0 (confirmed under `lpcc`'s
  isolated single-object test harness, a previously-documented artifact of
  that harness lacking a real preload/euid context), and the following
  `board->set_datafile(...)` then hard-errors on `call_other()` against
  `int(0)`, taking down every `/std/newbieguild`-derived room's `create()`
  (~20 live guild rooms across the newbie zones). Guarded with `if
  (board)`.
- **`std/pub.lpc`'s `create()` crashing every tavern**: unconditionally
  calls `BAR_TRACKER->add_bar(...)` where `BAR_TRACKER` is `/d/aprior/
  guilds/bard/tools/bar_tracker.lpc` -- the "aprior" bard-guild domain
  never shipped anywhere in this archive (lost content), so this crashed
  `create()` for all 20+ live `/std/pub`-derived taverns with
  "call_other() couldn't find object". Wrapped in `catch()` so the
  (already-lost) songster-quest bar tracking silently no-ops.
- **`protected private` (multiple access modifiers)**: `secure/crerem/
  remote.lpc`'s `eventProcess()` declared both `protected` and `private`
  together -- every sibling function in the same file uses `protected`
  alone; dropped the redundant `private`. This file IS in the live
  preload list (`master.o`'s saved `preload` array includes `/secure/
  crerem/remote`), so this one mattered for a real boot, unlike most of
  the daemon-directory syntax errors found during the sweep (see \S4).
- **`query_ed_mode()`/`ed_start()`/`ed_cmd()` not available in this driver
  build**: this codebase's editor glue (`global/prompt.lpc`, `global/
  process_input.lpc`, `global/new_ed.lpc`) was written against FluffOS's
  "new" ed API (`ed_start`/`ed_cmd`/`query_ed_mode`, declared in `packages/
  core/core.spec`'s `#else` branch), but **this project's compiled driver
  binary was built with `OLD_ED` defined** (confirmed via `nm` on the
  driver: `f_ed()` is present, `f_ed_start()`/`f_ed_cmd()`/
  `f_query_ed_mode()` are not) -- meaning only the older single-efun `ed()`
  API is actually available. This broke compilation of `global/player.lpc`
  itself (`new_ed.lpc`/`process_input.lpc` are `#include`-fragments into
  it, not separate objects), which would have meant **no player could
  connect at all** -- easily the most severe single gap found in this
  port. Fixed in three parts:
  - `secure/simul_efun/query_ed_mode.lpc` (new): a simul_efun using the
    `in_edit(object)` efun (which IS available in this build) to
    approximate `query_ed_mode()` -- returns `0` while genuinely editing,
    `-1` otherwise. Loses the driver's finer sub-states (the `-2` "more"
    pagination prompt, per-line insert-mode prompts) but preserves the one
    behavior actually load-bearing across the codebase: the `!= -1` gate
    that routes input to the editor instead of normal commands.
  - `global/new_ed.lpc`'s `begin_editing()` rewritten against the real
    `ed(fname, exitfn_string, restricted)` efun. `ed()`'s exit-function
    argument is a plain string (a function *name*), not a closure, so a
    new `__ed_exit_dispatch()` entry point was added as that name, which
    then invokes the actual `function` closure callers already pass
    (preserving every existing caller's API, e.g. `global/line_ed.lpc`'s
    `(: editor_finish_ed :)`). One convenience lost: the original used
    `ed_cmd("$a")` right after starting to drop mortals/empty-file edits
    straight into insert mode; there's no LPC-level way to feed the
    just-started real `ed()` session a synthetic command, so editing now
    always starts at ed's normal command prompt. Low-severity: `ed` is
    documented in `global/line_ed.lpc` as an explicit opt-in advanced
    editor ("Please do not set your editor to ed unless you know what you
    are doing"), not the default player editing experience (that's a
    separate, unaffected pure-LPC "menu"/"command" editor in the same
    file).
  - `global/process_input.lpc`'s `ed_cmd()` call site (the branch that
    forwarded raw input to an in-progress ed session) neutralized to a
    defensive error message -- under the real `ed()` efun the driver
    handles an entire editing session internally (this apply isn't even
    invoked while genuinely editing), so this branch can't actually fire
    in practice, but it still needed to compile.
- **`secure/gods.lpc`/`secure/lords.lpc` missing `query_gods()`/
  `query_lords()`**: `secure/master.lpc`'s `create2()` calls
  `"/secure/gods.lpc"->query_gods() + "/secure/lords.lpc"->query_lords()`
  on every boot to build the `gods` array that `query_lord()`/
  `high_programmer()` (the mud's core admin-permission checks) test
  against -- but neither file ever defined those functions (only an
  unrelated per-name flavour-text lookup, `query_boo()`). This silently
  broke every `query_lord()`/`high_programmer()` check mud-wide (a
  `call_other()` to an undefined function returns 0, not an array, so
  `gods` never gained any entries). The boot banner itself instructs new
  installs to log in as `god`/`god` as the first admin, and the archive's
  shipped `players/g/god.o` already carries `creator 1` and inherits
  `/global/god.lpc` (a real, working god-rank player object) independent
  of this bug, which is why testing as `god` didn't immediately surface
  it -- but `promote`, `update all to <domain>`, and everything else
  gated on `query_lord()` for accounts *other* than the pre-blessed `god`
  were all silently broken. Added `query_gods() { return ({ "god",
  "fluffos" }); }` (this project's admin account, see the README) and
  `query_lords() { return ({ }); }` (no lord names survive anywhere in
  this archive -- the commented-out example in `lords.lpc` is template
  text, not lost content).
- **`secure/master.o`'s saved `preload`/`call_out_preload` arrays used
  literal `.c` paths**: `/global/thane.c`, `/global/patron.c`, `/global/
  god.c`, `/net/intermud3/intermud.c`, `/global/do_chat.c`, `/net/
  who_server.c` -- `convert_lib.sh`'s literal-`.c`-reference fixup only
  scans `.lpc`/`.h` *source*, not `.o` save-file *data*, so these six
  preload entries (saved player/master state, not code) were missed and
  failed to load every boot ("call_other() couldn't find object") --
  caught by `master.lpc`'s own `catch()` around each `preload()` call, so
  non-fatal, but meant the thane/patron/god persona objects, Intermud-3,
  do_chat, and the who-server never actually preloaded. Stripped the
  stray `.c` suffix from all six entries directly in `secure/master.o`.
  A handful of individual shop rooms' own save files (`d/newbie/*/rooms/
  shop.o` and similar, 6 files found via `grep -rl` for a quoted `.c`
  string in `*.o`) have the same class of stale reference in their
  saved-inventory item paths -- much lower-impact (per-room shop stock,
  not the boot-critical preload chain) and left unfixed given the time
  budget; flagged here for anyone doing deeper content testing later.

## 3. Compile-sweep summary

`scripts/lpcc_check.sh` against the full 3273-file tree: started at 0/3273
(master/simul_efun themselves failed to compile -- the `status`-type and
switch-only-default bugs above), reached 2400/3273 (73%) passing after the
fixes above. The remaining ~870 failures break down as:

- **Dead/unreferenced legacy content** (verified via repo-wide `grep` for
  any live reference before excluding, same methodology as `genesis`'s
  \S10): `releasefiles/` (a ~60-file backup snapshot of `secure/`, `d/
  mudlib`, `d/newbie`, `d/heaven`, `w/` duplicating already-live content
  byte-for-byte where diffed, referenced from nowhere live); every `*.old`
  directory and `*/old/*` path (`std/basic.old`, `cmds/creator.old`, `net/
  old`, `std/room/old`, etc.); `std/living/{dankequip,divstuff,baldy}/`
  (three complete, mutually-exclusive alternate equip/skills
  implementations -- the live one is the extensionless `std/living/
  living.lpc`, confirmed via `obj/monster.lpc`'s actual `inherit`, and
  zero files outside these three directories reference any of them);
  `std/adnd/` (an alternate D&D-stats race system, zero live references);
  `net/daemon/` (gopher/www/mail-queue/remote-post internet daemons --
  absent from both `preload` and `call_out_preload` in `master.o`, and
  zero live references outside `net/old/udp/`, itself already dead);
  `room/admin/heaven.nothere/` (a `d/heaven/heaven/`-shaped duplicate,
  the "nothere" name matching its actual status -- zero live references).
- **Template/fragment files, not standalone compilation units** (same
  category `genesis`'s \S10 documented): `std/creator/workroom{,2}.lpc`
  and `std/dom/{master,common,loader}.lpc` are `read_file()`d as raw text
  by `secure/master/create_dom_creator.lpc` and written out per-new-
  wizard/domain with a `#define` prepended -- never compiled at their own
  path (`std/dom/{com,domain_mas}.lpc` are unreferenced older variants of
  the same idea, dead per the point above). 95 files across 17 aggregators
  (`secure/master.lpc`, `secure/simul_efun.lpc`, `global/player.lpc`,
  `net/intermud3/services.lpc`, and others) are `#include`d as text
  fragments into their aggregator and compile fine as part of it but lack
  standalone context in a flat per-file sweep.
- **A repeatable `lpcc`-harness-only artifact, not a real bug**: `obj/
  monster.lpc`'s `set_level()` -> `init_command("init_race")` ->
  `call_out("do_command", 0, ...)` -> `command("init_race")` chain issues
  a delay-0 `call_out` on every single monster's `create()`. A real
  driver's event loop actually executes each pending `call_out` between
  object loads (unwinding the nesting depth); `lpcc --batch` loads
  hundreds of monster objects back-to-back in one continuous process with
  no event-loop yielding, so the nesting depth accumulates *across
  unrelated objects* until it trips the driver's hard 1000-level nesting
  cap ("Nesting call_out(0) level limit exceeded"). Confirmed via the
  per-domain `d/newbie/log/debug.err` this session's \S2 log-directory fix
  made visible for the first time -- every affected NPC shows the
  identical 7-frame trace, and the live driver boot (\S5) shows zero such
  errors across the full registration/play test. This is the same
  documented "lpcc-vs-live-driver artifact" class as \S2's log-directory
  point and `genesis`'s \S10 -- explains the large majority of the
  `d/newbie/*/npcs/*` and `*/monsters/*` "Fail to load object" entries
  with no visible compile error.
- **A handful of genuinely broken string literals**: `d/newbie/half-elf/
  newroomss/{F5,v5}.lpc` and a couple of siblings have literal stray `\`
  characters outside any string ("Illegal character '\\'") -- looks like
  archive-era authoring/transcription corruption in this one small
  subdirectory (~10 files), not something introduced by this port. Left
  as a documented content gap rather than hand-reconstructing each
  string.
- The remainder is ordinary individual room/NPC content bugs (a broken
  `int as[NUM_AS]` array-size declaration in the already-dead `std/adnd/`,
  isolated `Undefined function`s for guild-specific verbs like
  `add_main_skill`/`ChangeAbilityScore` in the dead skills variants, etc.)
  -- logged here as scope, not fixed exhaustively, per this project's
  standing "programming bugs only, not content" rule; deeper content
  testing can revisit `libs/finalrealms/lpcc_fail.log` if desired.

## 4. Boot and play test

Booted `~/src/fluffos/build-debug/src/driver config.fluffos` (memory-capped
per this project's own past-incident precaution) repeatedly; zero compile
errors on every boot after the fixes above, `Initializations complete.` and
accepting connections on 40216 every time.

Verified via a raw Python socket client (this project's established
method), end to end:

- **Existing account** (`god`/`god`, shipped in the archive with `creator
  1` already saved): logs in, lands in `/room/entryroom`, `look`/`score`/
  `quit` all produce correct output, clean save on quit.
- **Brand-new character registration** (name -> confirm -> password ->
  confirm password -> gender -> race selection): a fresh name registers
  all the way through `become human` into the actual game world (the
  "Entry Hall"), `look`/`score`/`inventory`/`quit` all correct. Name
  validation is real and was hit live during testing (max 11 chars, min 3,
  letters only -- no digits).
- **Wizard command access**: `promote <name>` (run as `god`, itself only
  possible after the \S2 `gods.lpc` fix) and `update <path>` (the
  canonical ACL check, exercising both read and compile permission) both
  verified working for the project's admin account.

Zero uncaught runtime errors logged anywhere (`log/errors/*.err`,
`d/{mudlib,vehicle,newbie,heaven}/log/debug.err`) across this whole
session's boots and play-testing.

## WASM status update (2026-08-25, another session)

Promoted `wasm_status` from `""` to `playable`. Hit a genuine, real
(non-test-artifact) bug: `secure/login.lpc`'s `logon()` has a hardcoded
`if(uptime() < 20) { ... refuse connection ... }` startup-grace gate.
This project's own WASM deployment boots a fresh in-browser instance
per visitor, so EVERY real player would hit this on EVERY page load
(not just an admin reconnecting moments after a manual reboot, which
is what the check is actually for) -- per AGENTS.md's standing policy
on legacy connection-time gates, bypassed for loopback:
`query_ip_number(this_object()) != "127.0.0.1" && uptime() < 20`
(current WASM builds correctly report `127.0.0.1`, confirmed via
AGENTS.md's own IP-format section).

Once past that, booted and played clean: login as `god`/`god`, `look`
and `score` both producing correct output matching native testing.
Also found (documented, not fixed -- non-blocking, same class as
`ds386`'s optional network tools): `/net/identd.lpc` (an ident-protocol
lookup daemon) fails to compile on connection due to `socket_error()`/
`socket_address()` being undefined (no `sockets` package on this
driver build) -- caught gracefully, game continues normally, not on
the boot/login/play path. `quit` wasn't recaptured in this WASM
transcript but is already verified clean under native testing above
and untouched by either fix.

## 5. Deep functional test (round two, 2026-08-27)

First full §10.7 round-two pass on this lib (confirmed via grep: no prior
`深度功能测试`/dated round-two heading existed). One continuous session,
English-named test characters per this lib's own naming convention
(`quillfrost`, `brackenfell`, plus throwaway `testerbrave`/`brytewind`
during earlier diagnosis -- all four deleted from `players/` before this
commit, keeping only the seeded `god` account). Booted
`~/src/fluffos/build-debug/src/driver config.fluffos` repeatedly via a raw
Python socket client; killed each instance by exact PID when done.

**Newbie help read first**: `help advance` (skill-training syntax) and
`help fighter` (guild locations/requirements) -- confirmed guild training
(`advance <skill>`) is gated on physically being inside a guild hall, not
available from the open newbie zone, matching the help text's own
"Location: various" framing; not a bug, just meant travel wasn't budgeted
this pass (see "not reached" list at the end).

Six real, confirmed, and fixed bugs, found in this order:

### 5.1 `room/raceroom.lpc`: every new character of every race was funneled into a generic admin/coding-school hub instead of their own race's fully-built starting room, and permanently got zero starting equipment

`do_become()`'s success branch had `startplace = "/room/entryroom.lpc";`
(with the ORIGINAL, correct `me->move("/room/start/"+race);` commented out
immediately above it) followed unconditionally by
`startplace->add_equipment();`. `/room/entryroom.lpc` (an
FR:Illumitech-branded admin/mudlib-coding-instruction hub, exits only to a
meeting-room and post office) never defines `add_equipment()`, so that
call_other silently no-op'd -- and since `entryroom.lpc` has NO exit into
any of the 12 fully-built `d/newbie/<race>/` zones this project's own
onboarding notes describe, EVERY new character was also permanently cut
off from all of that content. `room/start/<race>.lpc` (all 12 races have
one) is a real, still-fully-implemented starting room with its own
`add_equipment()` (or, for drow/duergar, `add_clone()` calls directly in
`setup()`) AND a real exit into that race's own newbie zone -- confirmed
this predates the port (byte-identical in `raw/mudlib/room/raceroom.c`),
not something this project's conversion introduced. **Fix**: restored
`startplace = "/room/start/"+race;` (this project's usual
scope: a hardcoded override + wrong call_other target defeating an
already-fully-implemented feature, not a content/design call -- the
original commented-out line proves the intended behavior). Verified live:
a fresh `human` character now lands in "Human entry room" (a real cottage
room with `leave`/`south`/`west` exits, `leave` reaching
`d/newbie/human/rooms/t05.lpc`) instead of the generic hall, `look`
correctly shows "Torch. Cloak. Dagger." lying on the floor, and `get
all`/`i` correctly picks them up ("Carrying: Dagger. Cloak. Two Torches."
-- the extra torch is leftover from repeat testing in the same shared
room instance, not a bug).

### 5.2 `obj/misc/torch.lpc`: a broken comment (`/` where `/*` was meant) hard-failed this file's compile, silently breaking every race's starting-equipment torch (and any other torch clone) project-wide

Line 43: `/ Will try add_action` (missing the second `*`) -- a genuine
pre-existing archive bug (confirmed present in `raw/mudlib`), not a
porting artifact; it was already a known FAIL in this lib's own
`lpcc_fail.log` from onboarding but wasn't reachable/prioritized then.
This is exactly why 5.1's `add_equipment()` fix alone wasn't enough: even
with routing fixed, `clone_object("/baseobs/misc/torch")` (called from
EVERY race's `add_equipment()`) returned 0, throwing "Bad argument 1 to
EFUN call_other()" the moment it tried `boo->move(this_object())` on the
failed clone. **Fix**: restored the missing `*`. Same missing-star typo
also found and fixed in `obj/misc/book.lpc` (6 sites, an otherwise
unreferenced/dead file, fixed for completeness), `d/heaven/heaven/
meeting.lpc`, and `room/admin/site_control.lpc` (reachable via
`d/heaven/heaven/admin3.lpc`) -- a corpus-wide `grep -n '); / [a-z]'`
sweep found no further live instances. Added as new AGENTS.md §7.146
(a genuinely new bug class, not covered by any existing entry). Verified
live: `update /baseobs/misc/torch` now compiles clean; the full 5.1
equipment flow above is the live end-to-end proof.

### 5.3 `global/player.lpc` `heart_beat()`: an abrupt disconnect crashed with an uncaught runtime error on every single heartbeat tick, forever (or until a delayed self-quit eventually finished) -- AGENTS.md §7.130, new confirmed instance with an added nuance

The old inline idle-kick `else` block had been commented out at some point
in this codebase's history, but the comment's own boundaries left
`last_command = time() - query_idle(this_object());` stranded INSIDE the
`if (!interactive(this_object()))` branch instead of removing/relocating
it -- an interactive-only efun called unconditionally on a path already
known to be non-interactive. Reproduced live via a genuine abrupt TCP
close (no `quit` sent): `log/errors/no_object.err` immediately began
accumulating "*Bad argument 1 to interactive() Expected: object Got: 0."
entries (see 5.3a below for why it's `interactive()`, not `query_idle()`,
in the final fixed version) roughly once per heart_beat tick, indefinitely
-- this project's own scattered leftover test-character disconnects from
earlier in this exact session had already been silently spamming this
error the whole time before it was noticed. **Fix**: guard with
`interactive(this_object())`, matching AGENTS.md §7.130's established
pattern exactly.

**5.3a -- second-order crash the naive §7.130 fix exposed**: guarding with
only `interactive(this_object())` was not sufficient here. This lib's
`quit()` calls `really_quit()` SYNCHRONOUSLY (immediate `dest_me()`) for a
non-fighting player, so the vulnerable line can be reached in the SAME
heart_beat() tick as the object's own destruction -- and `this_object()`
reads back as literal `int 0` once already destructed, so `interactive(0)`
itself THROWS rather than returning false, reproducing an equivalent
crash one line downstream. **Fix**: added an `objectp()` guard ahead of
`interactive()`. Verified live: a fresh abrupt-disconnect repro, left
running across a 20+ second wait (multiple heartbeat ticks), produced
zero further errors, and the netdead body was confirmed reaped (`who`
correctly shows only currently-connected players, the disconnected body
no longer lingers). Extended AGENTS.md §7.130 with this nuance.

### 5.4 `baseobs/monsters/healer.lpc` / ~20 race raiserooms: the entire death/resurrection ("raise") mechanic was silently broken for every race except the one using this NPC base's own default name -- new AGENTS.md §7.144

`healer.lpc`'s `setup()` unconditionally self-named via `set_name("james")`
at clone time; `/obj/monster.lpc`'s `set_name()` is a one-shot setter
(no-ops once `name` is already non-default). ~20 per-race raiseroom files
clone this SAME base object once as a persistent "nurse" NPC and then try
`helper->set_name(<real name>)` in their own `reset()` (e.g.
`d/newbie/human/rooms/v05.lpc` renames it to "june") -- every such rename
was a complete no-op, so `find_match(nurs, this_object())`/`find_living()`
lookups keyed on the intended name permanently failed, even though the
NPC was visibly present under that display name (`set_short()` isn't
gated the same way). Root-caused live via `debug_message()` tracing
(`log_file()` would have needed elevated euid this room's object doesn't
have -- see AGENTS.md §7.129's own note on this exact gotcha). Confirmed
via grep: 20 raiserooms across the whole newbie-zone corpus clone
`baseobs/monsters/healer.lpc`; at least 12 rename it to something other
than "james" (`d/newbie/newliz/rooms/raiserm.lpc`, `newelf/rooms/
raiseroom.lpc`, `newken/rooms/raiseroom.lpc`, `elf/rooms/raiseroom.lpc`,
`human/rooms/v05.lpc`, `half-elf/rooms/castle/d1.lpc`, `dwarf/{newrooms/
raiserm28,rooms/raiserm25}.lpc`, `new_halfelf/rooms/h1.lpc`, `guests/
rooms/raiseroom.lpc`, `lizard/rooms/raiserm.lpc`, `halfling/rooms/
raiseroom.lpc`) and were all affected. **Fix**: removed the self-naming
`set_name("james")` call from `healer.lpc`'s own `setup()`; the one caller
that relies on the "james" default without ever renaming it
(`std/raiseroom.lpc`'s `do_raise()`, which clones a disposable, never-
looked-up-by-name temporary priest) now explicitly calls
`priest->set_name("james")` itself. Verified live end-to-end on the human
zone: a test character (`quillfrost`) was killed by the "june" NPC, walked
(as a ghost) to the raiseroom, and `raise me` now correctly runs the full
sequence -- "The healer raises his hands...", "You reappear in a more
solid form.", "Saving...", the full nurse/priest dialogue -- and a
subsequent `score` shows the character alive again with real HP. Before
the fix, `raise me` produced zero output and left the character
permanently dead.

### 5.5 Five race-zone shops: `buy`/`sell` were completely dead (silent no-ops) because a broken "is the shopkeeper here" pre-check was wired as a direct verb override instead of through the base class's own dedicated hook -- new AGENTS.md §7.145

`std/shop.lpc` (the shared shop base) exposes `set_open_condition(mixed)`
specifically so a subclass can gate `buy()`/`sell()`/`list()`/`value()`/
`browse()` (all of which check it internally via `test_open()`) on a
custom precondition. `d/newbie/human/rooms/v02.lpc` (and 4 siblings:
`newelf/rooms/shop.lpc`, `newliz/rooms/shop.lpc`, `newken/rooms/
shop.lpc`, `halfling/rooms/shop.lpc`) each wrote a `do_check()` matching
that exact 0/1 contract, with the correct `set_open_condition("do_check")`
call sitting right there in `setup()` -- but COMMENTED OUT, replaced with
`add_action("do_check","buy"); add_action("do_check","sell");` in
`init()`. Since a subclass's own `init()` registrations are tried before
an inherited base class's same-verb registration, `do_check()` always won
and, since it `return(1)`s unconditionally whenever the shopkeeper is
merely present, completely swallowed every `buy`/`sell` (silent success,
nothing exchanged) -- `std/shop.lpc`'s real `buy()`/`sell()` never ran at
all. `d/newbie/half-elf/rooms/town/b3.lpc` has the identical broken shape
but already fully commented out (dead, unreachable) -- left untouched.
Root-caused live via `debug_message()` tracing after noticing `list`
worked (not registered via the broken `do_check` at all) while `buy`/
`sell`/`value` all produced zero output. **Fix**: deleted the shadowing
`add_action` pair, restored the commented-out `set_open_condition
("do_check")` call, in all 5 live-affected files.

**5.5a -- second, independent bug this one was hiding behind**:
`newelf/rooms/shop.lpc`'s `do_check()` checked `present("Old woman")`, but
this room's actual shopkeeper NPC (`chars/geldon.lpc`) is named "geldon"
-- a copy-paste leftover from the generic "Old woman" shop template used
elsewhere. Fixed the string to match. `newliz/rooms/shop.lpc` and
`newken/rooms/shop.lpc` clone/reference a shopkeeper NPC that doesn't
actually exist in this archive at all (`d/newbie/newliz/npcs/woman.lpc`
is missing; `newken/rooms/shop.lpc` never clones anyone) -- a genuine,
pre-existing missing-NPC CONTENT gap, left untouched per this project's
scope (documented with a code comment at each site); both shops will now
correctly and honestly report "shopkeeper not present" instead of
silently doing nothing, which is the right outcome for a real content
gap.

**5.5b -- a second, ALSO independent case-sensitivity bug, found only
after 5.5's fix made it newly visible**: `v02.lpc`'s (and the other
"Old woman" shops') `present("Old woman")` used the NPC's capitalized
DISPLAY name (`set_short()`), not its actual lowercase `id()`/`name`
(`set_name("old woman")`) -- `id()` on this driver
(`std/basic/id.lpc`) is a plain case-sensitive `==` compare, so even after
5.5's dispatch fix, EVERY shop command (including `list`/`value`/`browse`,
which don't go through `do_check` directly but do share the `test_open()`
gate) reported "shop closed" until this string was lowercased to match.
Fixed in `v02.lpc` and `halfling/rooms/shop.lpc` (the two live shops using
the real "old woman" NPC). Verified live, full end-to-end transaction on
`d/newbie/human/rooms/v02.lpc` (admin-granted test funds via `call
adjust_money(50,"silver") @brackenfell`): `list` shows real stock,
`buy torch` -> "You buy a Torch for 7 copper coins." with correct
inventory/purse updates, `value torch` -> "The Torch is valued at 5 copper
coins.", `sell torch` -> "You sell a Torch for 5 copper coins." with
correct purse update. Before either fix: all four silently did nothing.

### Observed, NOT fixed -- native `add_action`-registered command failures are silently swallowed somewhere in this lib's custom command-queue dispatch, distinct from and not fully root-caused

While diagnosing 5.4/5.5, repeatedly observed that when a command
registered via a NATIVE `add_action()` call (not a `cmds/`-directory file
dispatched through `CMD_HANDLER`) fails its own internal check and calls
`notify_fail("...")` before `return 0` (e.g. `raise bob` with no such
target, `value`/`sell` for an item not carried), NEITHER that
`notify_fail()` message NOR the driver's generic default fail message
displays at all -- total silence, no crash, nothing in any error log.
Meanwhile `notify_fail()`-based failures on `cmds/`-directory commands
(`cmds/player/kill.lpc`'s "Alas, your etherealness has little effect..."
when dead) display correctly. Traced as far as confirming
`std/living/action_queue.lpc`'s custom per-tick dispatcher (`command(
curr_act)`, called from `aq_add()`/`action_check()` rather than the
driver's own top-level `process_user_command()`) is the architecture
involved, and that this driver's own C source (`parse_command()` /
`user_parser()` / `notify_no_command()`) SHOULD still display either
message given how `command_giver` is threaded through `save_command_giver()`/
`restore_command_giver()` around the raw `command()` efun -- but could not
pin down why it empirically doesn't, within this pass's time budget.
**Does not block real functionality**: every SUCCESS path through this
same native-`add_action` mechanism (5.4/5.5's fixes, `kill`'s actual
attack) displays its own output correctly; this is specifically about
missing FEEDBACK TEXT on certain failure paths, not a functional
blocker. Documented here rather than guessed at or "fixed" blind, per
this project's own standing policy -- flagged for whoever next does a
deep dive on this lib (or a driver-level `command()`/`command_giver`
investigation) to pick up.

### Standing cross-cutting patterns checked systematically (grep + targeted live tests)

- **§7.121** (float arithmetic in a declared-`int` economy function): the
  entire money system (`obj/handlers/money_handler.lpc`,
  `std/shop.lpc`'s `scaled_value()`/`PAY_RATES`) is pure integer
  arithmetic throughout -- confirmed clean, no float anywhere in the
  currency path.
- **§8.3a** (`private` command-dispatch/callback function silently
  demoted once inherited): a script cross-referencing every
  `add_action("fn", "verb")` target against a `private`-declared
  function of the same name in the same file found zero matches --
  confirmed clean (this codebase doesn't use a single central
  `private nomask command_hook` idiom at all).
- **§7.112** (NPC `init()` unconditionally scheduling a `call_out()`
  chain with no re-entry guard): found 18 files with `init()`+`call_out`,
  all are simple one-shot "greeting" messages (a duplicate on reconnect
  would at most double-print a greeting line), none matches the
  death/reincarnation multi-stage state-corruption shape this pattern
  is about -- confirmed not applicable here (this lib's own death flow
  uses a completely different, NPC-command-driven `raise`/`do_raising()`
  mechanism, see 5.4).
- **§7.118** (`.c`->`.lpc` filename-slice arithmetic): grepped for both
  the hardcoded-offset-slice shape and the `+".c"` literal-concatenation
  variant -- zero hits, confirmed clean.
- **§7.122** (autoload/class-item duplication on reconnect): grepped for
  `query_auto_load`/`auto_load`/`compute_autoload_array`-style
  mechanisms -- none exist in this archive at all (no TMI-2/Nightmare-
  style reload-on-login system); confirmed not applicable.
- **§7.123** (bare file-scope `IDENT = (...)` statement): grepped for
  the shape corpus-wide -- zero real instances (the one syntactic match,
  `net/intermud3/cmds/tell.lpc`'s `morse()`, is a normal local-variable
  assignment inside a function, not file scope).
- **§7.126** (stale pre-`.c`-to-`.lpc` extension in `.o` save data):
  this project's own onboarding NOTES.md (§2) already flagged this
  exact gap in a handful of individual shop `.o` save files as a
  known, deliberately-deferred, low-impact item -- re-confirmed still
  present and still low-impact (per-room shop inventory, not the boot
  path); not re-investigated further this pass, no new instances found
  beyond what onboarding already documented.
- **§7.129** (`tell_room()` wrapper forwarding omitted `exclude` as
  literal `0`): `secure/simul_efun/modified_efuns.lpc`'s `tell_room()`
  uses `event()` (a `call_other`-based dispatcher), not the strict
  `message()` efun -- confirmed a structurally different, safe
  mechanism; `event_say()`'s own `pointerp(avoid)`/`avoid ==
  this_object()` guard already handles a bare `0` correctly.
- **§7.130**: confirmed instance, see 5.3/5.3a above.
- **§7.131** (`find_living()`/`find_player()` needing `set_living_name()`
  registration): confirmed ALREADY correctly called, twice
  (`global/player.lpc`'s `start_player()` and `set_name()`) --
  not the bug shape here (though a structurally adjacent bug, §7.144,
  was found and is new).
- **§7.132** (`map()`-over-mapping wrong-argument binding): grepped for
  the shape -- zero hits, this codebase doesn't appear to use `map()`
  over mappings in a way that would trigger this.
- **§7.133** (classic-driver `remove_interactive()` never bridged to
  this driver's real `net_dead()` apply): this lib's disconnect handling
  is inline in `heart_beat()` (the §7.130 shape, not a separate
  `net_dead()`/`remove_interactive()` split) -- confirmed not
  applicable, no dead `remove_interactive()` doc-comment/mechanism
  found anywhere.
- **§7.134/§7.135** (lazy-init/empty-accumulator guard missing):
  confirmed instance, see the new AGENTS.md §7.134 addendum
  (`obj/handlers/align_tracker.lpc`).
- **§7.136** (command-soul stripping with no re-grant path): not
  applicable -- this codebase's command architecture (native
  `add_action` everywhere, `soul_commands()` etc. called unconditionally
  from `start_player()`) doesn't use a race-content-gated soul-granting
  design at all.
- **§7.141** (MudOS-era `replace_program()` fold crashing on a pending-
  replace closure creation): FOUND a live instance of the fold itself
  (`std/room.lpc`'s `create()`, identical `replaceable()`+
  `inherit_list()`+`sizeof==1` shape) -- but traced its ENTIRE class
  hierarchy (`std/basic/{light,property,cute_look,desc}.lpc`,
  `std/senses.lpc`, `std/add_clone.lpc`) and found zero closure/function-
  pointer creation anywhere in it, unlike the `dsI` precedent's
  `eventHearTalk()` filter closure. Live-tested directly: `say`/`ask` in
  a genuinely trivial (`inherit "/std/room"` only) room within the first
  ~160 seconds of a fresh boot (squarely inside the vulnerable window)
  produced zero "pending replace_program()" errors. Left the fold in
  place -- confirmed-clean, not a live bug in this codebase, per this
  project's "verify empirically before fixing a pattern-matched bug"
  policy; documented here rather than removed speculatively.
- **§7.143** (`force_me()`+`add_action` NPC self-dispatch failing for
  room-`reset()`-spawned NPCs): `force_me()` is never called anywhere in
  this entire archive -- confirmed not applicable, the mechanism this
  pattern depends on doesn't exist here.

### Combat, quit/reconnect, shop -- what was and wasn't reached live

- **Combat**: no dedicated safe-sparring mechanism exists in this
  archive (no "dummy"/"practice" NPC found anywhere) -- used a genuinely
  weak wild newbie-zone monster instead (`d/newbie/human/monsters/
  cat.lpc`, level 3-6, `set_wimpy(10)`) per the methodology's documented
  fallback. A level-0 character (1 max HP) died to it almost
  immediately -- confirmed this is intended difficulty (help text
  explicitly frames level 0 as needing guild training before real
  combat), not a bug. A second combat test (`kill june`, an NPC with
  real HP) played out a full multi-round fight to death and back through
  a full resurrection (5.4).
- **Skill/guild training**: `advance <skill>` confirmed gated on
  physical guild-hall presence (matches `help advance`/`help fighter`);
  not reached live this pass (would require travel this session's time
  budget didn't cover) -- documented here as explicitly unverified-live
  rather than silently skipped.
- **Quit / debug.log / reconnect**: this lib has no `debug.log` at all
  (its own error handler, `secure/master/error_handler.lpc`, routes
  everything to `log/errors/<domain>.err` instead -- the `debug.log`
  write path is explicitly commented out there); checked `log/errors/*`
  after every `quit` throughout this pass, not just once. `quit` while
  dead (a ghost, mid-testing) was confirmed to correctly persist across
  a real reconnect after a wall-clock gap -- reconnecting showed the
  same disembodied-spirit state rather than silently reviving or
  corrupting the character.
- **Shop/economy**: fully reached and live-tested end-to-end, see 5.5.
- **Death/respawn**: fully reached and live-tested end-to-end, see 5.4.

Six files' fixes verified via targeted `lpcc` single-file/room compiles
plus full native driver boots (repeated ~13 times across this session,
each killed by exact PID); zero compile regressions, zero new runtime
errors in `log/errors/*` across the final clean boot's full test replay.
Throwaway test characters (`testerbrave`, `brytewind`, `quillfrost`,
`brackenfell`) deleted from `players/` before commit; only the seeded
`god` account's own incidental save-state drift (last-login timestamp,
playtime) and normal daemon/shop aggregate-stat drift (`save/
timekeeper.o`, `d/newbie/human/rooms/v02.o`'s sales counters, a
freshly-created `save/death.o` from this session's first-ever kills)
were left as ordinary collateral of live testing, matching this
project's usual convention.

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 3 line(s) in 3 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— 主控 domain_file("/")

驱动的 mudlib_stats 包在主控载入时调用一次 `domain_file("/")`，要求返回字符串。本库 `secure/master/creator_file.lpc` 的 `domain_file()` 在 `creator_file()` 没有答案时返回 0，"/" 正是这种情况，所以每次启动都打印 `domain_file() in the master file does not work, using bb_ui as fallback` 一行，网页版每位访客的终端里都看得到（`author_file(<主控文件>)` 本来就返回 root uid，不报警）。现在 `domain_file()` 对 "/" 直接返回 `get_bb_uid()`，正是驱动缺省时用的值。其他路径不变：创作者的 `ls` 和 ftpd 直接调用 `master()->domain_file()`，返回 0 时显示 "Root"，所以没有把 0 一律改成字符串（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比，主控载入段只少了这一行。

## 深度功能测试（§10.7，2026-10-06）— 技能等级每次登录都丢失（KB 06 §7.233）

`std/skills.lpc`（技能控制器）声明了存档变量 `skills`（技能树，`create()` 里由 `STD_SKILLS` 生成），`std/living/skills.lpc` 继承它，又声明了自己的存档变量 `skills`（玩家的技能等级）。于是玩家存档里有两行 `skills`；`restore_object()` 按变量名找第一个匹配的变量（继承链最深最早的那个），两行都写进控制器的技能树，玩家自己的技能等级被清成 0。实测（只含被跟踪文件的树，`god` 登录）：`exec` 给 `str` 加 5 级，`query_skill("str")` 为 5，存档第二行 `skills ({"str",5,0,({}),})`，退出再登录后为 0。控制器的三个变量（`skills`、`reg_skills`、`stat_bonus`，都在 `create()` 里重建，没有任何代码保存它们）改为 `nosave`：存档里只剩玩家的技能等级，旧存档的两行都写进等级变量、后一行为准。复测：`dex` 加 3 级，退出再登录后仍为 3。档案里所有玩家存档的技能等级都是空的，与此相符。

## 深度功能测试（§10.7，2026-10-06）— 编译警告

命令文件在第一次使用时才编译，编译警告直接打印到玩家屏幕上（如 `look.lpc` 的 `Number of arguments to 'cmd' disagrees`），所以警告就是玩家看得到的问题。

1. `scripts/lpc_warnings.py finalrealms --fix`：13 个 `nosave` 函数改 `protected`，补 213 处 `varargs`（包括 192 个两参数 `cmd()` 覆盖三参数基类的情形），4 处缺返回值的 `return;`，删 454 个未用局部变量；`lpc_audit_removed_locals.py` 复核 725 个，0 个需要处理。
2. 同名变量（KB 04 §6.10，都是 `nosave`，不涉及存档）：`global/more_file.lpc` 与 `more_string.lpc` 各有一套分页状态（`fsize`、`topl`、`fname`、`stat_line`、`last_search`、`finish_func`），前者改 `mf_` 前缀；`std/living/equip.lpc` 的私有 `worn_ac` 只被置 0（查询走 `wear.lpc` 的那份），改名 `equip_worn_ac`；技能控制器的树改名 `skill_tree`（上一节已改为 `nosave`）；`global/wiz_communicate.lpc` 未使用的 `my_file_name` 改名；`global/pweath.lpc`（个人天气）的昼夜标志 `light` 与 `std/basic/light` 的光照值同名，改名 `daylight`。
3. `net/daemon/http` 的 `protected private` 改为 `private`（FluffOS 不允许两个访问修饰），现在可以编译。`global/events.lpc` 注释掉的旧 `fix_string` 结尾行里的 `/*` 去掉（只留关闭的 `*/`）。
4. 启动警告 202 → 0，错误 0。改动的 `.lpc` 在只含被跟踪文件的树里 HEAD 与新版各编一次：352 → 353 通过，无回退。实测 `god` 登录，`look`、`score`、`i`、`who` 屏幕上不再出现编译警告，技能等级退出再登录后保留。本库未经 §9 格式化，本次也不格式化。
5. `std/index.lpc`（手册索引）与 `net/daemon/remotepost.lpc` 里还有 12 处 `private protected`（早期把 `static` 一律换成 `protected` 时，`private static` 变成了两个访问修饰），整个文件编译不过：函数改为 `private`，变量改为 `private nosave`（即原来 `private static` 的意思）。`remotepost` 现在可以编译；`std/index` 编译通过但载入时另有问题，未处理。

## 深度功能测试（§10.7，2026-10-06）— 巫师 `man` 命令

巫师命令 `man` 一直回答「It appears that the manual page displayer is broken.」，三处原因：
1. `std/index`（文档索引，`obj/handlers/man` 继承它）和 `obj/menu`（翻页显示器）都 `inherit "/std/basic/wildcard.lpc"`，而原始存档里这个文件只在 `std/basic.old/` 下。两个对象都载入失败。改为继承 `/std/basic.old/wildcard.lpc`。
2. 索引在 `create()` 后用 `call_out("sort_manual_dirs", 2)` 分批建立，而 `sort_manual_dirs()` 是 `private`：继承它的 `obj/handlers/man` 里看不见，驱动拒绝这个 call_out（`apply() with insufficient permission ... sort_manual_dirs ... needs: private, has: hidden`，KB 07 §8.3），索引永远停在「the system is currently loading」。改 `protected`。
3. `obj/menu` 一个没用的局部变量 `is_directory`：警告会在第一次 `man` 时直接打到巫师屏幕上，删去。
验证（临时副本，新进程）：`fluffos` 登录，`man write_file` 显示 `efuns/filesystem/write_file` 的说明。登录时 `secure/login` 对 `global/creator` 调 `set_name()` 被拒（该函数是 `protected`，原 MudOS 版是 `static`，同样不能被外部调用；名字随后由存档恢复时设置），是原样行为，未改。


## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 2 处比较、2 处去后缀（如 `std/remote.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

## 深度功能测试（§10.7，2026-10-10）— 基础类里的重复全局变量

分块扫描器重新整库扫描，还有 1565 条 `Redeclaration of global variable`（634 个文件），根源在四个基础类。这些警告在物件第一次被复制时打印（武器、护甲、怪物都不在预载里，所以启动时看不到）。
- `obj/weapon.lpc`、`obj/armour.lpc` 继承了 `std/item`，又直接继承一次 `std/basic/condition`，而 `std/item` 已经继承了它：每件武器、护甲带着两份 `cond`/`max_cond`，外加五个 `inherited from both` 警告。删去第二次继承；两处 `condition::cond_string()` 改为 `item::cond_string()`（经 item 找到同一个函数；`item.lpc` 里那个返回 0 的 `cond_string()` 其实在 `/* Bah. ... */` 注释里，从未生效），两处空的 `condition::create()` 调用删去。
- `obj/armour.lpc` 自己声明了两次 `armour_ac`（第 40 行的 `nosave` 那份在所有函数之前就被第二份遮住，从未被用到），`armour_type` 又与 `std/item.lpc` 的同名：删去前者，`armour_type` 改用 item 的那份（护甲上没有任何地方调用 `set_armour_type()`，行为不变）。
- `obj/monster.lpc` 的 `level` 与 `std/living/living.lpc` 的同名（living 里只声明不用）：怪物改用 living 的那份。
- `std/living/mon_actions.lpc` 的触发表 `spells` 与 `global/spells.lpc` 的法术表同名：前者改名 `trigger_spells`（只在本文件里用）。
四个基础类加上继承它们的 458 个物件，HEAD 与工作树各载入一次：408 -> 408 通过，无回退；这批文件里的重复声明警告 1164 -> 22。剩下的 22 条来自三个叶子文件：`d/newbie/gnome/npcs/clones/cave_rat*.lpc` 为了 `death()` 回调又继承了 `/std/actions`（它继承 `/std/room`），而注册回调的 `add_triggered_action()` 早已被注释成空函数；`npcs/king*.lpc` 继承的 `respond_give` 有自己的 `value`。未改。

- 2026-10-10（续）：`scripts/lpc_fix_return_types.py` 改正 4 处返回类型/原型与基类或定义不符（`int reset()`/`init()` 改 `void` 等）；改动的 5 个文件 HEAD 与工作树载入 2 -> 2，无回退，警告 7 -> 2。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查

- `obj/weapons/ranged/shoot.lpc`、`throw.lpc`、`throwold.lpc`：`me, him, ammo = 0;` 是逗号表达式，只清掉最后一个变量，`me`/`him` 一直留着上一次的射手和目标；`create()` 里的 `me, him = ({ })` 还把数组赋给 object 变量。改成 `me = him = ammo = 0;`（共 15 处）。
- `std/living/dankequip/stats.lpc` `set_extra_bonus()`：switch 缺 `break`，设攻击加成时会顺带覆盖防御加成；`default : 0;` 是空语句。补 `break`。
- `d/newbie/human/monsters/bandicoo.lpc`：`":snarls."` 那一行写在战斗喊话数组外面（落成无副作用的表达式），挪回数组里。
- 5 个对象 HEAD 与工作区都能载入，无回退。
- `std/actions.lpc`（NPC 回调混入：`death()`/`do_pick_up()`/`pub_brawl()`）自己 `inherit "/std/room"`。两只地底大老鼠 `inherit "/obj/monster"; inherit "/std/actions";`，后继承者胜出，于是 `create`/`init`/`id`/`short`/`dest_me`/`add_alias` 全用了房间的版本：`cave_rat` 载入时在房间的 create 流程里出错，`cave_rat2` 的 `add_alias("rat")` 撞上房间两参数的出口别名，连编译都过不去。混入只用 `previous_object()` 和 efun，删掉对房间的继承（KB 06 §7.239 变体）。
- `d/newbie/gnome/npcs/clones/cave_rat2.lpc` 是矮人区同名 NPC 的拷贝，`MISC + "bread.lpc"` 在地精区指向不存在的文件；改成矮人区真实的 `/d/newbie/dwarf/misc/bread.lpc`。修后两只老鼠 clone 出来都是 living、等级 4、create/init 来自 `/obj/monster`。

## Deep test (§10.7, 2026-10-12): compile warnings, final pass

Warnings in files that compile: 59 -> 0 (`lpc_warnings.py` rescan; 2461 -> 2469 files compile, and no file gained an error). Part of this was ported back from ninetears (`lpc_twin_port.py adopt ninetears finalrealms`, 12 twin files: `#undef` before the `standard.h` macros redefined in `net/` daemons and `gopher.h`/`newudp.h`, `stalker.lpc`'s `start_player`, `nameserver.lpc`, `quest_handler.lpc` comment, unused locals).

Real bugs:
- **Insects had human bodies.** `baseobs/races/insect.lpc` redeclared `race_size`, `limbs` and `bits`. Its `setup()` wrote `race_size = 1` and the six-legged `bits` table into the leaf's own copies, while `query_race_size()` and `query_bits()` in `std/races/standard.lpc` read the base copies: the race reported size 4 and the standard humanoid body parts. The leaf declarations are gone. `strange.lpc` had the same duplicate `bits`, but it overrides every accessor, so removing it changes nothing.
- **The Cathedral of Lawful Evil never loaded.** `room/sacrifice/le_grimbrand5.lpc` inherited both `/std/raiseroom` (room through `collect`) and `/std/sacroom` (room). With two copies of `/std/room`, the compile failed with `Illegal to redefine 'nomask' function 'query_dest_dir'`. Its `::init()` could only reach raiseroom's `init()`, and it never calls `set_god_here()`. Everything in the room (the plaque, `raise`, the account commands, `heal`) belongs to the raise service, so the `sacroom` inherit was dropped and the room now loads (KB 06 §7.240 shape). In ninetears the same two rooms also fail on other errors, so they were left alone there.
- `d/vehicle/airplane.lpc` used a global `name` as scratch space for the pilot's name. That shadowed `std/object`'s `name`. It is renamed `pilot_name`.
- `cmds/creator/dest.lpc` redeclared `wiz_cmd_base`'s `discard_obj`/`dest_obj`/`objn`/`majd`. The base `dest()` and the command's own `ask_dest()` kept separate state. Both now use the base copy.

Behaviour-preserving cleanups: `void` overrides where the parent is `void` and no caller reads the value (monster `set_race`/`set_guild`, weapon `set_name`, six newbie shop/pub `dest_me`, `katuran` `heart_beat`, dankequip `attack_by`); `string query_short_help()` in four `locate`/`rwho` commands; a duplicate `object board;` in the duergar guild room; `equiptest.lpc`'s `worn_ac` renamed `equip_worn_ac` as `equip.lpc` already does; `pendant.lpc`'s bitwise `|` replaced by `||`; `#undef` before `W_BASE` (armory.h after weapon.h), `DEAD` (tree.h), `LEVEL`, and `PACIFY_*`; a `/*` inside comments in `inetd.lpc`, `testsoul.lpc` and `grads/npcs/path.h`, rewritten so each comment still covers the same text.

listcheck: 100 objects (changed files, includers of changed headers, inheritors of changed bases), HEAD 86 -> tree 87 PASS. No load regressions; `le_grimbrand5` loads newly. The deleted-declaration audit has 0 entries to review.

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 52 sites in 12 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value); `x op= <float>` converted the float before the operation (zeroing `x` for a factor below 1) and is now `x = to_int(x op ...)`: `/baseobs/races/shadows/malik_sh.lpc`（`i *=`）, `/obj/handlers/death.lpc`（`totaldif +=`）, `/obj/handlers/money_track.lpc`（`vals[0] +=`）, `/obj/handlers/money_track.lpc`（`vals[1] +=`）, `/obj/handlers/money_track.lpc`（`vals[2] +=`）, `/obj/handlers/money_track.lpc`（`vals[3] +=`）, `/obj/handlers/money_track.lpc`（`vals[4] +=`）, `/obj/handlers/money_track.lpc`（`vals[5] +=`）, `/obj/weapons/ranged/ammo.lpc`（`dam *=`）, `/obj/weapons/ranged/throw.lpc`（`dam *=`）, `/obj/weapons/ranged/throwold.lpc`（`dam *=`）. Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).
- 2026-10-14: the silver bonus in `baseobs/races/shadows/malik_sh.lpc` (`i *= 1.5`) and the ranged-weapon bonus in `obj/weapons/ranged/{ammo,throw,throwold}.lpc` (`dam *= 1.3`) multiplied by 1: the driver turns the float into an int before the `*=`. Now `x = to_int(x * 1.5)`.

- 2026-10-14: 18 files did not compile with `Type of returned value doesn't match function return type ( int vs void )`: a function declared `void` (or with no type) returns a value, which the old driver passed to the caller. Functions whose value a caller reads (add_action handlers, commands, helpers) now carry the type they return: `add_note()`, `begin_worship()`, `clean_up()`, `current_stat()`, `delete_note()`, `do_crawl()`, `do_death()`, `do_deposit()`, `do_dig()`, `do_help()`, `do_open()`, `do_pass()` …. In driver applies whose value is ignored (`init`, `reset`, `heart_beat`, `create`) the return is now bare (`{ ::init(); return; }` keeps a call). HEAD vs tree in fresh drivers: 23 objects, 14 newly loading, 0 regressions (`scripts/lpc_fix_void_return.py`, KB 04 §6.3).

- 2026-10-14: `obj/handlers/money.lpc` `update_money()` indexed `pool[dom][type]` before `pool[dom]` existed (every NPC with money raised `Value being indexed is zero`, caught in `adjust_money()`); the domain entry is now created first. `std/raiseroom.lpc` `clean_up()` is `int` returning 0 (what its `void` returned). Bare returns left in retyped functions are `return 0;`.

- 2026-10-14: 4 files did not compile with `Illegal to inherit after defining global variables`: FluffOS takes every `inherit` before the first global, MudOS did not care. `scripts/lpc_fix_inherit_order.py` moved the globals (and `#include`s of headers that declare globals) written above the `inherit` to just below the last one (KB 04 §6.3).

## Old-driver type slack: missing arguments, untyped parameters, array initializers, `class` variables (2026-10-19, KB 04 6.19, 6.20)

MudOS filled the missing arguments of a call with 0, took an untyped parameter as `mixed`, never compared a declared type with its initializer and let a variable be named `class`; this driver refuses all of it at compile time and the whole object fails. 7 file(s) fixed: `/net/daemon/chars/in_finger_demon.lpc`, `/net/daemon/chars/tell_demon.lpc`, `/obj/misc/board_tale.lpc`, `/obj/misc/stat_book.lpc`, `/room/sacrifice/grim_sac.lpc`, `/secure/permissions.lpc`, `/std/vaults/vault_room.lpc` (the repair rounds of `scripts/lpc_round_files.py`: zeros written out at the call, `mixed` for untyped parameters, `string X = ({...})` given its star, void functions returning values, and `class` variables renamed `pick_class`). Loaded at HEAD and in the tree, per file: 4 of them failed before and load now, none regressed.

## `x == "a" || "b"`：后面的字符串常量永远为真（2026-10-19，KB 06 §7.281）

`if (arg == "yuyou" || "yu you")` 里的 `"yu you"` 是非空字符串，永远为真，整个条件对任何 `arg` 都成立；作者要的是每个字符串都和变量比较。在每个字符串前补上变量和运算符（`scripts/lpc_fix_literal_or.py`；`forrest2.lpc` 是 `dir == "north" && "south"`，手工改成 `(dir == "north" || dir == "south") && ...`）：`/d/newbie/goblin/rooms/ngob15.lpc`（1 处）、`/d/newbie/goblin/rooms/ngob20.lpc`（1 处）、`/d/newbie/goblin/rooms/ngob23.lpc`（1 处）、`/d/newbie/goblin/rooms/ngob36.lpc`（1 处）。

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). What it was: `push lever` always answered "You must push an existing lever." (`str == "levers" && str == "lever"`). Changed: `/obj/handlers/weather_room.lpc` (1), `/std/environ/weather_room.lpc` (1).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 10 terms). Changed: `/d/newbie/duergar/rooms/pr.lpc` (2), `/d/newbie/half-elf/rooms/castle/b5.lpc` (1), `/d/newbie/half-elf/rooms/secret/c4.lpc` (1), `/doc/driver/efuns/objects/sand.lpc` (1), `/global/more_file.lpc` (1), `/std/living/baldy/equip.lpc` (1), `/std/living/dankequip/equip.dank.lpc` (1), `/std/living/dankequip/equip.lpc` (1), `/std/memcode.lpc` (1).

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/secure/simul_efun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## `apply() with insufficient permission` at login (2026-10-20, known, harmless)

Creating a character, `secure/login.lpc` calls `set_name` on `global/player`, which is `protected`: the console prints `apply() with insufficient permission ... function: set_name`. The name is set by `set_name(bong)` inside `player.lpc` anyway (`who` shows it), so the line is a dead call from upstream and was left alone.

## `wer` and `whoami` did not compile: `efun::tell_object()` outside the allowed directories (2026-10-20, KB 06 7.311)

`/cmds/player/wer.lpc:226:9: error: Invalid simulated efunction override` (twice) every time `wer` was typed, and the same in `whoami`: the master's `valid_override()` lets only `secure/`, `std/`, `obj/`, `simul_efun`, `global/` and a few more call `efun::` for a function the simul_efun object overrides, and a command file is none of them. Both commands now write through the player's `do_efun_write()`, as the Discworld mudlib they descend from does. `dump_socket_status()` (a MudOS efun this driver lacks) is a sefun built from `socket_status()`; a driver without the sockets package (the WASM build) prints the header of the table only.

## 每次登录控制台一条 `apply() with insufficient permission ... set_name`（2026-10-21，KB 06 §7.322）

`secure/login.lpc` 和 `secure/new_login.lpc` 的 `begin2()` 里 `new_copy -> set_name(name);` 调用的 `global/player.lpc` 的 `set_name()` 是 `protected`（原版 MudOS 里是 `static`，call_other 到不了它，调用一直是空操作）；这个驱动对这种调用在控制台打印 `apply() with insufficient permission: cob: secure/login#2, ob: global/player#8, function: set_name, origin: call_other, needs: public, has: protected`，每个访客登录一次。名字其实由 `move_player_to_start()` 里本地的 `set_name(bong)` 设置（`who` 里是 `Xqaab`），所以删掉这两处死调用（留一行注释），行为不变。ninetears 的同名函数是 `nomask`（公开），没有这个问题。扫描时这条错误记在了字母序第一个命令 `allinv` 上：登录时的控制台输出被第一个命令吃掉，见 KB 08 §10.16。实测：登录后控制台没有这一行，`who`、`score` 正常。

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 6 个存档共 15 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/d/newbie/dwarf/newrooms/shop.o`（2 处）、`/d/newbie/dwarf/rooms/shop.o`（2 处）、`/d/newbie/lizard/rooms/shop.o`（2 处）、`/d/newbie/lizard/rooms/store.o`（2 处）（等共 6 个存档）。

## `add_action()` registrations of functions nobody defines (2026-10-21, KB 06 §7.349)

An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 22 registrations in 12 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/d/newbie/elf/rooms/rasrmbkup.lpc` (`do_raising`), `/d/newbie/gnome/items/parchment.lpc` (`give_me`, `put_me`), `/d/newbie/gnome/rooms/gnome18.lpc` (`do_sell`), `/d/newbie/orc/items/misc/corpse.lpc` (`get_me`), `/d/newbie/orc/items/misc/parchment.lpc` (`give_me`, `put_me`), `/global/communicate.lpc` (`do_echo`, `do_echo_to`, `do_emote_all`), `/obj/misc/board_mas4.lpc` (`subjects`), `/std/bank.lpc` (`close_account`), `/std/living/dankequip/living.lpc` (`hold`, `remove`, `wear`, `wield`), `/std/living/dankequip/living_creator.lpc` (`hold`, `remove`, `wear`, `wield`) and 2 more files (12 files). Most frequent: `remove` x4, `give_me` x2, `put_me` x2, `hold` x2, `wear` x2. Renamed: `/obj/misc/board_mas2.lpc` `new` -> `newx` (the file defines `newx`), `/scripts/board_mas2.lpc` `new` -> `newx` (the file defines `newx`). Left alone (read): `/global/wiz_backup/wiz_file_comm.lpc` `indent` (the object does not compile; the registration waits until it loads).

## `add_action()` registrations of a base whose descendants define the handler: the base itself raises when loaded on its own (2026-10-21, KB 06 §7.349)

A base class (a room, an NPC, a board) registers `add_action("fn", "verb")` in `init()` for a function only its descendants define; when the base object itself is loaded (a room one can walk into, an NPC that is cloned) its visitors get `*Function for verb 'x' not found.` (the first scan passed these over as alive because a descendant defines the handler; `scripts/lpc_verify_handlers.py` on the base object showed `function_exists()` MISSING). The registration now stands behind `if (function_exists("fn", this_object(), 1))` (flag 1: `function_exists()` treats `protected` / `private` functions as not defined by default); descendants register as before. 8 statements in 1 files (`scripts/lpc_fix_dead_add_action.py --guard`): `/global/wiz_backup/wiz_communicate.lpc` (`do_channels`).

## `new(MISSING)->move()` / `carry_object(MACRO(..))->wear()` chains guarded (2026-10-22, KB 06 §7.73 addendum)

A statement `new(PATH)->move(...);` / `carry_object(ARMOR_D("x"))->wear();` whose path names no file of this archive: `new()` answers 0 and `->move()` on it raises `Bad argument 1 to EFUN call_other()`. In `create()` the object never loads, in `reset()` every spawn below the first missing one is skipped on every reset. 12 statement(s) in 8 file(s) (`clone_object`, `new`) are now `{ object new_ob = new(PATH); if (new_ob) new_ob->move(...); }` (`scripts/lpc_guard_carry_object.py --new`: the path is resolved with the macros the file itself sees, an ambiguous macro or a virtual-object path is left). Load check of the 8 changed files, HEAD vs tree: 0 load at HEAD, 7 load now (7 newly loading, 0 regress).

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 1 subdirectory of `log/`: `log/save/board` (`global/line_ed.lpc`). Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. In the eval probe this lib's `log_file()` wrote nothing (the probe object has no write access and the sefun does not make the directory itself), so what a real caller gets was not measured. `log/save/board` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## 深度功能测试（2026-10-27，§6.25 one-arg tell_object 残渣）

elf smith / smithr：`tell_object("Eldevan…")` → `tell_object(this_player(), …)`。


## 深度功能测试（2026-11-03，mudinfo / __OPTIMIZATION__）

`cmds/creator/mudinfo.lpc` 把 `__OPTIMIZATION__` 的缺省放在 `#ifndef __COMPILER__` 里；FluffOS 预定义了 `__COMPILER__` 却没有 `__OPTIMIZATION__`，所以缺省从不生效，alone-scan `Undefined variable '__OPTIMIZATION__'`。拆成独立的 `#ifndef __OPTIMIZATION__`（与 discworld / skylib 相同）。`creator.old` 副本一并改。证明：HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，board_mas / label / srelay）

1. **`obj/misc/board.lpc`**：父类把 `int action_pri` 改成了未使用的 `#define ACTION_PRI 0`，子类 `board_mas.lpc` 仍写变量 → `Undefined variable action_pri`。恢复 `int action_pri` 并在 `setup()` 置 0（与 discworld / ninetears 相同）。
2. **`obj/label.lpc`**：继承 `/std/object`，调用 `int_query_static_auto_load()`；基类链断点先前只补在 `/std/item`（武器/防具），label 吃不到。本文件补空映射基例。
3. **`obj/soul/srelay.lpc`**：`command(str, ob)` 是旧 MudOS 两参形式（KB 06 §7.172）；改为 `data[0]->queue_action(data[1])`（与本库 sefun `command` 对当前物件的做法一致）。

证明：三文件 HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，board_handler create_board / this_player）

`obj/misc/board_xmas` 在 `setup()` 里 `set_datafile` → `create_board`；`board_handler` 第 118 行 `this_player()->query_name()` 在无人时对 0 做 call_other，报 `Bad argument 1`，物件加载失败。改为有玩家用其名，否则 `"system"`。证明：HEAD FAIL；树 PASS。同改 `ninetears`（多处房间 `set_datafile`）。

## 深度功能测试（2026-11-03，water create / id plurals；生日卡 this_player）

1. **`obj/misc/water.lpc`**：`create()` 只 `set_name` 不调 `::create()`，`id` 的 `plurals` 仍是 0，`add_plural` 里 `+=` 报类型错。补上 `::create()`；并在 `std/basic/id.lpc` 的 `add_plural`/`add_plurals` 对空数组做初始化（ninetears 同步）。
2. **`obj/b_day/card.lpc`**：`setup()` 用 `this_player()->query_cap_name()`，alone-load 无人时报 Bad argument。无玩家时用 `"Someone"`。

证明：两文件 HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，vegetation move_object；container prevent_insert）

1. **`obj/vegetation/basic.lpc`**：`move_object(this_object(), dest)` 是旧两参形式；FluffOS efun 只收目的地。改为 `move_object(dest)`。`pine` 因此可加载。
2. **`std/container.lpc`**：`obj/container` / `obj/misc/bag` 调用 `set_prevent_insert()`，该 API 原先只在 `chest` 上。补上标志位与 `move()` 检查（有内容且目标是嵌套容器时拒绝），与 chest 语义一致。

证明：pine / container / bag HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，whopaged 继承路径）

`cmds/player/whopaged.lpc` 继承已不存在的 `/global/player/cmds/who.lpc`。改为继承现行 `/cmds/player/who`，并按 `who_string(..., me)` 四参调用。证明：HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，item_misc 与 quiver §7.278）

`std/basic/item_misc.lpc` 顶部有 `inherit "/std/object"`，却被 `quiver.lpc` 以 `#include` 贴进已经经 `obj/container` 继承了 object 的对象：FluffOS 报 `Illegal to redefine 'nomask' function 'dwep'/'query_create_me'`，quiver / fl_quiver 无法加载。ninetears 同文件无该 inherit（作 `#include` 片段）。删掉 item_misc 的 inherit；`std/item.lpc` 改为先 `inherit "/std/object"` 再 `#include` item_misc（保留 chat/condition 与 auto_load 基例）。证明：HEAD quiver/fl_quiver FAIL；树 PASS；weapon/armour/item 仍 PASS。item_misc alone-FAIL 为片段预期行为（KB 06 §7.278）。

## 深度功能测试（2026-11-03，item_misc 与 quiver §7.278）

`std/basic/item_misc.lpc` 顶部有 `inherit "/std/object"`，却被 `quiver.lpc` 以 `#include` 贴进已经经 `obj/container` 继承了 object 的对象：FluffOS 报 `Illegal to redefine 'nomask' function 'dwep'/'query_create_me'`，quiver / fl_quiver 无法加载。ninetears 同文件无该 inherit（作 `#include` 片段）。删掉 item_misc 的 inherit；`std/item.lpc` 改为先 `inherit "/std/object"` 再 `#include` item_misc（保留 chat/condition 与 auto_load 基例）。证明：HEAD quiver/fl_quiver FAIL；树 PASS；weapon/armour/item 仍 PASS。item_misc alone-FAIL 为片段预期行为（KB 06 §7.278）。

## 深度功能测试（2026-11-03，wanderer set_plurals 类型 §6.21）

`baseobs/monsters/wanderer.lpc` 调用 `set_plurals("wanderers")`，而 `id.lpc` 的 `set_plurals` 要 `string *`；同目录其它怪物用 `set_main_plural(string)`。改为 `set_main_plural("wanderers")`。同改 `ninetears`。证明：两库 HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，adnd ability query_stat_string 重载 §6.21）

`std/adnd/ability.lpc` 同时有公开的 `string query_stat_string(int ab)` 与 `protected string query_stat_string(int sc)`，FluffOS 报 `Redeclaration of function`。将格式化分数的 protected 函数改名为 `format_stat_string`，两处 `actual`/`effect` 调用一并改。同改 `ninetears` 的 `std/antiguo/adnd/ability.lpc`。证明：两库 HEAD FAIL；树 PASS。

## 深度功能测试（2026-11-03，std/races 中间种族镜像 §6.15）

`baseobs/races` 下 chicken/duck/penguin 等 inherit `/std/races/bird`（以及 amphibian/fish/insect/animal），但这些中间种族文件只存在于 `baseobs/races/`，`std/races/` 缺失（人型种族本就双树各一份）。自同库 `baseobs/races/` 复制到 `std/races/`。证明：listcheck 相关 15 FAIL→0，连同 std 副本共 20 PASS。仍 OOS：`testrace`（`/w/shaper/...`）、`baseobs/traps/*`（缺 `/std/spells/trap`）。


## 深度功能测试（2026-11-03，std/spells/trap 采纳 §6.15）

`baseobs/traps/{acid,cold,fire,rock}trap` inherit `/std/spells/trap.lpc`，档案未带该基类。自 ninetears `std/antiguo/spells/trap.lpc` 采纳（默认 myzot 已是 `/std/spells/wizard/...` 路径）。与 `living/action_queue` 的 `max_time` 撞名告警，改名为 `trap_max_time`（ninetears antiguo/gremios 两份同步）。证明：HEAD 5 FAIL（trap+四元素阱）；树 9 PASS、无 Redeclaration 警告。刺客阱/atrap 本就走 atrap 基类，原本 PASS。

## 深度功能测试（2026-11-03，/std/rooma 别名 §6.15）

`undergrounda` 继承不存在的 `/std/rooma`（应为 `/std/room`）。薄别名。证明：HEAD rooma+undergrounda FAIL；树 PASS。

## 深度功能测试（2026-11-03，/std/spells/patch 别名 §6.15）

`turn`/`focus` inherit `/std/spells/patch`，英语本体在 `examples/patch`（ninetears antiguo 版与本库 spells.h 不兼容）。薄别名。证明：HEAD patch+turn+focus FAIL；树 PASS。
## 深度功能测试（2026-11-03，spells/base 薄别名 §6.15）

`balefire` 与 examples 继承 `/std/spells/base`，本体在 examples/base。薄别名。证明：HEAD 4 FAIL；树 6 PASS。

## 深度功能测试（2026-11-04，/obj/dragon 薄别名 §6.15）

`/obj/dragon` 缺失，本体在 `/baseobs/monsters/dragon`。薄别名。证明：别名 PASS（gopher 的 inherit/object 与 globals.h 另案）。


## 深度功能测试（2026-11-04，drow scimitar rot 改指向 §6.15）

`d/newbie/drow/weapons/scimitar` 继承缺失的 `/d/bf/banefall/weapons/rot`；文件内注释写明本应 `/obj/weapon`。改指向。证明：HEAD 1 FAIL；树 2 PASS。

## 深度功能测试（2026-11-09，elf gloom shops/restock 收养 §6.15）

十个 newbie elf gloom/fo 房间继承缺失的 `/d/hoerk/belaern/s_jung/city/shops/restock.lpc`（本库 `/d/hoerk` 树整区未随档）。同库 goblin `rooms/restock.lpc` 已是 Taniwha 的 restock() mixin，按路径收养一份。证明：8 gloom + fo3 共 9 个消费方 HEAD FAIL → PASS；mixin 单独 load 在孤儿 `/d/hoerk` 路径上仍 Fail to load（inherit 编译可用）；`randomcre` 另有未声明 `char`/`t`/`p`，不在本类。

## /inherit/object 改指（2026-11-09，KB 04 §6.15）

`net/obj/gopher` 继承缺失的 `/inherit/object`；本库标准基类在 `/std/object`。改为 `inherit "/std/object"`。alone-scan 的该 literal 消失。gopher 仍因同目录缺 `globals.h`（以及 `VOID_OB`）未能载入。

## 深度功能测试（§10.7，2026-11-10，种族大厅→新手家）

pristine + build-debug，port 40216。

- **流程**：英文名→确认→密码×2→性别 → 种族雕像大厅 → `become human` 入新手家（torch/cloak/dagger；出口 leave/south/west）；`look`/`score`/`i`/`west` 储藏室/`east` 回/`quit`。
- **存档**：`players/f/frtestb.o` 落盘（字母桶 a–z 已由 `.gitignore` 跟踪，本轮无需补 keep）。
- 控制台无 `*Error` / Wrong permissions。本轮无新编程缺陷。

## nroff 缓存目录：`create_nroff` 先 mkdir（2026-11-10，KB 06）

同 skylib：`save_object` 到 `/doc/helpnr|creatornr|mannr/` 前补 `mkdir` 父目录；keep dirs 同步。
## NTFS 路径规范化（2026-11-14，#30）

`F3.lpc`/`F5.lpc` 改名 `F3_alt.lpc`/`F5_alt.lpc` 并同步修正 `H5.lpc` 出口；`doc/driver/Platforms` 改名 `Platforms.txt`（避免与 `platforms/` 冲突），其余含非法字符与大小写重名文档/备份统一规范化。重启动 PASS。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40216。`scripts/play_login.py`（port 49216）注册/连线并进入选族厅（`become`）验证 `look`/`score`/`i`/`quit`，驱动 stdout 与 `log/` 均 0 错误/警告。本轮无新编程缺陷。

## 运行期目录补全（2026-11-15，KB 06 §7.384）

`scripts/wasm_keep_dirs.txt` 补齐 `banish`、`d/bf/banefall/log`、`d/mm/logs`、`d/newbie/grads/log`、`log/driver`、`log/errors`、`save/playertmp`、`save/post`、`secure/log`（修前 pristine 下 `/adm/zzeval.lpc` 与 `/secure/zzeval.lpc` 在 error_handler 写 `/log/errors/secure.err*` 与 `/save/playertmp/zztest` 均抛 `*Wrong permissions ... No such file or directory`；修后 `lpcc_eval.py` 两个探针均 `ZZRES=1` PASS）。`play_boot.sh` 与 `play_login.py`（`qafin` 进入种族大厅）均 PASS，stdout 与日志无报错。

## `global/more_string.lpc` `more_string(0)` 缺类型保护修复（2026-11-15，KB 06 §7.390）

- `global/more_string.lpc` 的 `more_string(mixed str, ...)` 仅检测 `if (!pointerp(str)) the_bit = explode(str,"\n");`，传入 `0`（如 `read_file()` 读不到缺失帮助/说明文件）时会触发 `*Bad argument 1 to explode() Expected: string Got: 0.`，且传入数组时也从未赋值 `the_bit`。已改为显式区分 `stringp(str)`、`pointerp(str)`，其余情况提示 `Empty String.` 并返回 `0`。
- 验证：`lpcc_eval.py --at /secure/zzeval.lpc` 修前 `--head` 抛出 `*Bad argument 1 to explode()` → 修后 `more_string(0)` `e0=0` 返回 `0` 且 `PASS`；`play_boot.sh` + `play_stop.sh`（port 47207）实机启动通过。

## 2026-12-14 深度测试与真实编译告警清零（Wave 1）

- 运行 `play_survey.py --relogin`、`play_sweep_many.py`（`sweep`/`combat`/`walk`）与 `scripts/lpc_warnings.py --list 3 finalrealms`：实机巡检 `0` 报错，可编译文件检出 `8` 条真实编译告警：
  - 种族继承重复声明：`baseobs/races/{chicken,duck,penguin}.lpc` 删除与 `std/races/bird.lpc` 重复的 `string *inedible;`；`baseobs/races/frog.lpc` 删除与 `std/races/amphibian.lpc` 重复的 `string *descs` 初始化。
  - 无用局部变量与死代码：移除 `std/commands/focus.lpc:35` `int skill;`、`std/spells/examples/bless.lpc:28` `int resist_value;`、`std/spells/examples/pacify.lpc:53` `object* ob;`，以及 `std/commands/turn.lpc:27` `return` 后孤立字符串语句 `"

";`。
- 复测 `scripts/lpc_warnings.py --list 3 finalrealms` 确认全馆可编译文件已达 `0` 真实编译告警。
