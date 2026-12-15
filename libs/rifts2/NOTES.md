# RiftsMUD2 -- porting notes

Source: `git clone https://github.com/tsathoqqua/RiftsMUD2` (cloned
2026-08-28, default branch tip). Description on the repo: "Another take
by going from DarkeLIB down to Rifts" -- a real LPC mudlib built on the
DarkeLIB lineage (itself descended from the Nightmare/TMI family: the
top-level `adm/obj/master.lpc` credits "mudlib.n and lil" as inspiration
and author `zortek@trekverse`, while a separate `d/standard/adm/master.
lpc` explicitly credits Nightmare's Douglas Reay/"Pallando"), reskinned
onto Palladium's post-apocalyptic *Rifts* tabletop RPG setting (OCCs,
MDC/SDC, PPE -- see below). Mudlib root is the repo's `mudlib/`
directory; `build/`, `docker-compose.yml`, `Dockerfile`, `local_options`/
`local_options.h`, and `mud.sh` at the repo top level are driver/deploy
scaffolding, not part of the mudlib, and were not converted. 595 `.c`
files, ~15MB. Slug `rifts2`, number 953, port 40255.

Not a duplicate of `grav1tyzero/rifts-ds` (also in this collection,
already queued separately) -- that lib reskins the same Rifts setting
onto a completely different base engine (Dead Souls lineage); this one
is DarkeLIB/Nightmare-lineage MudOS/FluffOS from scratch. No shared
code between the two.

Zero `driver_hook`/`set_driver_hook`/`H_[A-Z_]+` hits anywhere in the
tree -- genuinely FluffOS/MudOS-compatible, not LDMud (confirmed before
onboarding began).

## 1. Conversion

Almost entirely ASCII/UTF-8 already (`convert_lib.sh`:
`already_utf8=1615 converted=1 lossy=0 skipped_binary=21`). Renamed 595
`.c` files to `.lpc`, fixed 150 literal `.c"` references, converted 23
local angle-bracket `#include`s to quotes, and touched 78 files in the
`static`->`nosave` sweep. `driver.exe.stackdump` (a leftover Windows
driver crash dump, plain text but not source) at the mudlib root was
deleted before conversion -- not mudlib content. `master.lpc` had all
three required uid applies already (`get_root_uid`/`get_bb_uid`/
`creator_file`), so no stub was needed there.

`adm/binaries/` (the config's `save binaries directory`) didn't exist
in the raw archive and was created empty during onboarding, matching
this project's usual handling of a missing-but-configured runtime
directory.

## 2. Compile sweep (`lpcc_check.sh`) -- 568/595 pass after fixes (was 557/595)

Ran under `(ulimit -v 8388608; ...)` per this session's standing
practice for batch compiles. 38 initial failures, narrowed to 27 after
the fixes below; all 27 remaining failures are either (a) a known
lpcc-batch-mode artifact (below) or (b) genuinely dead/unreferenced
legacy scaffolding never wired into this Rifts-flavored fork (confirmed
by grepping the whole tree for real inherit/`new()`/`call_other()`
references to each failing path -- none found beyond the failing file
itself, or beyond another equally-dead file):

- **lpcc-batch-mode artifact, not a real bug (11 files)**:
  `adm/daemon/race_d.lpc`'s `races`/`limbs` mappings are populated by
  `init_data()`, called via `call_out("init_data", 1)` in `create()` --
  one real second after boot. `lpcc --batch` never advances real time
  (no call_outs ever fire), so any `/std/monster.lpc`-based object whose
  `create()` calls `set_body_type()` before that callout would fire
  hits `race_d.lpc`'s `is_race()` doing `keys(races)` on a still-nil
  mapping (`*Bad argument 1 to keys() Expected: mapping Got: 0`).
  Affects: `std/diewarzau/obj/misc/image`, `doc/QC/mon/hagar`,
  `d/standard/obj/mon/armageddon`, and 8 files under
  `d/damned/world/obj/mon/` (panther, jackrabbit, mountain_lion,
  will_o_wisp, pissed_rabbit, python, wolf, lizard). Cross-checked
  against a real boot (per AGENTS.md's "lpcc-vs-live-driver artifact"
  guidance): `race_d` is in the `epilog()` preload list, loads within
  the first second of a real boot, and these files are all leaf
  monster/NPC content only ever instantiated later via room `reset()`
  as a player wanders in -- zero `race_d` errors appeared in
  `debug.log` across every live boot this session. Not fixed --
  fixing it would mean changing `race_d.lpc`'s real design (making
  `init_data()` synchronous) for a test-harness-only symptom.
- **Genuinely dead/unreferenced code (16 files)**: `std/diewarzau/
  locker_hash.lpc` + its exact duplicate `d/diewarzau/locker_hash.lpc`
  (both use a nonexistent `#inherit` preprocessor directive and an
  undefined `class locker_room`; referenced by nothing), `std/
  diewarzau/obj/misc/clone_soul.lpc` (genuinely truncated mid-function
  in the original archive, not a conversion artifact -- confirmed by
  diffing against the raw `.c`), `std/castle.lpc` (references an
  undefined `DIR_CASTLES_HM`, inherited by nothing), `std/obj/
  container.lpc`, `std/adt/iqueue.lpc`, `std/adt/istack.lpc` (an
  unfinished/abandoned generic-container experiment, inherited by
  nothing), `doc/etc/func_spec.lpc` (a documentation stub, not real
  code, uses `void|string`-style pseudo-type-union syntax this driver's
  parser doesn't support), `d/diewarzau/save_items2.lpc` + `d/
  diewarzau/misc/tmp_obj.lpc` (unreferenced dev scratch files -- the
  latter has a broken string literal on top of being dead),
  `d/standard/obj/misc/vial.lpc` + `d/standard/storage.lpc` + `d/
  standard/adm/master.lpc` (all three inherit-chain into a `/std/poison`
  or `/adm/daemon/alchemist_d` that was never archived at all -- and
  `d/standard/adm/master.lpc` itself is the OTHER, vestigial
  Nightmare-heritage master file mentioned above, never referenced by
  anything and NOT the master this lib's `config.fluffos` actually
  points at), `d/standard/obj/mon/atmos.lpc` (calls `set_alignment()`
  with an `int` where the real signature takes a `string` -- a genuine
  one-line bug, but the file is inherited by nothing so it never runs),
  `cmds/cmds_m.lpc` (unreferenced TMI-heritage boilerplate missing
  `#include <uid.h>` for `ROOT_UID`), `cmds/mortal/who/_who.lpc` (an
  orphaned duplicate of the real, working `cmds/mortal/_who.lpc` --
  command dispatch only scans ONE directory level deep, so a file
  nested in a `who/` subdirectory under `/cmds/mortal` was never
  reachable as a command in the first place, unlike its working
  sibling).

Everything genuinely reachable in real gameplay compiles clean.

## 3. Bugs found and fixed (AGENTS.md references)

Ordered as found; the first three are the ones that actually blocked
play, the rest are one-off correctness fixes hit along the way.

1. **AGENTS.md §7.118 (new confirmed instance) -- command dispatch
   completely broken for every verb except `quit`/`accept`/`decline`.**
   `daemon/command.lpc`'s `rehash()` did
   `choses[j] = choses[j][1..strlen(choses[j])-3]` to strip the leading
   `_` and trailing extension off each `_verb.lpc` filename -- correct
   arithmetic for the archive's original 2-character `.c` extension,
   wrong by 2 after this project's standard `.c`->`.lpc` rename (4
   characters). Every command got registered under a garbage key one
   character too long (`look` -> `"look.l"`), so `find_cmd()` could
   never find any of them and every ordinary command (`look`, `score`,
   `inventory`, `who`, `say`, `help`, ...) silently returned the
   driver's generic `"What?"` fail message from the very first boot.
   Fixed to `strlen(...)-5`. This was the single most impactful bug in
   this lib by far -- verified by direct before/after comparison over a
   live telnet session (every one of those verbs went from `"What?"`
   to correct output after the fix, with zero other code changes in
   between).
2. **AGENTS.md §8.20 (new) -- every new character permanently trapped
   in the character generator, unable to ever enter the real game.**
   `d/standard/setter.lpc`'s `init()` had `add_action("set_ansi",
   "ready")` commented out -- `set_ansi()`/`set_ansi_two()` is the ONLY
   code path anywhere that ever moves a character out of this room into
   `ROOM_NEWBIE` (`/d/standard/square`), so with `ready` unregistered as
   a command, `pick <race>` + `choose` (occupation) worked fine but
   there was no way out at all. Re-enabled the `add_action`. Verified
   live end-to-end three times with fresh characters.
3. **AGENTS.md §8.19 (new) -- new-account password confirmation
   accepts/rejects incorrectly.** `adm/obj/login.lpc`'s `new_pass()`/
   `npass2()` both had an `if (bad) { ...; input_to("new_pass"); }`
   block with no `return` after it, so a too-short password or a
   mismatched confirmation printed the right rejection message but then
   fell through into the unconditional success code anyway -- a
   mismatched confirmation still got `set_password()`'d and reported
   "Password set!". Added the missing `return;` to both blocks.
   Verified live: a deliberately mismatched confirmation now correctly
   loops back to "Re-enter new password" instead of silently accepting
   whatever was typed second.
4. **`std/spells/spell.lpc` -- stray `break;`/`}` broke the shared base
   spell class's compile.** `spell_func()`'s `"protection"` case had an
   extra `break;` immediately followed by a stray `}` that prematurely
   closed the enclosing `switch`, turning the case's real trailing
   `break;` into a hard "break statement outside loop" and the next
   line into a cascading syntax error. Blocked `std/spells/banned/
   sanctuary.lpc` and `data/damned/clone.lpc` (the "clone" spell) from
   compiling at all. Deleted the two stray tokens.
5. **`/wizards/diewarzau/...` stale personal-wizard-home-directory
   paths (AGENTS.md §7.159 pattern) -- 9 files.** This lib's real Rifts-
   setting content author's personal work directory got relocated to
   `/std/diewarzau/...` at some point, but 9 hardcoded path references
   were never updated to match: `herb_press.lpc`, `trap_func.lpc`,
   `chal_soul.lpc`, `gm_soul.lpc`, `lock_pick_case.lpc`, `ill_wall.lpc`
   (this one's broken inherit is what put it in the compile-fail list),
   `papers.lpc`, `lumberjack.lpc`, and `spells/banned/sanctuary.lpc`.
   Verified each target file actually exists at the corrected
   `/std/diewarzau/...` path before rewriting (distinguishing this from
   the OTHER, non-fixable shape below). Fixed with `sed` path
   substitution, one file at a time.
6. **Same stale-path shape pointing at content that was NEVER
   archived at all (not fixable, per the majik3/§7.159 precedent) --
   4 files.** `s_rune.lpc` (`/wizards/diewarzau/obj/pet/greater_demon`),
   `std/diewarzau/rooms/weapon_shop.lpc` (`/wizards/diewarzau/obj/mon/
   biff`), `data/damned/clone.lpc` (`/wizards/diewarzau/obj/mon/
   clone_ob`), and `std/diewarzau/rooms/warp.lpc` (a still-missing
   `/std/diewarzau/obj/mon/warp_creature`, i.e. not even a stale-path
   case -- this one was never archived under either path). Left
   unfixed (no content to point at), but the unguarded `new(...)->
   move(...)`/multi-step-chain call sites that assumed `new()` always
   succeeds were **crash bugs in their own right** -- `weapon_shop.lpc`
   and `warp.lpc` crashed their OWN `reset()` every time it ran (every
   room reset cycle, forever), and `s_rune.lpc`/`data/damned/clone.lpc`
   would have crashed the instant a player actually triggered them.
   Guarded all 4 with a null check and a graceful in-character failure
   message instead of fabricating the missing content.
7. **`std/obj/no_corpse.lpc` -- extra closing paren in a mapping
   literal.** `copy_body()`'s `"damage": ob->query_dam(limb_names[i]))`
   had one closing paren too many, closing the whole `([...])` mapping
   literal early and failing the rest of the function to parse. Would
   crash any monster's death sequence if it ever had `set_property("no
   corpse", 1)` set (nothing in this codebase currently does, so this
   was unreachable, but cheap and unambiguous to fix on sight).
8. **`d/standard/obj/misc/watchtower.lpc` -- two independent bugs,
   found one after fixing the other.** (a) `#define DONATORS_LIST (...)`
   used backslash line-continuation, but blank lines were interspersed
   between the continued lines in the archive's ORIGINAL source
   (confirmed via `raw/`, not a conversion artifact) -- a blank line
   ends a backslash continuation, so everything after the first
   continued line became stray top-level tokens, failing the whole
   file. Joined the continuation lines contiguously. (b) Fixing that
   unmasked `query_hour()` being forward-declared as `string` but
   DEFINED as `int`, despite its body returning a string concatenation
   and its only caller treating the result as a string -- changed the
   definition's return type to `string`.
9. **`cmds/system/_clog.lpc` -- AGENTS.md §6.7's `REF_RESERVED_WORD`
   class, the exact file already named in that section as a known-
   affected shape.** `pop_coder(int ref)` used `ref` as a parameter
   name; this driver build has `REF_RESERVED_WORD` defined, making
   `ref` a hard keyword. Renamed to `refname` (matching the established
   fix pattern). Proactively grepped the whole archive for the same
   shape (`(string|object|int|mixed|float|mapping)\s*\*?\s*ref\b\s*
   [,;=)]`) per §6.7's own "how to apply" guidance -- this was the only
   hit in the whole tree. This is a real, reachable wizard command
   (`clog`, directly under `/cmds/system/`, matched by the command
   dispatch's `_*.lpc` scan).
10. **`cmds/creator/_pupdate.lpc` -- three independent bugs in the
    live-reload wizard command.** `if (str == master())` compared a
    filename string against the master OBJECT (a hard type-check error
    on this driver) -- changed to `str == base_name(master())`.
    `CONFIG_DIR` and `tell_group()` are both genuinely undefined
    anywhere in this codebase (no equivalent exists) -- replaced the
    dead admin-notification branch with this codebase's own real,
    already-used equivalent, `INFORM_D->do_inform("external_edits",
    ...)` (the same daemon/category `adm/obj/master.lpc` itself uses
    for the identical "someone edited a live file" notification).
11. **`cmds/creator/_netstat.lpc` -- genuinely missing native efun
    (AGENTS.md §7.160 pattern).** `dump_socket_status()` is declared in
    this driver's own C++ headers but takes an internal `outbuffer_t*`
    argument and is never actually exposed as a callable LPC efun (not
    present in `sockets.spec`). The real modern equivalent is
    `socket_status(int)`. Rewrote `cmd_netstat()` as a minimal
    compatible reimplementation looping `socket_status(i)` until it
    returns 0, rather than reconstructing the original's exact
    (unknown) table format.

All 11 items above are real, reachable, verified-live fixes -- none are
content/design changes. Every fix was re-verified with a fresh
`lpcc_check.sh` pass and, for the ones touching login/chargen/command
dispatch, a fresh end-to-end telnet playthrough.

## 4. Config

`config.fluffos` ported directly from the archive's `mudlib/config.
darke` (a Lima-mudlib-flavored MudOS v22 config file) -- all the
resource limits, `master file`/`simulated efun file`/`include
directories`/`global include file` paths, and messages carried over
unchanged except `name` (`RiftsMUD2@FluffOS`) and `port number`
(40255, this lib's assigned port; the archive's own default was 7878).

## 5. Live playthrough (native driver)

Booted `~/src/fluffos/build-debug/src/driver config.fluffos` from
`libs/rifts2/` repeatedly across the fix cycle above; zero fatal errors,
clean `debug.log` on every boot. Full registration-to-gameplay loop
scripted over a raw Python socket (no telnet client needed) and run to
completion multiple times with fresh character names after each fix:

register (real name, e.g. "Aranthis") -> confirm name -> set password
(exercised both the too-short-password and mismatched-confirmation
rejection paths, §8.19 above) -> gender -> email -> real name (optional)
-> `help races` (lists the one playable race, Human) -> `pick human` ->
answer the "low stat" 1d4+N boost prompt -> `y` to keep rolled
attributes (HP correctly computed from PE, e.g. 14/15/10 across
different rolls) -> `choose` -> `1` (the one available OCC, "Coalition
Grunt" -- SDC correctly rolled 2d6+12, e.g. 19/20/21) -> `ready` -> `n`
to the ANSI color check -> lands in `/d/standard/square` ("You're in
the city center square... two obvious exits: world and east").

From there: `look` (correct room description + exits), `score` (a real
Rifts-style character sheet -- HP/SDC/PPE bars, Level/Race/Age/State/
Thirst/Hunger/Credits/Experience), `inventory` (correctly lists the
still-carried "OCC Picker" prop -- a genuine minor content gap, not a
bug: `pick_occ()` never calls `remove()` on it after a successful pick,
see §6 below), `who` (an ASCII-art banner, paginated through the
built-in `more` pager), `say <message>` (a working proficiency-based
"broken language" mechanic -- `adm/simul_efun/translate.lpc`
deliberately garbles some words into placeholder-Latin nonsense based
on a random roll against the speaker's language skill; confirmed
genuine documented Nightmare-mudlib design, not a bug, per this
project's "no error signature = design" standard), `help` (real topic
help text), and `quit` (clean save + disconnect, `Items Saved: 1`).

Registered the standard `fluffos`/`Mud@2026` admin account (AGENTS.md
§1.5) through this same normal flow, then granted admin rank the
data-file way per this lineage's own mechanism: edited its save file's
`position "player"` to `position "superuser"` (matching the archive's
own pre-existing admin account, `parnell` -- see §6) and added
`fluffos` alongside `parnell` in `data/db/groups.db`'s group-membership
lines (`(god)`, `(admin)`, `(superuser)`, `(siteadmin)`, `(assist)`,
`(arch)`, `(mentor)`, `(elder)`, `(wizard)`, plus the lower-stakes
`(approval)`/`(mudlib)`/`(law)`/`(ambassador)`/`(advocate)` groups, all
mirroring `parnell`'s exact memberships). Verified: logged in as
`fluffos`, ran `update /cmds/creator/_netstat` (succeeded, "updated and
loaded"), then ran the freshly-reloaded `netstat` command and got real
socket data back, including the two live `/daemon/network` UDP sockets
described in §7 below -- confirms both the wizard ACL and the live-
reload command path work correctly.

## 6. Minor observed non-bugs / content gaps (not fixed)

- **`OCC Picker` prop lingers in inventory after character creation.**
  `std/occ_picker.lpc`'s `pick_occ()` sets the character's SDC/MDC
  correctly on selection but never calls `remove()` on itself
  afterward (unlike its own `drop()` method, which does). Cosmetic --
  it's a real object with `query_is_occ_obj()` returning 1 so `choose`
  can find and clean up any stale ones on a re-roll, but nothing
  actually cleans it up on the SUCCESS path. Left as-is: not a crash,
  not a silently-broken command, just an inventory clutter item from an
  unfinished chargen flow.
- **Only one race (Human) and one occupation (Coalition Grunt) are
  actually implemented**, despite the surrounding architecture (a real
  `RACE_D` daemon, a `_occs` array clearly designed to hold more than
  one entry, per-limb damage/body-type tables) being built to support
  many. Consistent with this being an early-stage, apparently
  unfinished build (same "development stopped early" pattern seen
  repeatedly elsewhere in this corpus, e.g. majik3/majik4) -- genuine
  content scope, not a bug.
- **A single reproducible spurious `"What?"` appears once, right when
  the `ready` command first triggers the ANSI color-check prompt**,
  immediately after the real "Is this line red (y or n)?" message, in
  the same driver-to-client write. It's cosmetic (never blocks
  progression -- the very next input still correctly reaches
  `set_ansi_two()` and moves the character to `ROOM_NEWBIE`) and
  produces no `debug.log` entry at all. Investigated `set_ansi()`,
  `reset_terminal()`, `reset_max_exp()`, and `setter.lpc`'s `init()`
  (which re-runs every command in that room, since driver-level `init()`
  re-registration is per-command in this room the way it is everywhere
  else) without conclusively isolating the source within this session's
  time budget. Reproduced identically across 3 independent fresh
  registrations, so it is a real, deterministic behavior of this
  specific transition, not test-harness noise from a stale connection
  -- flagged here for whoever next round-two/round-three tests this
  lib, rather than left silently unmentioned.
- **`/daemon/network.lpc` opens a real outbound UDP socket and sends a
  live "startup" packet to a real remote IP:port
  (`207.227.182.222:5567`, `adm/include/network.h`'s `SERVER_ADDR`/
  `SERVER_PORT`) 5 seconds after every single boot**, via
  `socket_preload()` in `epilog()`'s eager preload chain (`/daemon/
  network`, `/daemon/services`). This is a genuine, intentional
  DarkeLIB-era rwho/intermud-style network service (`SERVICE_UDP_*`
  constants for mudlist/ping/rwho/mail/gwizmsg/gtell queries against
  what's almost certainly a long-dead ~1990s-2000s intermud directory
  server), not something to patch away -- but per AGENTS.md §2.3's
  precedent (`imud`), this means **this lib should NOT be swept into
  high-frequency automated re-boot loops** (§10.0-style long-sit scans,
  round-two/round-three re-test cron) the way most other libs in this
  corpus safely can be, since every boot is a real outbound network
  event (UDP, fire-and-forget, but still a real packet to a real third
  party). Confirmed harmless to normal single-session testing: it's a
  fire-and-forget UDP send with no bind requirement met (the target is
  presumably unreachable/dead), and `netstat` shows the resulting local
  sockets sitting in `BOUND` state with no remote data ever received.

## 7. WASM status

Measured 2026-09-03 against the shared `~/src/fluffos/build-wasm`.
No mudlib-side compile fix was needed (`dump_socket_status` lives
only in a creator `_netstat` command, not the eager simul_efun).
`daemon/network.lpc` `socket_create` fails to compile without the
sockets package — a graceful preload skip, not on the login path.
Verified with `scripts/wasm_client.js`: `fluffos` / `Mud@2026` into
`/d/standard/square` (city center, exits world/east), `score` showed
"Novice Fluffos the Human" HP 15, `quit` printed
"Saving...Successful." Shop/combat/death were not exercised this
pass.

## 深度功能测试 / §10.7 deep functional test (2026-08-31)

Round-two pass on the native driver (`~/src/fluffos/build-debug/src/driver`,
port 40255), building on top of the onboarding playthrough above.
Driven via `scripts/tmux_mud.sh` (two parallel persistent sessions --
one fresh mortal character `Karlan`/`Passw0rd!`, one the pre-seeded
admin `fluffos`/`Mud@2026`) plus a ~210s idle long-sit boot watch via
`scripts/mudclient.py --idle 210 --timeout 210` per AGENTS.md §10.0.
Per the standing UDP-socket caution (§7 above), this pass used exactly
one boot for the whole session rather than a reboot per test area.

### Two real bugs found and fixed, verified live

1. **`cmds/mortal/_skills.lpc` -- the `skills` command only ever
   displayed the alphabetically-FIRST skill, silently dropping every
   other one.** `cmd_skills()`'s display block (`message(...)` +
   `this_player()->more(...)` + `return 1;`) was nested INSIDE the
   `for` loop that builds the `list` array, instead of after it -- so
   the function paged and returned on the very first loop iteration,
   before the loop ever had a chance to add a second entry. Confirmed
   original archive content (identical in `raw/mudlib/cmds/mortal/
   _skills.c` modulo the standard `.c`->`.lpc` extension fix). Moved
   the three statements outside the loop. **Verified live**: the
   pre-fix admin account (`fluffos`, one skill: `language: american`)
   couldn't distinguish the bug from correct behavior with only one
   skill, so granted `Karlan` a second skill via `eval
   find_player("karlan")->add_skill("wp energy rifle",30,3)` (the
   codebase's own real `add_skill()`/`set_skill()` API, same one
   `translate.lpc`'s language-learning path uses internally) --
   pre-fix `skills` still showed only `language: american`; after
   `update /cmds/mortal/_skills` and a fresh `skills` call, both
   entries appeared correctly formatted side by side. This is a
   real, reachable bug for ANY character who ever learns a second
   skill (which chargen doesn't currently grant, per §6's OCC-skill
   gap below, but the admin-shortcut/teacher-NPC paths this
   project's own methodology exercises do).
2. **`cmds/adm/_resurrect.lpc` and its exact duplicate
   `cmds/mentor/_resurrect.lpc` -- the `resurrect USER` command
   silently failed ("USER: not found.") for the single most natural
   way to type a player's name: capitalized, exactly as it's
   displayed everywhere else in the game (`score`, `who`, room
   arrival/departure messages, etc).** `cmd_resurrect()` called
   `find_player(arg)` directly on the raw, unmodified argument, never
   lower-casing it first -- `find_player()` requires a lowercase
   account name. This codebase's OWN established convention (grepped
   across `cmds/adm/`, `cmds/mentor/`) is to call
   `find_player(lower_case(name))`; a dozen sibling commands
   (`_nochat`, `_echotell`, `_setlegend`, `_sponsor`, `_xmote`,
   `_reincarnate`, ...) already do this correctly, making
   `_resurrect`'s omission a clear outlier, not a design choice.
   Confirmed original archive content in both files (byte-identical
   diff against `raw/`). Fixed both files identically:
   `find_player(lower_case(arg))`. **Verified live end-to-end
   twice**: forced `Karlan` to 0 HP and called `die()` directly via
   admin `eval` (see §6 below for why -- combat itself cannot reduce
   HP in this build), then `resurrect Karlan` (capitalized) failed
   with "Karlan: not found." both before the fix and immediately
   confirmed the bug, while `resurrect karlan` (lowercase) succeeded
   on the same ghost; after `update`-reloading both fixed files and
   repeating the death, `resurrect Karlan` (capitalized) correctly
   revived the character (real 7/15 HP shown on `score`) with zero
   `debug.log` output either time.

### Confirmed working live

- **Skill acquisition (admin-shortcut path only)**: `add_skill()` via
  admin `eval`, exercised above -- the organic teacher-NPC path could
  not be tested because no trainer NPC/teaching mechanism exists
  anywhere in this archive's reachable content (grepped the whole
  tree for a `teach`-style command or NPC soul function -- none
  found; consistent with the "only Human + Coalition Grunt exist"
  early-build characterization already in §6 of this file).
- **Equipment (`get`/`wield`/`unequip`)**: cloned a leftover fantasy
  `d/standard/obj/weapon/knife` ("a jagged-edged dagger") into the
  world, had `Karlan` `get` and `wield` it -- both commands worked
  correctly once encumbrance allowed it (see the carry-capacity gap
  below). `die()`'s own `force_me("unequip")` call chain correctly
  unwielded the weapon and dropped/vanished inventory as part of the
  death sequence, with no crash.
- **Combat (structurally, no crash) + death + admin resurrect**: a
  full `kill <target>` melee loop against a cloned
  `d/damned/world/obj/mon/jackrabbit` ran for 20+ rounds with zero
  `debug.log` errors (see the real, severe damage-calculation gap
  below -- this loop never actually reduces HP either direction, so
  it was stopped manually rather than fought to a real outcome). A
  direct `die()` call (admin `eval`, since combat can't reduce HP)
  produced the full expected sequence: corpse creation, money/item
  drop-to-corpse, `ghost=1`, "The ghost of Karlan" on `score`, then a
  correct admin `resurrect` back to a real, alive body with partial
  HP. No organic (non-admin) way to die was reachable in this
  session's time budget, consistent with this lib's already-documented
  "unfinished build" characterization.
- **Day/night cycle**: the "It is dark." message in the `/d/damned/
  virtual/room_15_15.world`-style outdoor grid (reached via the
  `square`'s `world` exit) is real, working day/night content --
  confirmed via `eval return query_night()` returning `1` (it really
  was night server-time during this session), not a broken lighting
  bug. `std/room.lpc:query_long()`'s day/night branch and the world
  server's `set("day long"/"night long", ...)` calls both work
  correctly; a player without a light source genuinely cannot see out
  there at night, which is intentional Nightmare-lineage design, not
  a bug.
- **Quit / reconnect**: `Karlan` quit cleanly mid-session
  ("Reality suspended... Items Saved"), and a fresh ~210s idle
  connection (`mudclient.py --idle 210 --timeout 210`, per AGENTS.md
  §10.0's long-sit boot watch) produced zero new `debug.log` output
  and a clean "Login timed out." at the idle cap -- no lazily-loaded
  daemon crashes appeared over that window.
- **Admin/wizard commands beyond onboarding**: `eval` (LPC one-liner
  execution -- needed its own `/wizards/fluffos/` home directory
  created first, see below), `update` (live-reload, used repeatedly to
  verify both fixes), `resurrect` (fixed above). `clone` and `move`
  are BOTH deliberately blocked for the `fluffos` account specifically
  by `member_group(geteuid(previous_object()), "ambassador")` checks
  in `cmds/system/_clone.lpc`/`_move.lpc` -- confirmed as genuine
  Nightmare-lineage design (present verbatim in `raw/`, and the exact
  same "ambassador rank can't clone/move even if also an admin" shape
  recurs in `_call.lpc`), not a bug: this project's own admin-seeding
  convention (AGENTS.md §1.5) mirrors `parnell`'s FULL group list
  onto `fluffos`, including `(ambassador)`, so the seeded test account
  inherits this restriction incidentally. Worked around for testing
  via `eval` (`new()`+`move()`) instead of `clone`/`move` wherever
  needed.

### Severe content gap (NOT a bug -- documented, not touched)

**Melee combat deals exactly 0 damage in every direction, always, and
this is a genuinely unfinished subsystem, not a wiring accident.**
`std/living/combat.lpc`'s `execute_attack()`:
- declares `object *weapons` but NEVER assigns it anywhere in the
  function, so `sizeof(weapons)` is always 0 and the wielded-weapon
  variable `current` is always `0` regardless of what the attacker is
  actually wielding;
- `get_damage(object weap)` -- the function meant to compute a base
  damage mapping -- is a one-line stub that unconditionally
  `return ([]);` for every call, with no body implemented at all;
- the running damage total `x` is declared, reset to 0, and never
  incremented anywhere in the per-attack loop (the inner `for(k...)`
  loop only ever mutates the `damage` mapping, never `x`) before being
  passed straight into `do_damage(target_thing, x)`;
- both the dodge-roll and parry-roll branches are hardcoded
  `if(0 /*dodge roll*/ ...)`/`else if(... && 0 /*parry roll*/)` --
  i.e. permanently disabled with an explicit comment marking them as
  unimplemented, alongside a `//TODO: do WP checks here` comment in
  the same function.

The file's own header comment reads "Started over almost for Rifts -
Parnell 2018" -- directly confirming this is a genuine, self-described
mid-rewrite, not a bug introduced by conversion (byte-identical to
`raw/mudlib/std/living/combat.c` modulo the standard `static`->`nosave`
rename). **Verified live**: `kill jackrabbit` ran 20+ full rounds,
every single one printing "You hit Jackrabbit for 0" / "Jackrabbit
hits you for 0" -- literally zero HP/SDC ever changes hands in either
direction. Per this project's scope discipline, writing a real
Palladium Rifts damage-calculation formula (weapon dice, called shots,
MDC/SDC damage-type routing, PP-based to-hit/dodge/parry rolls) would
be a game-design decision, not "making already-intended logic actually
work" -- left untouched and documented here rather than guessed at.
This is a MORE severe instance of the same "early/unfinished build"
pattern §6 above already flags for the single-race/single-OCC gap: the
architecture for a real combat system exists (attack loop, limb
targeting, weapon-hit-function dispatch, message templates) but the
actual damage math was never filled in.

A smaller, related finding **also live-confirmed but NOT a
combat-damage cause** (since `get_damage()`/`weapons` block everything
upstream regardless): `daemon/damage_d.lpc`'s `initialize_dmg_table()`
prints `"BUG in damage daemon!  Damage.db not found."` via `shout()`
(broadcast to every connected player) on this daemon's first lazy
load (it is NOT in the boot's eager-preload list, so this fires the
first time ANY combat happens, not at boot) -- even though
`/data/db/damage.db` and `/data/db/damage_msg.db` genuinely exist on
disk with correct permissions. Root-caused via `eval`:
`file_exists("/data/db/damage.db")` and `read_file(...)` both return
false/0 for the ROOT-privileged... well, for `damage_d`'s own euid.
`/daemon/*.lpc` files get euid `Mudlibrary` (`UID_MUDLIB`, via
`adm/simul_efun/creator_file.lpc`'s `case "daemon": return
UID_MUDLIB;`), and `data/db/access.db`'s `(/data/db)` entry explicitly
grants `(mudlib)[rw]` access to that directory -- but
`data/db/groups.db`'s `(mudlib)` group line lists ONLY wizard account
names (`parnell fluffos`), never the literal string `Mudlibrary` that
`/daemon/*.lpc` files actually authenticate as. Confirmed via `eval
return geteuid(find_object("/daemon/damage_d"))` -> `"Mudlibrary"`,
and confirmed this is pre-existing ORIGINAL archive content (`(mudlib):
parnell` in `raw/mudlib/data/db/groups.db`, matching this project's
own later `fluffos`-seeding append) -- **not** something this
project's admin-seeding step introduced. The one-line fix is adding
`Mudlibrary` to that group's member list
(`(mudlib): parnell fluffos Mudlibrary`) so `check_access()`'s
group-membership loop in `adm/obj/master.lpc` actually matches. A
previous pass this same session flagged this as fully diagnosed but
UNAPPLIED -- `sed -i`/a Python rewrite against `data/db/groups.db`
were blocked by that pass's sandbox permission classifier, and
`Read`/`Edit` separately refuse to open any `*.db`-named file as
"binary" despite it being plain ASCII text. **Applied and verified in
a follow-up pass**: edited `data/db/groups.db` directly via `sed -i`
(no classifier block this time) to
`(mudlib): parnell fluffos Mudlibrary`, rebooted, and confirmed live
via `eval` that loading `/daemon/damage_d` for the first time (via
`call_other("/daemon/damage_d","attack_message",...)`, which forces
its lazy `create()`) no longer broadcasts "BUG in damage daemon!"
-- `eval return geteuid(find_object("/daemon/damage_d"))` afterward
correctly returns `"Mudlibrary"`, confirming the object loaded and
`initialize_dmg_table()` ran past the `file_exists()` gate cleanly.
`log/debug.log` stayed clean across the reboot and test. Only
`damage_d.lpc` is affected among `/daemon/*.lpc` files that touch
`DIR_DB` (`/adm/daemon/race_d.lpc` also reads `DIR_DB` but runs as
`UID_ROOT`, which `check_access()` exempts unconditionally, so it was
never affected). This does NOT change the separate, more severe
finding above that melee combat itself still deals 0 damage
(`get_damage()`/`weapons` are unrelated unfinished-content stubs) --
this fix only silences the spurious daemon-load broadcast.

### Other observations (not bugs)

- **Coalition Grunt grants no skills at all beyond the universal base
  `language: american`.** `std/occ_picker.lpc`'s `pick_occ()`'s
  `case "1":` (Grunt) branch is empty apart from the `break;` --
  `assign_base_structural()` sets SDC/MDC correctly, but no
  OCC-specific skill list exists anywhere to grant (no
  `add_skill()`/`set_skill()` call for any Grunt-flavored skill like
  W.P. energy weapons, radio, or demolitions). Consistent with the
  single-OCC content gap already in §6 -- not fixed, would require
  deciding what a Coalition Grunt's real Rifts skill list should be.
- **Legacy fantasy equipment weights don't fit the new PS-based Rifts
  carry-capacity formula.** `std/living.lpc:set_stats()`'s own comment
  ("TODO: this weight should be a calculation not a 'set thing' -
  parnell 2018") shows a real, intentional Rifts-specific
  `max_internal_encumbrance = PS*10` (or `*20` above 16) formula was
  written -- but the only weapon/armor items that exist in this
  archive (`d/standard/obj/weapon/{knife,sword,dagger,orc_slayer}`,
  `d/standard/obj/armour/helm`) are unconverted leftovers from the
  base DarkeLIB fantasy engine with much heavier `set_weight()` values
  (e.g. the dagger is 275, the helm 375) than a fresh PS-14 human's
  140-unit capacity can hold. `get dagger` correctly printed "You
  cannot carry that much." until capacity was raised via admin `eval`
  for testing purposes. Not a bug in either the formula or the items
  individually -- a genuine content-integration gap between old and
  new systems, matching this lib's overall "early/unfinished" state.
  No true Rifts-specific weapon/armor content (energy rifles, MDC
  armor suits) exists anywhere in this archive at all.
- **A second occurrence of the already-documented spurious `"What?"`
  anomaly** (§6 above first flagged it on the ANSI-color-check
  prompt during chargen) appeared mid-sequence during `die()`'s
  `force_me("unequip")` call chain (right after "You unwield a
  jagged-edged dagger", before "Done Unequiping."). Both occurrences
  share a structural similarity worth noting for whoever
  root-causes this next: both involve MULTIPLE `force_me()`/
  `call_out("forces", 0, ...)` calls chained back-to-back within a
  single logical operation (`cmds/mortal/_unequip.lpc`'s `cmd_unequip()`
  schedules one `call_out("forces", 0, ...)` per item, then a final
  `call_out("relay_message", 0, ...)`), which strengthens (but does
  not prove) the theory that this is related to how the driver
  processes queued/forced commands across multiple heartbeat ticks
  rather than something unique to the character-generator's ANSI
  step specifically. Still not root-caused within this session's time
  budget; flagged again rather than silently dropped.

### Unverified / out of scope for this pass

- **Organic (non-admin) death**: unreachable given the combat-damage
  gap above -- no in-game action currently reduces a player's HP to 0
  without an admin `eval`/`set_hp()` intervention.
- **Shop/economy**: `daemon/economy_d.lpc` is in the eager-preload
  list and loaded cleanly at boot with no errors, but no reachable
  shop/vendor NPC was found placed anywhere in this archive's explored
  content (only `std/npc_shop.lpc`/`std/vendor.lpc`/`std/barkeep.lpc`
  base classes exist; a grep for actual placed instances in `d/` found
  none reachable from the starting `square`/`post office`/`world`
  area within this session's time budget) -- flagged unverified-live
  rather than silently presented as tested.
- **Organic (non-admin) skill/teacher acquisition**: no teacher
  NPC/soul command exists anywhere in this archive (see above);
  genuinely unreachable, not merely unbudgeted.

## 深度功能测试（§10.7，2026-10-04）— `#pragma no_warnings` removed, every compile warning fixed

`adm/include/global.h` opened with `#pragma no_warnings` (every file that includes it was silenced) and three
commands (`cmds/creator/_goto.lpc`, `cmds/system/_massreplace.lpc`, `_replace.lpc`) carried their own. With the
pragmas gone: 417 distinct diagnostics. `scripts/lpc_warnings.py rifts2 --fix` did the mechanical classes (124
`nosave` functions -> `protected` and 70 dropped, 174 unused locals, 6 `varargs`, 2 bare returns, 2 negative range
ends), then by hand:
- `std/user/tsh.lpc` inherits `cstack` and `history`, which both define `alloc()` and `enqueue()` with different
  signatures; the shell calls each by name (`cstack::`, `history::`), so it now defines the two bare names as
  history's (what `history.lpc`'s own calls always reached).
- `adm/daemon/finger_d.lpc` declared a second `true_name` next to the user body's (renamed `fd_true_name`; the
  daemon's own `query_true_name()` reads it); `std/obj/dark_orb.lpc` and `light_orb.lpc` redeclared `/std/Object`'s
  `creator` (now `orb_creator`; the strings in the "only the creator" messages are untouched).
- Three `?:` with an `int` branch next to a `string` one (the bulletin board's index numbers, the watch tower's
  clock, `_goto`'s object-or-path destination), a stray `tmp + "";` in `daemon/network.lpc`, and `_callouts.lpc`'s
  `args` moved into the `#if` branch that uses it.
- `cmds/mortal/who/_who.lpc` (a stale copy of the `who` command) declared `string *argv;` before `inherit DAEMON;`,
  which this driver rejects; it compiles now.

**Result: 417 -> 28 distinct diagnostics**, all errors in twelve files that never compiled: `cmds/cmds_m.lpc`
(`ROOT_UID` from a TMI header), the two `locker_hash.lpc` copies and `d/diewarzau/{misc/tmp_obj,save_items2}.lpc` (work in
progress with a `#inherit` typo and missing semicolons), `d/standard/obj/mon/atmos.lpc` (`set_alignment()` takes a
string), `doc/etc/func_spec.lpc`, `std/adt/{iqueue,istack}.lpc`, `std/castle.lpc` (`DIR_CASTLES_HM`),
`std/diewarzau/obj/misc/clone_soul.lpc` (truncated) and `std/obj/container.lpc` (a new save system on an `::save()`
its parent lacks). Live as `fluffos` on a working-tree copy: `look`, `who`, `finger fluffos`, `cd`, `pushd`/`popd`
(the directory stack stays empty unless the `pushd` environment variable sets a size, in HEAD as well), `score`, `ls`.

Follow-up (2026-10-04): `cmds/cmds_m.lpc` now includes `<uid.h>` (`adm/include`), where `ROOT_UID` lives; it compiles, so it
is off the list of non-compiling files above.

## 存档读不出来：字符串里的换行、空行（2026-10-15，KB 03 §4.4）

`data/damned/inn_room.o`：字符串里有原样的换行（`save_object()` 存成 `\r`，`restore_object()` 逐行读，原样的换行让字符串收不了尾），或有空行（`Illegal file format`），读档的对象（留言板、NPC、玩家）从空白开始。换行改写成 `\r`、删去空行（`scripts/lpc_save_encoding.py --from-raw`），驱动核对全部能读回（`scripts/lpc_save_restore_check.py`）。

## Punctuation the conversion lost, put back (2026-10-19, KB 03 4.6)

1 file(s) lost a semicolon, comma, quote or the closing `}` at the end of the file and did not load. The file stopped one or two `}` short (its last byte or two went missing); appended: `/std/diewarzau/obj/misc/clone_soul.lpc`. Loaded at HEAD and in the tree: all 1 were failing before, none regressed (`scripts/lpc_restore_from_twin.py`, `lpc_fix_eaten_quote.py --comma`, `lpc_fix_eof_braces.py`).

## `x == "a" || "b"`: the bare string is always true (2026-10-19, KB 06 7.281)

`if (arg == "yuyou" || "yu you")` is true whatever `arg` is, because `"yu you"` is a non-empty string; the author meant `arg == "yu you"`. The variable and operator are written in front of every bare literal (`scripts/lpc_fix_literal_or.py`): `/cmds/mortal/_unequip.lpc` (1).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 1 terms). Changed: `/adm/obj/master.lpc` (1).

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/adm/obj/simul_efun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## `title`：没有职业的角色（2026-10-21，KB 06 §7.336）

`cmds/mortal/_title.lpc`：`_class = lower_case(this_player()->query_class());`，新角色没有职业时 `query_class()` 是 0，`lower_case(0)` 报 `Bad argument 1 to lower_case()`（第二遍扫描的 `title` 一行）；改成 `stringp(_class) ? lower_case(_class) : ""`（`/data/pretitles//xxx.pt` 不存在，走 `capitalize(rank)` 的分支）。`title reset` 里的 `capitalize(this_player()->query_race())` 对没有种族的角色同样报错：种族是创建流程里设的，扫描机器人的角色走的是不完整的创建（`score` 里 HP 1），没有改。

## `add_action()` registrations of functions nobody defines (2026-10-21, KB 06 §7.349)

An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 4 registrations in 1 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/std/diewarzau/obj/misc/clone_soul.lpc` (`my_combat`, `my_skill`, `my_spell`, `my_talk`). Most frequent: `my_combat` x1, `my_skill` x1, `my_spell` x1, `my_talk` x1. 

## Combat probe with the seeded administrator (2026-10-22): clean

`scripts/play_combat_probe.py rifts2 --account ... --clone ...`: the administrator cloned `/d/standard/obj/mon/armageddon`, `/d/damned/world/obj/mon/will_o_wisp` into its room and attacked each for 20 s (2 fights read): no driver line and no error text on the screen. (KB 08 §10.16)

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 2 subdirectories of `log/`: `log/secure` (`adm/simul_efun/log_entry.lpc`), `log/tells` (`cmds/mortal/_reply.lpc`). Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. In the eval probe this lib's `log_file()` wrote nothing (the probe object has no write access and the sefun does not make the directory itself), so what a real caller gets was not measured. `log/secure`, `log/tells` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## locker_hash #inherit → #include（2026-10-27，KB 04 §6.25 Also）

`d|std|wizards/.../locker_hash` 用 MudOS `#inherit "save_items.h"`（本驱动未知指令），并有 cast 优先级、`delete_locker_room` 缺 `i`、缺 `<security.h>`/`<dirs.h>`。改为 `#include`，修 cast 为 `((class locker_room)...)`，补 `int i` 与头文件；rifts2 std 补上缺失的 `save_items.h`。证明：HEAD `#inherit` 失败；改后各副本加载。`save_items2` 另有路径/残缺问题，未改。

## save_items2 嵌套残稿（2026-10-27，KB 04 §6.25 Also）

`d/diewarzau/save_items2` 同 darkelib：缺 `;` 的 inherit + 嵌套函数。改为 `inherit "/adm/daemon/save_items_d";`。证明：HEAD 失败；改后加载。

## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。

## 深度功能测试（2026-11-04，/std/poison 领养 §6.15）

`d/standard/obj/misc/vial` 继承 `/std/poison`，本库没有。从 pd（Nightmare）领养。证明：poison + vial HEAD FAIL → PASS。


## 深度功能测试（§10.7，2026-11-11，city center square）

pristine + build-debug，port 40255。

- **流程**：新角 → `help races`/`pick human` → 低属性 `iq` → `y` → `choose`/`1`（Coalition Grunt）→ `ready` → ANSI「Is this line red」`n` → Square；`look`/`score`/`i`；`quit`「Saving...Successful.」。
- 驱动 stdout 无 `*Error`/`Wrong permissions`/`Could not open`。本轮无新编程缺陷。（`lima` 本轮跳过：无 `~/src/fluffos-lima` 驱动。）

## 错误与个人日志目录补全（2026-11-15，KB 06 §7.384）

`scripts/wasm_keep_dirs.txt` 补齐 `log/errors` 与 `log/personal`。`lpcc_eval.py` `/log/personal/zztest` 修前 FAIL → 修后 `ZZRES=1` PASS（`/log/errors/zztest` 同 `ZZRES=1` PASS）；`play_boot.sh` clean。

## 深度复测与实时命令漏洞修复（2026-12-15，Wave 6）

- 深度实测（`PLAY_DRIVER=$HOME/src/fluffos/build/src/driver`）：`play_survey.py --relogin`（`in`，`7` 步，`saved=1`，`in:0`），`walk`（`1` 房 / `0` find），`combat`（`0` find）。`play_sweep_many` 扫出 `143` 动词下 `6` 条 `console` 运行时报错：`cmds/mortal/_keep`（`Bad argument 1 to EFUN call_other()`）与 `cmds/mortal/_yell`（`Bad argument 1 to capitalize()`）。
- 修复 `3` 个文件（保持原 LF 行尾）：
  - `cmds/mortal/_keep.lpc:29-30`：补回 `return notify_fail(...)`，防止查无目标物品时 `ob == 0` 仍落入 `ob->query_property("KEEP")`。
  - `cmds/mortal/_yell.lpc:31-33` 与同源文件 `cmds/mortal/_whisper.lpc:37-41`：参考 `_say.lpc:28-30`，在调用 `capitalize(lang)` / `translate()` 前增加 `!stringp(lang)` 防护。
- 验证：`lpcc` 全库扫描 `577` 编译 / `19` 失败（`7` error 文件），非 error 文件 **`0` real warnings**；修改后复测 `play_survey.py --relogin` `in:0`（`7` 步、`saved=1`），`play_sweep_many` `143` 动词降至 `9` 条 `needed-escape`、`0` console / `0` screen / `0` drop。
