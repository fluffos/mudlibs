# TMI-2 -- porting notes

Source: a maintained, already-FluffOS-adapted ZIP (`tmi2_fluffos_v3.zip`)
originally distributed from `lpmuds.net` (now defunct). The live site is
down; this exact archive was recovered from the Wayback Machine snapshot
`https://web.archive.org/web/20160306040625if_/http://lpmuds.net/files/tmi2_fluffos_v3.zip`
and content-verified before use (real, dated 1996-era LPC source, e.g.
`lib/cmds/file/_tsh.c`). Slug `tmi2`, number 173, port 40220.

TMI-2 (The Mud Institute) is one of the historically significant, widely
descended-from LPMud codebases of the early-to-mid 1990s -- this project's
own AGENTS.md already refers to a "TMI-2/Falcon family" of later mudlibs
because so much of the LPMud ecosystem traces its `std/`, command-soul,
and security-daemon conventions back to it. The archive itself bundles a
full FluffOS 2.16-ds05 driver source tree (`fluffos-2.16-ds05/`) and
prebuilt Windows binaries (`win32/`, `bin/`) alongside the actual mudlib
(`lib/`) -- both ignored per this project's standard convention of using
its own driver rather than whatever a bundled archive shipped.

## 1. Extraction and conversion

Mudlib root: `raw/tmi2_fluffos_v3/lib/`. Master file `/adm/obj/master`,
simul_efun `/adm/obj/simul_efun`, global include `<mudlib.h>` (looked up
via `/include`) -- a CD-lib-style layout (`/adm/obj/`, `/adm/etc/`,
`/adm/daemons/`) distinct from the `/secure/`-rooted layout `genesis`
uses, but recognizably the direct ancestor of it.

`scripts/convert_lib.sh` on `raw/tmi2_fluffos_v3/lib` -> `work`: this is
a genuinely English-language, already-ASCII archive (1677 of 1712 files
already valid UTF-8, 0 real lossy conversions -- the 2 "LOSSY" hits were
a stray invalid byte each in two `doc/` prose files, not source), so the
encoding step was a no-op as expected. 715 files renamed `.c`->`.lpc`,
217 literal `.c"` references fixed, 14 local angle-bracket includes
converted to quotes, 115 files `static`->`nosave`.

## 2. Compile-time / boot-time driver-compat fixes

- **`domain_file()` array-index-out-of-bounds crash on every boot**
  (the severe one). `/adm/obj/master.lpc`'s `domain_file(string filename)`
  does `path = explode(filename, "/"); if (!path) return "NONAME";
  switch (path[0]) { ... }`. This driver builds with
  `__SANE_EXPLODE_STRING__`, under which `explode("/", "/")` returns
  `({})` (empty), not the old-MudOS `({"", ""})` -- and the driver itself
  calls `master::domain_file("/")` once at boot (to resolve the backbone
  uid, per `vm/internal/master.cc`'s `first_load` `PACKAGE_MUDLIB_STATS`
  setup). The original `!path` guard only ever catches a *null* return,
  never an *empty* one, so `path[0]` hard-errored ("Array index out of
  bounds") on that very first call.
  This was NOT a cosmetic warning -- it aborted the entire master load.
  The error happens deep inside `vm_start()`'s `init_master()`, before
  any mudlib-level error handler is installed, so the uncaught C++
  exception unwinds straight past every mudlib-side `catch()`/error
  logging and is caught only by the driver's own top-level guard, which
  prints just "The simul_efun and master objects must be loadable" with
  no further detail and calls `exit(-1)` -- a real boot-blocking crash
  with an extremely uninformative top-level message. Diagnosed by
  temporarily enabling `noninteractive stderr write` in the runtime
  config (off by default, so this driver's non-interactive `write()`
  calls -- which is nearly all of them, this early in boot -- go
  nowhere and are silently lost) and adding checkpoint `write()`s through
  `master.lpc`'s `valid_read`/`valid_write` and `access.lpc`/`groups.lpc`'s
  `load_access()`/`load_groups()`, which are what the driver's very first
  file-permission check ends up invoking; the mudlib's own error handler
  had in fact already caught and logged full tracebacks to
  `/log/runtime` all along (`*Array index out of bounds. ... 'domain_file'
  at /adm/obj/master`) -- the debugging difficulty was purely that
  nothing surfaced past that log file to the process's own stdout/stderr
  before the driver aborted the whole boot.
  Fixed by widening the guard to `if (!path || !sizeof(path)) return
  "NONAME";`. Confirmed live: repeated clean boots afterward with zero
  entries in `/log/runtime`.
- **`ref` used as a plain identifier, but reserved as a pass-by-reference
  parameter keyword on this driver** (`grammar.y`'s `ref: L_REF { ... }`
  production, e.g. `int foo(ref mixed x)`). Two real compile-blocking
  hits, both hard "syntax error" at points that don't look like the
  actual cause (the parser chokes downstream once `ref` is consumed as
  the reserved word instead of an identifier):
  - `adm/daemons/channels.lpc`: `create_channel()`'s `object ref`
    parameter and `register_channel()`'s `object ref;` local, plus every
    use of the identifier in between. This file IS in the live preload
    list (`/adm/daemons/channels`) and backs the real in-game channel
    system (`gossip`, etc.) -- a boot-blocking failure for a live
    feature, not dead code. Renamed the identifier to `refob` throughout
    (7 sites).
  - `adm/daemons/ref_d.lpc`'s `resolv_ref()`: local `string ref;`.
    Renamed to `refstr` (3 sites). This daemon backs the wizard `ref`/
    `refs`/`unref` reference-variable commands (`cmds/object/_ref.lpc`
    etc., which use "ref"/"refs" only as plain strings/mapping keys --
    those were never affected).
  - `cmds/file/_changelog.lpc`'s `pop_coder(int ref)`. Renamed the
    parameter to `refidx` (3 sites).
  Swept the whole tree for other bare `\bref\b` identifier uses
  afterward (`grep -rn '\bref\b'`) -- the remaining hits are all either
  `ref`/`refs` used purely as string literals/mapping keys (fine) or
  `refs`/`ref_help` as variable names (fine, not the reserved word
  itself), so no further sites needed changing.

## 3. Admin account

- **id**: `fluffos`
- **password**: `FluffOS2026Admin`
- Registered through the normal registration flow (name -> confirm ->
  password -> confirm -> gender -> race -> email -> real name -> drops
  into the game world). Being the very first character ever created on
  this fresh install, it was automatically granted the in-game "wizard
  status" flag during registration (`[You have been granted automatic
  wizard status]`) -- but that flag alone does **not** grant real file
  read/write privilege on this codebase; TMI-2's actual file-permission
  system is a separate `/adm/etc/groups` + `/adm/etc/access` group
  membership scheme (`domains` command showed `Fluffos`'s only
  affiliation as `guest`, and `update` on any root-owned file failed
  with "Fluffos is not allowed to destruct Root" until this was fixed).
  Added `fluffos` to the `(root)` group in `adm/etc/groups` (alongside
  the archive's own seed admin `cratylus`) so the account has real root
  file access, matching how `finalrealms` added `fluffos` to
  `secure/gods.lpc`'s admin list. `update /cmds/wiz/_goto` and
  `update /adm/daemons/quota` both verified live afterward ("Updated and
  loaded."). `update /adm/obj/simul_efun` itself still fails with "Can't
  load objects when no effective user" -- this is a narrower, pre-existing
  constraint on destructing/reloading the live singleton simul_efun
  object specifically (confirmed via `/log/runtime`: it's
  `overrides.lpc`'s `destruct()` override hitting the euid check, not an
  ACL denial), not a general permission gap; every other live-write test
  succeeded.

## 4. Compile-sweep tail (28 of 715 files)

`scripts/lpcc_check.sh` after the fixes above: 687 pass, 28 fail. Checked
every failure for live references (`grep -rn '/path/to/file\b'` across
the whole tree) before writing it off:

- **One likely lpcc-harness-only artifact, not a real bug**:
  `/obj/ed_guide` self-destructs in its own `create()` when
  `previous_object()` isn't the exact expected caller
  (`cmds/xtra/_ed_guide.lpc`, gated behind `teachers`-group membership,
  part of TMI-2's student/teacher tutorial subsystem) -- lpcc's isolated
  per-object load harness is never that caller, so this is the same
  "create()-guard makes lpcc FAIL where a real caller would succeed"
  class this project has documented before (see AGENTS.md's wxddym/bai
  note), not a driver-compat regression. Not independently re-verified
  live (the teacher-tutorial subsystem is out of scope for baseline
  boot/play verification) but the failure mode is the well-known artifact
  pattern, not a new one.
- **Everything else is unreferenced/dead content**: zero hits anywhere
  else in the tree for `/std/adt/istack` (a macro, `ISTACK_ADT`, defined
  in `include/adt_defs.h` but never actually called), `/obj/net/www`,
  `/obj/net/terminal`, `/obj/tools/barney`, `/obj/shells/{sbsh,shsh}`
  (old ANSI-terminal "shell" demo objects), `/u/l/leto/{nntp,blah}` and
  every `/adm/priv/{elephant,tk,dog,doh,bird,blah,cat}` file (individual
  wizards' personal home-directory scratch/test objects -- several still
  use the pre-FluffOS 2-argument `move_object(ob, dest)` form, "Too many
  arguments to move_object"), `/cmds/wiz/channels0505` and
  `/adm/daemons/network/I3-0505` (dated backup copies of the live
  `_channels.lpc`/`I3.lpc`, not the files actually loaded), `/ftp/_patch`
  and its duplicate `/cmds/file/_patch`, `/cmds/std/spells/
  missile_spell_j` (raw literal backslashes outside any string/comment --
  looks like corrupted/incomplete source, not something this port
  broke), `/adm/daemons/usage_d`/`usage_i` (explicitly commented out of
  `adm/etc/preload` in the archive's own shipped preload file --
  intentionally disabled upstream), `/doc/etc/func_spec` (a `/doc/`
  reference stub listing efun signatures with modern `type|type` union
  syntax, meant to be read, not compiled), `/adm/daemons/network/netmail`
  (a `/include/net/macros.h` syntax error; only reachable through the
  optional network-mail bounce path in `mailbox.lpc`, never during normal
  local play), and `/adm/daemons/virtual/{o_server,template/room}`
  (the latter is explicitly a *template*, `ROOM_TEMPLATE`, meant to be
  cloned/customized per-use by the virtual-room server, not loaded as a
  real room itself).
  None of this affects a real boot or normal play -- confirmed by a full
  live registration-to-gameplay session with zero entries in
  `/log/runtime` after the fixes in \S2.

## 5. Live outbound network connection at boot (Intermud-3)

Like `imud` (§2.3 in AGENTS.md), this lib has a genuine, intentional
live-network side effect at boot, unlike almost every other lib in this
corpus (which are all sandboxed with no outbound connections). `adm/
daemons/network/I3.lpc` is preloaded at boot (via the live `channels`
preload chain / first `check_router()` call) and connects out to a real,
hardcoded public Intermud-3 router (`include/net/i3.h`:
`I3_ROUTER "97.107.133.86 8787"`, `ROUTER_NAME "*dalet"`) using the real
`socket_create()`/`socket_connect()` efuns in `adm/daemons/network/
socket.lpc`. Confirmed live: booting this lib updates `adm/etc/I3.o`'s
saved `mudlist_id`/`mudlist` fields with a real, current snapshot of the
live public I3 mudlist (dozens of real other muds -- CoffeeMud, VargonMUD,
CircleMUD-family servers, etc. -- with real IPs/ports), i.e. a real
outbound connection and a real registration/mudlist exchange with a
public third-party service, not a local-only simulation.

This is correct, intended upstream behavior (not a bug introduced by this
port), but it means **this lib should NOT be swept into high-frequency
automated re-boot loops** (round-two/round-three-style long-sit scans,
periodic re-verification passes) the way every other sandboxed lib in
this corpus safely can be -- each boot is a real network event against a
real third party's infrastructure. Treat this the same way `imud` is
already flagged.

## 6. Status

Boots clean: zero compile errors, zero uncaught runtime errors in
`log/runtime` across repeated fresh-driver boots. Full registration (a
brand-new character all the way through gender/race/email/real-name into
the actual game world -- the "famous TMI-2 quad"), `look`/`score`/
`inventory`/`quit`, re-login as an existing character, and wizard-level
`update` (after the groups fix in \S3) all verified live with a raw
socket client.

Registration flow: `name` -> confirm (`y`/`n`) -> password -> confirm
password -> gender (`male`/`female`/`neuter`/`hermaphrodite`) -> race
(`dwarf`/`elf`/`gnome`/`human`/`orc`/`troll`/`halfling`/`sprite`/
`shadow`/`ent`/`siren`/`skeleton`/`zombie`) -> email address (validated,
`user@host` form required) -> real name -> drops into the game world.

## WASM status update (2026-08-26, another session)

Promoted `wasm_status` from `""` to `playable`. Same root-cause class
as `ds386`/`discworld`/`deadsouls_fluffos`: `adm/simul_efun/
dump_socket_status.lpc` (part of the eagerly-loaded simul_efun object)
called `socket_status()` unconditionally, undefined on this driver
build (no `sockets` package). Gutted to a safe stub (diagnostic admin
tool only, not on the boot/login path). No other socket-related
eager-load failures found. Verified with a scripted WASM session:
login as `fluffos`/`FluffOS2026Admin`, arrival in the famous TMI-2 quad
room with the correct description. `look`/`score`/`quit` weren't
recaptured distinctly in this transcript (absorbed by the first-login
news pager) but are already verified clean under native testing above
and untouched by this fix.

## §7.122 sibling check: `load_autoload_obj()` class-marker duplication (2026-08-27)

Targeted check (not a full §10.7 pass), prompted by AGENTS.md §7.122
finding the exact same `compute_autoload_array()`/`destroy_autoload_obj()`/
`load_autoload_obj()` mechanism duplicating class-marker items in
`mortremains` (another TMI-2 1.4alpha-descended lib -- both this file's
own header and `mortremains`'s credit "Truilkan@TMI" verbatim, confirming
the shared lineage §7.122 flagged as a plausible sibling).

**Found and fixed the same defect, live-confirmed.** `std/user/autoload.lpc`'s
`load_autoload_obj()` unconditionally cloned a fresh copy of every
`auto_load` entry with no check for whether a matching item was already
present in inventory -- byte-for-byte the same unguarded-clone shape as
`mortremains`. Reproduced live via the admin `eval` command (`/cmds/file/
_eval.lpc`) on a real bank card (`/std/bank_card`, this lib's own
`query_auto_load()`-marked class item, normally granted via `open account`
at the bank): calling `this_player()->load_autoload_obj()` twice in a row
on an already-carrying body cloned two more copies (1 -> 2 -> 3), and the
mechanism compounds on every abrupt disconnect too -- `net_dead()` (this
lib's own abrupt-disconnect handler, `std/user.lpc:1302`) calls
`save_data()` (which calls `compute_autoload_array()`, re-scanning
*current* inventory) but never calls `destroy_autoload_obj()`, so each
net-dead event appends another duplicate-looking entry to the saved
`auto_load` array for every physical copy currently held. Confirmed the
live trigger path differs slightly from `mortremains` (whose bug surfaces
across an abrupt-disconnect-then-full-restore cycle): here it's most
directly reachable via `adm/daemons/logind.lpc`'s force-takeover path
(`exec_old_copy()`, line ~397-400) re-calling `setup()` -- and hence
`load_autoload_obj()` -- on an **already-live** body object when a same-account
login arrives from a different source IP while the old session is still
interactive; the root-cause function itself is identical either way. Also
confirmed (unlike `mortremains`) that this driver's plain `save_object()`
does **not** independently serialize inventory sub-objects here -- checked
the raw save file (`data/std/user/f/fluffos.o`) before and after
reproducing the bug and only ever saw the `auto_load` array grow, never a
separately-serialized copy of the card's own properties -- so the specific
"baked into inventory before destroy runs" half of `mortremains`'s repro
doesn't apply verbatim to this port, but the reload-side defect
(`load_autoload_obj()`'s missing idempotency check) is the same bug and
fires from a real, independently-confirmed live path regardless.

**Fix applied** (identical pattern to `mortremains`'s AGENTS.md §7.122
fix): `load_autoload_obj()` now snapshots `all_inventory(this_object())`
before the clone loop and skips any `auto_load` entry whose `base_name()`
already matches an object already present, appending each newly-cloned
item to that same snapshot so later entries in the same call also see it.
Verified live end to end: pre-fix, two successive `eval`-triggered
`load_autoload_obj()` calls took the bank card from 1 -> 2 -> 3 copies,
and the resulting abrupt-disconnect churn (during testing) left the saved
`auto_load` array at 9 duplicate-looking entries (one appended per
`net_dead()` while 9 physical copies were briefly held). Post-fix, on a
genuine fresh driver boot + restore against that same corrupted save file,
`load_autoload_obj()` correctly collapsed back down to exactly 1 physical
card (the first `auto_load` entry clones it, the remaining 8 are
recognized as already-present and skipped), and three further
`eval`-triggered re-invocations of `load_autoload_obj()` on the live body
held steady at 1 -- confirming the guard is idempotent under repeated
calls, including from a starting state the pre-fix bug had already
corrupted (this port's save mechanism made a full self-heal possible here,
unlike `mortremains`'s note that its fix "does not retroactively clean up
saves already corrupted before it landed" -- a difference in how each
port's save file happens to be structured, not in the fix itself).

Driver killed cleanly by exact PID after verification, both before and
after the fix.

## Deep functional test (round two, AGENTS.md \S10.7)

First full *playthrough* pass on this lib (everything above was either
onboarding-tier verification or the earlier narrow \S7.122 sibling
check). Read `doc/help/start` first (a generic "welcome to TMI-2"
text with no lineage-specific quest pointers -- this archive is the
base engine itself, not a heavily reskinned derivative like its
sibling `mortremains`), then played a full, continuous session as a
real English-named character (`Bramfield`) on the native driver, using
a second admin connection (`fluffos`/`FluffOS2026Admin`, per \S3 above
-- NOT the project-wide `Mud@2026` convention, since this account was
already seeded with its own documented password before that convention
was standardized; confirmed it still logs in correctly) for `eval`/
`update`/diagnosis. Given `mortremains` (the sibling TMI-2 archive
already deep-tested this session) had 5 severe bugs -- a filename-slice
movement bug, two inherit-ordering typos, a broken safe-sparring dummy,
and the autoload duplication bug -- this pass specifically checked for
each of those exact shapes here too, not just the standing cross-cutting
list.

### 1. `d/Fooland/tower2.lpc`'s vampire "window" exit pointed at the wrong directory -- a pre-existing 1990s typo, not a port regression

`tower2.lpc` (the second floor of the wizard's tower, reached from the
very first room in the game via `look at painting` -> `eyes()` ->
`/d/Fooland/tower1` -> `up`) is the vampire NPC's coffin room. Its
`exits` mapping has:
```lpc
"down" : "/d/Fooland/tower1",
"window" : "/d/grid/9,14.grid.lpc"
```
Every other grid-room reference anywhere in this codebase (dozens of
them, both in hand-authored rooms like `orccave4.lpc`'s correct
`"/d/grid/rooms/9,14.grid"` and in the grid rooms' own auto-generated
exits) uses the `/d/grid/rooms/X,Y.grid` form -- this one line is
missing the `rooms/` path segment, and, unlike every sibling, still
carries a literal `.lpc` suffix. Confirmed via the raw archive
(`raw/tmi2_fluffos_v3/lib/d/Fooland/tower2.c`) that this exact typo
(`"/d/grid/9,14.grid.c"`) predates this project's port -- the `.c`->
`.lpc` conversion just faithfully carried the bug forward, same as it
did for every correct reference.

Live impact: this driver's virtual-object mechanism (`adm/daemons/
virtual_d.lpc` -> `/std/virtual/compile.lpc`'s `compile_object()`)
happens to intercept ANY path matching `/d/grid/*` and dynamically
manufacture a NEW grid-room instance at whatever exact path was
requested -- so this typo doesn't produce a hard crash or an
unreachable exit, but a silently-orphaned DUPLICATE virtual instance of
cell (9,14) at `/d/grid/9,14.grid`, completely disconnected from the
canonical, shared `/d/grid/rooms/9,14.grid` mesh every other exit in
the game actually uses. The vampire's own `move_player()` override
(`vampire.lpc`) unconditionally redirects EVERY departure from the
coffin room through this exact exit (regardless of which direction its
own `move_around()` wandering logic randomly picked), so every single
time the vampire NPC tries to leave its coffin room at night, it lands
in this disconnected pocket instead of the real grid network.

Verified live: before the fix, `eval find_object_or_load("/d/grid/
9,14.grid.lpc")` returned `OBJ(/d/grid/9,14.grid)` (the orphaned
instance) while the real network lives at `OBJ(/d/grid/rooms/
9,14.grid)`. **Fix**: `"/d/grid/9,14.grid.lpc"` ->
`"/d/grid/rooms/9,14.grid"` (matching the established bare-extension
convention every sibling exit uses). Verified via `update /d/Fooland/
tower2` (loaded cleanly) plus a live repro: cloned a vampire, forced it
to night state (`receive_message` with the night-start string), then
called `move_around()` six times in a row via `eval` -- pre-fix it
would have wandered into the orphaned pocket every time it chose
"window"; post-fix each departure correctly landed the vampire in the
real, shared grid mesh (`/d/grid/rooms/9,14.grid` <-> `9,13.grid` <->
`10,13.grid`, wandering normally from there).

(A second, much more minor issue found alongside this one, NOT fixed:
`tower2.lpc`'s own `out_the_window()` checks `previous_object()==VAMPIRE`
where `VAMPIRE` is a local `#define VAMPIRE "/d/Fooland/vampire"` --
comparing an object to a string, which can never be true on this
driver. In practice this has zero observable effect: the "vampire
turns into a bat" announcement this check exists to gate is already
unconditionally broadcast via a different path a few lines earlier in
`vampire.lpc`'s own `move_player()` override, which never checks
`out_the_window()`'s return value at all before proceeding with the
move. Documented here as an observation per this task's scope
boundary, not fixed, since it changes no observable behavior and any
"fix" would require guessing the author's original intent for how to
identify the caller.)

### 2. Movement/room-exit sweep -- no other reachable broken exits found

Ran a whole-tree scan extracting every quoted destination in every
`exits`-shaped mapping literal and checking it against the filesystem
(accounting for the missing-extension driver convention). Beyond the
fix above, the only other "misses" were: (a) every grid-room's own
internal cross-references, which are all correctly resolved by the
same virtual-object mechanism (false positives, not bugs); (b)
`/d/TMI/tower1` (in the dead, unreferenced `d/Fooland/oldhall.lpc` --
confirmed zero references anywhere in the tree, a superseded draft of
the live `hall.lpc`, matching this lib's own already-documented \S4
"unreferenced/dead content" policy) and `/d/TMI/adminrm` (in
`d/Conf/room/centre.lpc`, part of the whole `d/Conf/` conference-room
subsystem, which has zero live entry point anywhere in the reachable
game -- confirmed via a grep for any exit/command referencing `d/Conf/
room/entrance`, its own nominal front door). Both left untouched as
genuinely dead code, consistent with this lib's own established
convention for such files.

Full movement was otherwise clean: walked the whole reachable Fooland
town (quad -> hall -> smain -> square -> nmain/ebazz/wbazz -> shop ->
bank -> fight_guild -> magic_guild -> tower1/tower2), including the
painting/`eyes()` easter-egg teleport from the very first room, with
zero broken exits, zero crashes, and zero `log/runtime` entries.

### 3. Safe-sparring / skill acquisition -- this lib's design deliberately has no combat-risk training dummy at all, and its actual mechanism works correctly

Unlike `mortremains` (which has a dedicated, buggy `dummy.lpc`), this
lib's own `std/guild.lpc` header explicitly documents a design choice
to skip a "kill the dummy" mechanic entirely in favor of a zero-risk
gold-for-skill-improvement system at each guild (fighter's, mage's,
thief's). Verified live: `train Combat spells` at the mage's guild
(`magic_guild.lpc`) correctly deducted the exact listed cost (18 gold)
and incremented the skill from 0 to 1; `list` correctly priced every
trainable skill; `learn read` (the free read-magic-scroll spell) also
worked. No combat risk involved anywhere in this path -- confirmed
clean.

### 4. Live combat, death-avoidance, and corpse creation

Fought the hall's own "ugly orc" (`obj/orc.lpc`, 10 hp, sword+shield)
unarmed first -- a genuinely dangerous fight for a fresh, skill-0
character (dropped to 5/60 hp), confirming this is real difficulty
tuning, not a bug (fled successfully via a normal directional move,
"The combat is over." fired correctly, no stuck-in-combat state). Healed
via admin `eval`, armed with the room's own "gleaming two-handed battle
axe," and re-fought to a clean kill: weapon-swing/miss/hit messages,
shield/weapon-disarm-on-death messages, and corpse creation all worked
correctly with zero runtime errors.

### 5. Shop and bank economy -- fully live-tested, clean

`buy shield` (10 gold) and `sell shield` (7g5s, matching this shop's
`get_ob_value()` split) both correctly adjusted `wealth/gold` and
`wealth/silver` with exact-match arithmetic -- no `\S7.121`-style float
corruption anywhere in the money path (confirmed also via a targeted
grep: no file combining `float` with `wealth`/`gold`/`price`/`cost`
outside inert, disabled `usage_d`/`usage_i` CPU-stat daemons). Opened a
real bank account (`open account`, 25 gold fee, correct card message)
and deposited coins (`deposit 50 gold`) -- both exact-match.

### 6. \S7.122 sibling-fix re-verification: still holds under a fresh reconnect cycle

Re-verified the already-fixed `load_autoload_obj()` idempotency guard
(see the dated 2026-08-27 entry above) using the SAME live trigger path
that entry documented -- a same-account force-takeover reconnect
(`exec_old_copy()`'s "Your other copy is still interactive. Do you want
to throw it out?" flow) -- rather than re-deriving the fix from
scratch. Gave `Bramfield` a real bank card via the normal `open account`
flow (not a synthetic clone -- `std/bank_card.lpc`'s own `move()`
override rejects a card being handed to anyone but its actual named
owner, so a shortcut clone-and-move attempt via `eval` was correctly
rejected, confirming that guard also still works), then opened a SECOND
connection as `Bramfield` twice in a row while the first stayed
interactive, answering "y" to throw out the old copy each time. `i`
after each force-takeover consistently showed exactly 1 bank card --
the guard added on 2026-08-27 holds. No re-fix needed.

### 7. Quit / reconnect persistence

`quit` while carrying the axe correctly printed "You stop wielding..."
/ "You drop your whole inventory on the ground" (this lib's own
by-design "can't quit-save carried items outside a safe location"
mechanic, not a bug) and returned to the login prompt cleanly. `log/
runtime` had zero entries both immediately after and after a real
12-second wall-clock gap. Reconnecting showed the full news/banner
sequence and a genuine "Last logon" timestamp (a real `restore_object()`
cycle, not a live/interactive reattach) with gold (482 -> persisted
correctly through training/shop/bank transactions), skills (`Combat
spells: 1`), and hit points all correctly restored.

### 8. Standing cross-cutting bug-pattern checks -- all clean

Grepped and/or live-verified each of the following; none present:
- **\S7.121** (float arithmetic in a declared-`int` economy function):
  whole-tree grep for `float` co-occurring with `wealth`/`gold`/`price`/
  `cost` found nothing outside disabled diagnostic daemons; shop/guild/
  bank math is pure integer throughout and verified exact-match live.
- **\S8.3a** (`private` command-dispatch/callback demotion): zero
  `private.*command_hook` or `private nomask` hits anywhere in the
  tree; every command exercised this session (`look`/`get`/`wield`/
  `kill`/`train`/`buy`/`sell`/`open`/`deposit`/`quit`) worked.
- **\S7.112** (NPC `init()` scheduling a call_out chain with no
  re-entry guard): checked `obj/wanderthief.lpc`'s `init()` (schedules
  `call_out("steal_item",2)` on every `enable_commands()`-triggered
  broadcast) -- correctly guarded by `if (in_theft) return 0;` before
  scheduling, cleared only once `steal_item()` itself runs. Clean.
- **\S7.122**: re-verified, see \S6 above.
- **\S7.123** (bare file-scope `IDENT = (...)`): whole-tree grep for
  the pattern found zero real hits (only doc-example files).
- **\S7.124** (fraction-vs-percentage threshold literal): grepped for
  `= 0\.[0-9]` -- only hits are genuine float CPU-usage counters in the
  disabled `usage_d`/`usage_i` daemons, not a threshold/gate value.
- **\S7.126** (stale pre-`.lpc` extension in `.o` save data): found 5
  low-severity, pre-existing instances in a handful of DORMANT wizard
  scratch saves (`data/std/user/{b/brainstorm,l/leto}.o`'s `shell`/`cwf`
  fields referencing since-deleted `.c` shell/editor-tooling files, and
  `data/attic/user/eyes.o`'s `cwf`) -- these are inert per-wizard editor/
  shell convenience metadata for retired historical accounts, not
  load-bearing for login, gameplay, or the seeded `fluffos` account;
  left untouched per this project's usual policy of not hand-editing
  player save data for cosmetic/inert fields.
- **\S7.129** (`tell_room()` wrapper forwarding omitted arg as literal
  `0`): `adm/simul_efun/tell_room.lpc` already correctly guards with
  `if (!exclude || exclude==0)` before ever passing a 4th arg to
  `message()`. Already clean, unlike `es1`'s original bug.
- **\S7.130** (unconditional liveness check after non-interactive
  detection): `std/user.lpc`'s `heart_beat()` already guards its
  `query_idle()` call behind `interactive(this_object())`. Clean.
- **\S7.131** (`find_living`/`find_player` needing `set_living_name`):
  confirmed working, not just grepped -- `obj/orc.lpc` (and every other
  monster via `std/monster.lpc`) calls `set_living_name()`, and a live
  `eval find_player("bramfield")` successfully resolved the connected
  test character.
- **\S7.132** (`map()`-over-mapping wrong-arg binding): whole-tree grep
  for `= map(` found only a `filter()`-over-an-array call (correct
  single-arg convention) and a doc example. No real instance.
- **\S7.133** (disconnect apply never defined): `std/user.lpc` defines
  a real `net_dead()` (calls `save_data()`, announces, stops the
  heartbeat) -- present and correct, matching this driver's actual
  apply contract.
- **\S7.134**/**\S7.135**/**\S7.30** (uninitialized accumulator/
  accessor breaking a universal action): `look` was exercised in every
  room walked this session (dozens) with zero truncated descriptions or
  crashes; targeted grep for the `member_array(0, ...)` tell (§7.134's
  exact signature) found zero hits.
- **\S7.136** (basic verb souls silently ungranted): `look`/`get`/
  `drop`/`say`-class commands all worked correctly for the fresh
  `Bramfield` character from the moment of registration onward -- no
  gap found.

### 9. Test cleanup

All throwaway test-character saves (`Bramfield`, plus two earlier
abandoned mid-registration attempts, `Wistleford`/`Hollisgate`, left
over from iterating on the registration script) were deleted from
`data/std/user/` and `data/std/connection/` before committing, per this
pass's instructions -- only the seeded `fluffos` admin account remains.
Driver killed cleanly by exact PID after this pass; zero `log/runtime`
entries accumulated across the whole session.

## 深度功能测试（§10.7，2026-10-03）— round three, fresh angles

The 2026-08-27 pass covered the combat/shop/bank/reconnect player path. Two
facts kept the rest of the lib unexercised: `AUTO_WIZHOOD` is defined, so
every new character is a wizard (the player-only code paths -- `suicide`,
the non-wizard ghost `revive` -- are never reached by a visitor), and the
08-27 working tree still had the archive's empty `tmp/` and `open/`
directories on disk. This pass registered fresh characters, demoted one with
`dewiz` (admin: `path -add /cmds/adm` first, the admin path is not in
`NEW_WIZ_PATH`), and drove death, ghost, revive, mail, boards, the editor and
the communication commands. Six real bugs, all fixed:

1. **`tmp/` and `open/` missing: mail, board `post`, every editor-opening
   command, and `eval` were dead.** `mail <user>` printed the Subject prompt,
   then `*Wrong permissions for opening file /tmp/<name>-47.m for append.
   "No such file or directory"` (trace in `log/runtime`) and swallowed the
   rest of the input; `post` and `eval` failed the same way (`/open/
   eval.fluffos.lpc`). Cause: git does not track empty directories; the
   archive's `lib/tmp` and `lib/open` were not carried into `work/` (they
   only existed in the old working tree). Fix: tracked `work/tmp/.gitkeep`
   and `work/open/.gitkeep` (the zip and a fresh clone both create the
   directories). The other 231 empty directories of the archive were checked
   and left alone: the `data/mail/mesg|net|mbox` and `data/std/*` buckets are
   created on demand (`mkdirs()`, `assure_user_save_dir()`, confirmed live
   for `mbox/q`, `std/user/q`), `adm/harass` is created by `_harass`, and no
   code references the rest.
2. **Bare `help` printed a runtime error and nothing else** (every user and
   ghost): `cmds/std/_help.lpc` had `#define STD_HELP "/help/help_screen"`
   but the file is `/doc/help/help_screen` (the older `help-050596.lpc` and
   `ohelp.lpc` already use that path), so `read_file()` returned 0 and
   `message("help", 0, ...)` raised `Bad argument 1 to receive()`. Fixed the
   path. A scan of every `read_file`/`more`/`file_size` target in
   `cmds/ std/ adm/daemons/` against the filesystem found no other dead
   reference. (`u/l/leto/cmds/_bhelp.lpc` still has the stale path; it is a
   dormant personal copy on nobody's path, left as is.)
3. **SEVERE: every death duplicated the player's coins.** `die()` moved the
   coins into the corpse and set `wealth` to `([ ])` but never saved; the
   ghost is turned back into a body by restoring the save file
   (`ghost.lpc revive()` -> `switch_body()` -> `restore_body()`), so the
   revived character got back the purse of its last save (login/autosave)
   while the corpse also held the coins. Controlled test: 500 gold, save,
   die, `pray` -> corpse `gold coins x500` and the revived player `Gold 500`
   at the same time. Fix: `save_data()` in `die()` right after the purse is
   emptied (any other unsaved progress made since the last save also
   survives death now).
4. **First removal after boot being a death left the dead body lying in the
   room.** `die()` ends with `call_out("remove", 0)`, where there is no
   `previous_object()`; `remove()` then did `seteuid(euid)` with an unset
   `euid`, so `free_locks()` (`FLOCK_D->...`) could not load the lock daemon
   (`Can't load objects when no effective user.`, `log/runtime`) and the
   removal aborted. Live proof on an unmodified tree: the old `/std/user#7`
   stayed in the quad next to the revived body in the cemetery. It only
   showed on a fresh process because any earlier `quit` loads `FLOCK_D`,
   which is why the 08-27 pass never saw it (and why a one-visitor WASM
   session is the likely victim). Fix: default `euid` to the body's own
   euid, then override from `previous_object()` as before.
5. **`suicide`: the "busy" flag was never released after an abort.**
   `confirm_suicide()` printed "Suicide attempt aborted." and set `busy = 1`
   (the reset in `pass_check()` is never reached), so after one `n` the
   command answered "presently busy" for every player until the daemon was
   reloaded; a player disconnecting at the prompt wedged it the same way.
   `busy` now holds the player in the dialog and is cleared on abort; a
   holder that is no longer interactive does not block others. Latent in
   this install (wizards cannot suicide) and reachable in `mortremains`,
   which has the identical file (fixed there too).
6. **A connection dropped at the "Press ENTER to continue" prompt raised an
   error in `net_dead()`.** The body has no environment yet, so
   `message(..., environment(), ...)` got `0` (`Bad argument 3 to EFUN
   message()`, `log/runtime`) and the rest of `net_dead()` (heart beat off,
   link removal) was skipped. That prompt follows every login, so closing a
   browser tab there hits it. Fixed with an `if (environment())` guard
   (also in `mortremains`, same code).

Verified on a pristine tree (`git archive` of the tracked files plus the
fixes, `log/` created as the site loader does) on a fresh driver process:
24 scripted checks pass (eval, bare help, mail compose/send/read, board post,
death + `pray` with no coin duplication and the corpse holding the gold,
suicide abort/retry/disconnect, exactly one body after death, one bank card
after death + revive, disconnect at the news pager and relogin), `log/runtime`
was never created, `log/catch` holds
only the boot-time `weather_d.c` preload miss. The same death sequence on an
unmodified copy reproduces bugs 3 and 4.

Also exercised and clean: death in combat while the connection is dropped
(net-dead body keeps fighting, reconnect re-attaches), wizard and non-wizard
ghost (`look`/`say` refused/`score`/`who`/`help`, `revive` vs cemetery
`pray`), quit as a ghost and relogin ("You suddenly realize that you are
still a ghost."), corpse retrieval, `say`/`tell`/`reply`/`shout`/`emote` with
`%s %d` and a 3000-character line, `finger`, board read/post, `ed`/`ls`/
`cat`/`cp`/`tail`/`mkdir`/`rmdir`/`rm`. Bank and `give` reject non-positive
amounts in code. Not fixed, documented: one `look at corpse` after a combat
death listed two blank `0` entries (not reproduced in four later deaths, no
error logged); the boot preload entry `/adm/daemons/weather_d.c` carries a
stale extension (the daemon loads on demand, room weather text works);
`finger leto` says "no such user" (a dormant 1990s wizard save with no
connection record). Formatter not run (minimal edits to files that keep their
original style). Test characters and mail/board data deleted by exact name;
the driver was killed by PID.

## Local run

```
cd libs/tmi2
~/src/fluffos/build-debug/src/driver config.fluffos
```

Game port: **40220**.

## 深度功能测试（§10.7，2026-10-03）— compile warnings

`scripts/lpc_warnings.py tmi2` found 961 diagnostics; 45 are left, all in the disabled or
scratch files listed in §4 (`usage_d`/`usage_i`, `I3-0505`, `channels0505`, `missile_spell_j`,
the wizards' `blah`/`doh`/`nntp`, `shsh`, `www`, `barney`, `istack`, `o_server`, `func_spec`,
`net/macros.h`). Mechanical (`--fix`): 420 `static`-turned-`nosave` functions made `protected` and
62 dropped the redundant `nosave`, 323 unused locals, 13 `varargs`, 2 bare returns, one range end,
one escape. The unused locals that the code only uses inside an `#ifdef`/`#if 0` branch
(`logind.lpc`, `prune_logdir.lpc`, `_debugmalloc.lpc`, both `_diff.lpc`, `_fref.lpc`,
`std/user.lpc`) had their declarations moved into the branch rather than deleted
(KB 04 §6.10).

Hand fixes, all verified against what the code was written to do:
- `std/living/spells.lpc` and `std/body/attack.lpc` both declared a global `target` (the spell's
  and the combat target); each file keeps its own, the spell one is `spell_target`. 22 monster
  files and `std/user.lpc` repeated the warning.
- `std/monster.lpc` redeclared `alias` after `std/body/alias.lpc`; its `create()` meant to empty
  the body's mapping ("no default aliases") but emptied a private copy, so `add_alias`/`remove_alias`
  on a monster indexed a zero. The redeclaration is gone (`call orc;add_alias;x;smile` works).
- `adm/daemons/ref_d.lpc` returned `(: $(tmp1), $(tmp2) :)` for the `(:ob,func:)` reference syntax;
  FluffOS reads that as a comma expression returning `tmp2`. It is `(: call_other, tmp1, tmp2 :)`.
- `std/lock.lpc` had `if (str == "none"); { pick_lock(...) }` (unreachable either way, now an `if`),
  `cmds/wiz/_goto.lpc` `!where | !objectp(where)`, `obj/tools/paintbrush.lpc` `for(parents;...)`.
- `std/cmd_m.lpc`'s `void clean_up()` is `int` (the driver's contract, and what the six command
  objects that override it return); `std/board/bboard.lpc` overrides `int clean_up(int)` with a
  no-op, `std/object/ob_logic.lpc` declares `set()` `int` like its definition, the
  `create_ghost()` prototypes in `monster.lpc`/`user.lpc` say `object`, and `cmds/std/_praise.lpc`'s
  `help()` is `mixed` (it prints and returns 1; `_bug`/`_idea` override it with a `string` one).
- `adm/daemons/flock.lpc` `#define PRIVATE nosave` is `protected` (two functions).
- `adm/etc/preload` listed `/adm/daemons/weather_d.c`; the file is `.lpc`, so the daemon was
  never preloaded and the boot logged `call_other() couldn't find object` on `log/catch`.
- `u/l/leto/ident.lpc` redefined `__tmi__` (`include/config.h` has it), `u/l/leto/smtp.lpc`
  redefined `OB_RESOLVER`.
Live as the seeded admin on a pristine tree: clean boot (no `log/catch`), `call`, `clone`, `stat`,
a fight with a cloned orc (and death), `help`, `help bug`/`praise`/`typo`/`idea`, `fref`, `date`,
`people`, `users`, the admin's `cast`/`spells` refusals; nothing on the console.

## 深度功能测试（§10.7，2026-10-05）— 主控 author_file()

驱动的 mudlib_stats 包在主控载入时调用一次 `author_file(<主控文件>)`，要求返回字符串，否则每次启动都打印 `author_file() in the master file does not work, using root_uid as fallback` 一行，网页版每位访客的终端里都看得到。本库 `adm/obj/master.lpc` 的 `author_file()` 只为 `/u/<字母>/<名字>/` 下的文件返回作者，其余返回 0。而且驱动传入的路径是 `"/"` 加上配置里的 `/adm/obj/master`，即 `//adm/obj/master`，sane 模式的 `explode()` 会保留一个开头的 `""`。`praise` 和 `find -author` 直接调用 `master()->author_file()`，把 0 当作“没有作者”，所以没有把 0 改成字符串。现在先去掉空段（`explode(...) - ({ "" })`），`/adm` 下的文件返回 `ROOT_UID`（与同文件 `domain_file()` 的 `adm` 分支一致），这样也回答了开机探测；`/u` 分支加了长度检查（原来 `/u/<x>` 这样的短路径取 `path[2]` 会越界出错，而 author_file() 在每个对象载入时都会调用）（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比（主控和 preload 全程），只少了这一行。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 4 处比较、0 处去后缀（如 `obj/tools/paintbrush.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

- 2026-10-10：`std/user.lpc` 的 `cmd_hook()`：上一轮把 `PROFILING` 用的 `before`/`after` 分开声明在第一个 `if` 里的 `#ifdef PROFILING` 中，而后面 `if` 之外的 `#ifdef PROFILING` 块也用它们——一旦启用 `PROFILING` 这个文件就编译不过。改为在函数开头的 `#ifdef PROFILING` 里一次声明（mortremains 同样处理）。
- 2026-10-10（续）：启用 `PROFILING` 编译 `std/user.lpc` 时还会撞上 `rsuage()`（`rusage()` 的笔误），一并改正；现在开、关 `PROFILING` 都能编译。

## Removed predefine `SAVE_EXTENSION` (2026-10-18, KB 04 6.11)

Older MudOS predefined `SAVE_EXTENSION` (`".o"`) in every LPC object; the FluffOS ChangeLog (COMPAT_BUSTER) removed it in favour of `__SAVE_EXTENSION__`. This lib never `#define`s it, so each file that names it was `Undefined variable 'SAVE_EXTENSION'` and the object never loaded. Now `__SAVE_EXTENSION__` (`scripts/lpc_fix_predefined_macro.py`): `adm/daemons/network/netmail.lpc`, `adm/daemons/virtual/o_server.lpc`, `obj/shells/shsh.lpc`. Loaded one by one with `lpcc` after the change: 2 pass, 1 still stop on another error (`adm/daemons/network/netmail`: syntax error, unexpected L_BASIC_TYPE, expecting L_ASSIGN or ';' or '(' or ',').

## Exits to rooms that do not exist, repaired from the room on the other side (2026-10-18, KB 06 7.257)

A room exit named a file the lib does not have, so the player was stuck (a typo, a renamed room, a numbered room the archive lacks). The room at the other end exists and its opposite exit points back, so that is where the exit was meant to go: `/d/Conf/room/centre` `south`: `/d/TMI/adminrm` -> `/d/Conf/room/entrance`. Every repaired exit now resolves to a file of the lib (`scripts/lpc_fix_dead_exits.py`; libs whose virtual rooms load anyway are left alone).

## `call_out_info()` 的每一项只有 3 个元素（2026-10-20，KB 06 §7.287）

驱动返回的是 `({ 物件, 函数, 延迟 })`，不带 call_out 的参数，旧代码读第 4 项 `info[i][3]`（`callouts` 指令、`calloutd`、`cod` 工具）一读就报 `Array index out of bounds`，指令从第一行起什么也打印不出来。改为 `(sizeof(info[i]) > 3 ? info[i][3] : 0)`（`scripts/lpc_fix_callout_info.py`）。改动：`/cmds/xtra/_callouts.lpc`（1 处）、`/obj/tools/aclock.lpc`（1 处）、`/obj/tools/cod.lpc`（3 处）。

## 深度功能测试（§10.7，2026-10-20）— 指令参数扫描

用 `scripts/playsweep.py`（KB 08 §10.16）把 `cmds/std` 的玩家指令按十种参数、再按十七种参数各跑一遍（880 + 1,760 行），再以种子管理员 `fluffos` 把 `cmds/{wiz,file,object,xtra,adm,ghost}` 的巫师指令跑两遍（1,350 + 2,700 行）：控制台上没有一条运行时错误；屏幕上只有三个真问题，都是原版 TMI-2 里有、这份压缩包里缺东西的指令：

- `party <未知动作>`（KB 06 §7.292）：`string help()` 只 `write()` 文字、返回 0，三处出口 `return notify_fail(help());` 因此报 `Bad argument 1 to notify_fail()`。`help()` 改成返回文字（TMI-2 的 `help` 指令本来就期望 `string help() { return ...; }`）。
- `show <频道> <mud>`（§7.293）：查询远端频道要用 Intermud-2 的名字服务器 `DNS_MASTER`（`/adm/daemons/network/dns_master`），压缩包里只有 Intermud-3，指令报 `call_other() couldn't find object`。先查文件在不在，不在就写 `Remote channel queries are not available on this mud.`。同名的 `DNS_MASTER` 另外只剩 `obj/shells/shsh.lpc`（shell 窗口里的 `telnet <mud>`）在用，没改；邮件的 `user@mud` 地址在 `mailer.lpc` 里先被 `Intermud mail is not yet supported` 挡住，到不了那里。
- `boardcheck`（§7.299）：写死的 25 块留言板里有 19 块（`/d/TMI/boards/*`）不在这份压缩包里，第一块缺的（`Imudboard`）就让整条指令中断。检查前先用 `file_size()` 过滤掉不存在的板（现在查 `/d/Conf/boards/*` 的 6 块）。

其余 `needed-escape`（`bug`、`describe`、`converse`、`mudlist`、`who`、`apropos` 的分页或编辑器提示，要 `q`、`~q`、`.` 才能关）是正常的。`dref me` 把管理员自己断开，也是它该做的。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 1 个存档共 1 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/data/adm/daemons/doc_d/Root.o`（1 处）（共 1 个存档）。

## 战斗探针（2026-10-22）：`obj/tools/barney.lpc` 的 `inherit` 在全局变量之后

`scripts/play_combat_probe.py tmi2 --account fluffos:... --clone ...` 克隆 `/obj/tools/barney` 时报 `10:9: Illegal to inherit after defining global variables`（`string *list; int which, lalala;` 写在 `inherit MONSTER;` 前面，老驱动不管）。把 `inherit MONSTER ;` 挪到全局变量前面，文件现在能加载。`googol` 一出来就走，`bozo` 不能被攻击（`You are not permitted to attack that.`），没有控制台错误。

## 深度功能测试（2026-11-03，www inherit-after-globals）

`obj/net/www.lpc` 在声明 nosave 全局之后才 `inherit OBJECT`，FluffOS 报 Illegal to inherit after defining global variables。把 inherit 挪到 include 之后、全局之前。证明：该类错误清零；www 可编译（余 Unused local）。

## 深度功能测试（2026-11-03，二参 move_object）

`adm/priv/blah`/`doh` 与 `u/l/leto/blah` 写 `move_object(this_object(), find_player(...))`；FluffOS 的 efun 只接受目标一参（§7.231）。改为 `move_object(find_player(...))`。证明：Too many arguments / 相关 side-effects 警告清零。

## 深度功能测试（2026-11-03，MACRO.0 浮点拼接）

`usage_d`/`usage_i` 写 `AVERAGING_NUM.0`（旧驱动把宏与 `.0` 拼成浮点）；FluffOS 当成成员访问。改为 `(AVERAGING_NUM * 1.0)`（KB 04）。证明：syntax error 清零；两文件可编译（余 float trunc 警告）。

## 深度功能测试（2026-11-03，channels0505 未声明局部）

`channels0505` 在 `#else` 分支对 `flag`/`channel`/`stat` 做 sscanf/赋值却未声明，报 Illegal lvalue / Bad assignment。在 `cmd_channels` 顶部补 `string flag, channel; int stat;`。证明：该类错误清零。

## 深度功能测试（2026-11-03，I3-0505 缺 socket.h）

归档里的 `I3-0505.lpc` 用 `SKT_STYLE_CONNECT_M`/`LISTEN_M` 却未 include `<socket.h>`（现行 `I3.lpc` 有）。补上。证明：Undefined SKT_STYLE_* 清零。

## 深度功能测试（2026-11-03，_go replace_string 类型）

`_go.lpc` 把 `tmp` 声明为 `mapping`，却把 `query("exit_msg/"+dir)` 的字符串塞进去再交给 `replace_string`——FluffOS 报 Bad argument 1。改为 `mixed tmp`。证明：_go 可编译。

## 深度功能测试（2026-11-03，missile_spell_j 字符串截断）

`missile_spell_j.lpc` 的 `tell_object` 丢了收尾引号，下一行再开了一段未写完的字符串（非法 `\`）。补上引号、去掉残段，并删未用 `hp`。证明：syntax/illegal-char 清零。

## 深度功能测试（2026-11-03，usage float trunc）

`usage_d`/`usage_i` 把 float `data[i]`/`max/scale` 赋给 int `max`/`limit`。`to_int()`（KB 04）。证明：Float truncated 警告清零。

## 深度功能测试（2026-11-03，istack LISTOBJFILE）

`istack.lpc` 仍写已更名的 `LISTOBJFILE`；`adt_defs.h` 现为 `ILIST_ADT`。改用宏。证明：Undefined LISTOBJFILE 清零。

## 深度功能测试（2026-11-03，netmail DISABALED 裸标识符）

`adm/daemons/network/netmail.lpc` 在 `#include <net/macros.h>` 前有裸标识符 `DISABALED`（本意 DISABLED）。FluffOS 把它当成待赋值名，随后头文件里的 `string htonn(...){...}` 函数体就报 `unexpected L_BASIC_TYPE`（原先误记为 macros.h 自身语法错）。删掉该标识符并注明。证明：netmail 单独加载 PASS；macros.h 诊断消失（697→698 compile）。

## 深度功能测试（2026-11-03，www 未用 alttmp）

`obj/net/www.lpc` 声明 `alttmp`，唯一用法在已注释掉的 ALT 解析块内。从声明去掉。证明：Unused local 清零。

## 深度功能测试（2026-11-03，create 无人 geteuid / objects 序）

四宿主 alone-scan 静默 FAIL：`terminal`/`memopad` 的 `geteuid(this_player())` 在无人时抛错；`sbsh` `initialize` 对 `OWNER=0` 调 `query_env`；virtual `template/room` 在 `::create()`（立刻 `reset`→`keys(objects)`）之后才 `objects=([])`。守卫 TP / 提前初始化 objects。证明：HEAD 四者 FAIL（runtime geteuid/call_other/keys Got 0）；树均 PASS。

## 深度功能测试（2026-11-03，adm/priv find_player(0)）

`adm/priv/{bird,dog,blah,doh,tk,cat,elephant}` 在 create 里对 `find_player("leto")` 为 0 时仍 `shadow`/`move_object`/`->process_input`，FluffOS 抛错。先取 `p` 再守卫；`elephant` 的 `call_other("open/bird")` 缺对象用 `catch`。证明：HEAD 七文件 FAIL；树均 PASS。

## 深度功能测试（2026-11-03，I3 socket bind catch + leto blah）

`I3`/`I3-0505` create 里 `clone_object(SOCKET, LISTEN…)` 在端口占用时 `error()`，alone-scan 整对象 FAIL；`catch` 包住两处 clone，仅有 router 时才 `send_startup_req_1`。`u/l/leto/blah` 同 adm/priv 的 `find_player("leto")` 守卫。证明：HEAD I3-0505/leto blah FAIL；树 PASS。余 intentional：www !TP、ed_guide previous_object、doc/func_spec、leto/nntp 缺头。

## 深度功能测试（2026-11-10，§7.358 log/ keep 行缺失）

`work/log/` 被 gitignore，`wasm_keep_dirs.txt` 里本库原先没有任何 `log` 行。直接开驱动时 `log/` 不存在：HTTP 守护进程 `create()` 写 `/log/http_errors`、登录 `complete_setup()` 写 `LOGIN_LOG`（`/log/USAGE`）、以及主控 `error_handler` 写 `/log/runtime` 全部因目录缺失抛错（错误处理器自己再写 runtime 二次失败）。玩法仍可进四方院子并走动，但登录日志与错误日志全断。`lpc_keep_log_dirs.py --apply` 加上 `log/adm/harass`，`gen_keep_dirs.py --merge` 补上父目录 `log`（及 `log/adm`）。证明：重建后零条 `/log` 权限错误，`/log/USAGE` 有登录行；`fluffos`/`FluffOS2026Admin` 进四方院子，`down` 到 Fooland，quit/relogin 正常。


## 深度功能测试（§10.7，2026-11-11，TMI-2 quad→Fooland）

pristine + build-debug，port 40220。`scripts/play_login.py` 注册。

- **流程**：名/确认/密码×2/性别/种族 dwarf/email/真名 → news → TMI-2 四方院子；`look`/`score`/`i`；`down` 进 Fooland；`quit`。
- 驱动 stdout 无 `*Error`/`Wrong permissions`/`Could not open`。本轮无新编程缺陷。
- 本轮跳过：`wilderness`/`spacemud`/`lima`（本机无 `~/src/fluffos-wilderness` / `fluffos-lima`）。

## 新闻归档与驱动日志目录补全（2026-11-15，KB 06 §7.384）

`scripts/wasm_keep_dirs.txt` 补齐 `data/adm/daemons/news/archives` 与 `log/driver`（`data/mail/mbox` 已有 `mail_package.lpc` 的 `mkdirs()` 按需建目录）。`lpcc_eval.py` `/data/adm/daemons/news/archives/zztest` 修前 FAIL → 修后 `ZZRES=1` PASS；`play_boot.sh` clean。
## 深度功能测试（2026-11-29 Readiness Pass Wave 14）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=2`、`relogin=in:0`）。
- **实机漫游与指令集**：`play_walk_probe.py --moves 30` 遍历 18 间房、0 异常；`lpc_load_census.py --cmds` 80/80 全部通过（0 警告）。本轮未发现新增代码缺陷。

## 深度功能测试（2026-12-01，Readiness Pass 2 Wave 14 实机全指令与战斗巡检）

- 使用 `scripts/play_sweep_many.py --probe sweep --shapes quick` 与 `--probe combat` 巡检：实机指令与战斗均 0 运行时错误（`eval` 按设计编译玩家输入的 LPC 表达式）。

## Readiness C2 Wave 26 (2026-12-20)
- `play_survey.py --relogin`：`in`（`10` 步，`0` 错误，`in:0`）。
- `play_walk_probe.py`：`20` 房间 / `40` 步 / `0` findings；`play_combat_probe.py`：`22` 回合 / `0` findings。
- `play_sweep_lib.py --shapes one`：`0..125` 超时于 `240s`（`0` 控制台错误）；尾扫 `--start 125` 完成（`76` 行，`3` 项 `needed-escape`，`0` 控制台错误）。
- `lpc_warnings.py`：`711` 编译通过 / `4` 失败；`0` 条警告。
- 结论：clean，无源码改动。
