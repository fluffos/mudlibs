# Dead Souls I -- porting notes

Source: `dsI.zip`, a maintained, already-FluffOS-adapted archive from
lpmuds.net (a now-defunct LPMud archive site). The live site is down;
this exact archive was recovered from the Wayback Machine
(<https://web.archive.org/web/20160306035507id_/http://lpmuds.net/files/deadsouls/dsI.zip>)
and content-verified (valid zip, intact central directory, 1673 files,
non-corrupted) before this session started. Slug `dsI`, number 178,
port 40225. The zip bundles a FluffOS 2.7-ds2.018 driver source
snapshot (`fluffos-2.7-ds2.018/`), plus `bin/`, `win32/`, `extra/`,
`v22.2b14/` build/install scaffolding -- all ignored, this project
uses its own driver. The real mudlib root is the zip's `lib/`
directory.

## 1. Duplicate check -- genuinely distinct, not a duplicate

This collection already has two Dead Souls 3.8.6-era copies, `ds386`
and `deadsouls_fluffos`. Before building out a full pipeline, checked
whether `dsI` is a third copy of the same codebase:

- **Domain count**: `dsI/lib/domains/` has only 2 domains (`default`,
  `Ylsrim`); both `ds386` and `deadsouls_fluffos` have 8 (`amigara`,
  `campus`, `cave`, `default`, `examples`, `learning`, `Praxis`,
  `town`, `Ylsrim`).
- **Top-level directory set**: `dsI/lib/` is missing `estates/`,
  `open/`, `powers/`, and `std/` entirely (present in both other
  copies) -- 967 files total vs. 4811/4813.
- **`secure/daemon/master.lpc` byte diff**: `dsI`'s copy is 711 lines;
  `ds386`/`deadsouls_fluffos`'s is ~1180-1200 lines. A real `diff`
  shows completely different structure from the first non-comment
  line on -- different include set (`<config.h>`/`<rooms.h>` vs.
  `<runtime_config.h>`/`ROOMS_H`), no `COMPAT_MODE`/`DEFAULT_PARSING`/
  `RESET_ALL` feature-flag scaffolding, no `LIB_DAEMON` inherit, a
  much smaller global-variable set (5 vars vs. 15+), no MSSP support.
- **Self-identification**: several files in this archive carry "Dead
  Souls V" or "Dead Soulsr1/r2 Object Library" header comments (vs.
  `ds386`'s explicit 3.8.6-era file headers), and lpmuds.net's own
  site description places this snapshot as closer to Nightmare IV than
  to the modern Dead Souls lineage.

All of this is consistent with `dsI` being a genuinely earlier,
distinct generation of the Dead Souls codebase, not a re-packaging of
the same one -- proceeded with the full pipeline. `duplicate_of` is
`null` in `meta.json`.

## 2. Conversion

English-language archive (not GBK-encoded) -- `scripts/convert_lib.sh`
against `raw/dsI/lib` confirmed this: 966/967 files already valid
UTF-8, 0 lossy conversions, 1 binary file skipped. 583 `.c` files
renamed to `.lpc`, 127 literal `.c"` references fixed, 26 local
angle-bracket `#include`s converted to quotes, 511 files touched by
the `static`->`nosave` sweep.

**One file needed the same by-hand treatment as `foundation2`'s
`login.real`**: `secure/lib/connect.real` is not `.c`/`.lpc` (skipped
by the mechanical sweep) but is real, live LPC source -- the one-time
first-boot admin-installation wizard (`secure/lib/connect.lpc`, \S5
below) `rename()`s it over `connect.lpc` itself once the first account
finishes registering, and it becomes the mud's real ongoing login
handler from then on. It needed **both** the `static`->`nosave` sweep
(31 sites) **and** the `TYPE array NAME`->`TYPE *NAME` dialect fix
(\S3 below, 1 site: `string array races = (string array)RACES_D->
GetRaces(1);`) applied by hand, since the mechanical sweeps both key
off file extension. Caught live: a second test account's login crashed
the connection outright with a bare "*No program in object
'/secure/lib/connect'!" once the installer had already consumed
`connect.real` and swapped it into place -- confirmed via
`log/catch`/`log/runtime`, fixed, verified with a fresh driver boot
and a full second registration.

## 3. Compile-time driver-compat fixes

### 3.1 `ref` is a reserved keyword on this driver

Same bug class as `foundation2`/`nightmare3` (§7 catalog item). Only
1 site: `secure/daemon/master.h`'s `load_access()` prototype used
`mapping ref` as an (unnamed-in-effect) parameter type/name; renamed to
`refmap` to match the actual implementation's parameter name in
`master.lpc` (which was already correctly named `resource`, not
`ref` -- only the header prototype had the reserved-word collision).

### 3.2 `LIB_UNDEAD` gated behind a garbled, always-false `#ifdef`

**The single highest-impact fix in this port.** `secure/include/
lib.h` had:

```c
#ifdef Dead SoulsLPMud
#define LIB_UNDEAD         DIR_LIB        "/undead"
#endif
```

`Dead SoulsLPMud` is not a real, definable macro name (and `Dead` is
never `#define`d anywhere in this codebase) -- the `#ifdef` always
evaluated false, silently leaving `LIB_UNDEAD` undefined. Every other
`LIB_*` macro in this header is defined unconditionally; there's no
evidence this one was ever meant to be conditional. `inherit
LIB_UNDEAD;` in `lib/body.lpc` then failed with a hard "syntax error,
unexpected L_IDENTIFIER, expecting L_STRING or '('" (the driver
left the bare, unexpanded identifier where a string was expected) --
and since `lib/body.lpc` is the base of this codebase's entire
living-creature class hierarchy (`body` -> `race` -> `living` ->
`npc`/`sentient`, plus `combat`, `leader`, `mayor`, `teller`,
`trainer`, `std/barkeep`, `std/vendor`, `obj/friend`, and every NPC in
`domains/Ylsrim/`), this one bug transitively broke ~25 files across
the codebase. Fixed by defining `LIB_UNDEAD` unconditionally, matching
every sibling macro's convention.

### 3.3 Missing `LIB_*` macros (3 more, same root cause as 3.2)

Three more `LIB_*` macros referenced by `inherit`/`new()` calls were
simply never defined in `secure/include/lib.h` at all (their target
`.lpc` files do exist -- this is a header-omission bug, not a missing-
content one):

- `LIB_GERM` -> `DIR_STD "/germ"` (target: `lib/std/germ.lpc`; used by
  `domains/Ylsrim/broken/{cold,flu}.lpc`, both disease-item examples).
  First guessed `DIR_LIB "/germ"` (matching most sibling macros'
  pattern), which compiled but failed at *load* time with "Inherited
  file '/lib/germ' does not exist!" (caught via `log/runtime`, not a
  compile error) -- the actual file lives under `lib/std/`, not `lib/`
  directly, so the value needed `DIR_STD` instead.
- `LIB_VIRT_LAND` -> `DIR_LIB "/virtual/virt_land"` (target: `lib/
  virtual/virt_land.lpc`; used by `lib/virtual/virt_sky.lpc`).
- `LIB_FTP_CLIENT` -> `DIR_SECURE_LIB "/net/ftp_client"` (target:
  `secure/lib/net/ftp_client.lpc`; used by `secure/lib/net/ftp.lpc`).

### 3.4 Old-MudOS `TYPE array NAME` declaration dialect (370+ sites)

FluffOS's grammar does natively support `TYPE array NAME` as a
type-modifier synonym for `TYPE *NAME` (`opt_atomic_type L_ARRAY` in
`grammar.y`, confirmed by reading the compiler source before assuming
this was a bug) -- **but not in every grammatical position.** A
function *return-type* declaration using it hits a hard parser error:

```c
string array explode_list(string list) { ... }
// error: syntax error, unexpected L_IDENTIFIER, expecting L_ASSIGN or ';' or '(' or ','
```

Rather than characterize exactly which of the many possible contexts
(top-level function return type, local-variable declaration, function
parameter, multi-name declaration list, cast expression, `class NAME
array` variant) are safe vs. broken, every instance was converted
uniformly to the `TYPE *NAME` form via a small Python script (handles
single names, names with `= initializer` default values including
nested-paren/comma expressions like `allocate(3)` or `({ 0, 0 })`, and
multi-name comma-separated declaration lists like `private string
array Classes, Religion, Deities, DeityIds;` -> `private string
*Classes, *Religion, *Deities, *DeityIds;`, fanning `*` out to every
name in the list). Also handled separately: `(TYPE array)` cast
expressions -> `(TYPE *)` (12 sites, a different regex since there's
no trailing identifier), `class TYPENAME array NAME` (2 sites, e.g.
`class MagicProtection array GetMagicProtection()` -- the base-type
detector only matched bare keywords like `string`/`int`, not `class
<Identifier>`), and one bare `array` used alone with no type prefix at
all (`private nosave array History;` in `lib/history.lpc` -> `private
nosave mixed *History;`).

**370 sites across 107 files** via the main sweep, **12 more** via the
cast-form sweep, **2 more** via the `class TYPENAME array` fix, **1
more** for the bare-`array` case, plus **1 more found only later**
in `secure/lib/connect.real` once it became live (\S2 above) -- 386
total. Every file recompiled clean afterward; spot-checked a sample
against the pre-fix/post-fix diff by hand (`lib/chapel.lpc`, `lib/
magic.lpc`, `lib/race.lpc`, `verbs/items/wield.lpc`, `daemon/help.lpc`)
to confirm the comma-list fan-out and default-value paren-tracking
worked correctly before trusting the full sweep.

### 3.5 `.c`-to-`.lpc` rename side effect: fixed-width filename-slice
arithmetic (16 sites, including the command-dispatch table itself)

Same bug class as `discworld`/`foundation2`/`skylib`/`lpuni` -- code
written to strip/check a 2-character `.c` extension via `file[0..<3]`
(drop last 2 chars) or compare `file[<2..] == ".c"` (last 2 chars)
silently breaks once every file is 2 characters longer (`.lpc`).
Checked **every** slice-comparison-against-a-literal-suffix pattern in
the tree, not just the common one, and found instances in both
directions (stripping *and* appending):

- **`daemon/command.lpc`'s `eventRehash()`** -- the command-dispatch
  table builder itself: `cmd = file[0..<3]` (built from `get_dir(path
  + "/*.lpc")` results) turned `"look.lpc"` into `"look.l"` instead of
  `"look"`, meaning **every ordinary player/creator/admin command
  would have silently stopped matching typed input** had this shipped
  unfixed -- caught by `lpcc`'s own strict compile of files depending
  on this return value being used consistently elsewhere, and by
  reasoning through the bug class from the `foundation2`/`discworld`
  precedent before it could bite at runtime. Fixed to `file[0..<5]`.
- **Extension-stripping via `map()`**: `daemon/help.lpc` (4 sites:
  `LoadIndices()`'s anonymous stripper function plus 2 inline
  `map()`s, `GetHelpByIndex()`'s topic-normalization check),
  `daemon/verbs.lpc` (2 sites: `eventReloadVerbs()`'s string-arg
  branch and its verb-name extraction from a bare filename),
  `lib/detect.lpc` (2 sites, both in the "detect magic" skill's
  spell-name guessing, see \S4 below for a related runtime crash
  fixed in the same code), `lib/enter.lpc`/`lib/exits.lpc`
  (`ResolveObjectName()`, identical helper duplicated in both files),
  `lib/props/inventory.lpc` (`SetInventory()`), `secure/cmds/
  creators/update.lpc` (`cmd()`'s own `.lpc`-suffix strip), `cmds/
  creators/showtree.lpc`.
- **Extension-*appending* (the inverse bug)**: `x[<2..] != ".lpc"`
  (last-2-chars compared against a 4-char literal, always true) meant
  `.lpc` got appended even when a user already typed it, producing
  `foo.lpc.lpc` -- `secure/cmds/creators/update.lpc` (a second,
  different site from the one above), `secure/cmds/creators/
  create.lpc`, `secure/sefun/to_object.lpc`, `cmds/creators/
  clone.lpc`.

All fixed to the 4-character-aware form (`[0..<5]` / `[<4..]`).
Verified live: `update <path>` (both with and without an explicit
`.lpc` suffix) correctly reports `Ok`/`File not found` rather than
silently matching nothing.

### 3.6 `runtime_config.h`: bundled copy is stale but harmless here

The bundled `secure/include/runtime_config.h` has drifted from this
driver's actual `get_config()` index numbering in several slots
(confirmed by diffing against `~/src/fluffos/src/include/
runtime_config.h`: index 1 is `__ADDR_SERVER_IP__` here vs. a retired
slot on the real driver, index 9 is `__MAX_LOCAL_VARIABLES__` here vs.
retired, etc.) -- the skylib-class bug from the catalog. **Checked and
confirmed harmless for this archive specifically**: the only
`get_config()` calls anywhere in the tree (`secure/lib/net/{ftp,
server}.lpc`, `secure/lib/file.lpc`) use exactly `__MAX_BYTE_TRANSFER__`
(index 16) and `__MAX_READ_FILE_SIZE__` (index 17), and those two
specific macro names/values are identical between the bundled header
and the real driver's -- the drifted slots are simply never read. Not
touched, to avoid an unnecessary risk of introducing a *new* mismatch.

### 3.7 `OLD_ED`: driver build vs. archive's new-style ed API

This project's driver build defines `OLD_ED` (`#define OLD_ED` in
`src/local_options`), which compiles out `ed_start()`/`ed_cmd()`/
`query_ed_mode()` (`core.spec`'s `#else` branch) and leaves only the
older single-efun `ed(fname, exitfn, restricted)` form -- but this
archive's `lib/editor.lpc` and `secure/cmds/creators/lsed.lpc` were
written against the newer API (same gap as `foundation2`/
`finalrealms`, opposite direction from what the AGENTS.md catalog item
literally describes, which assumes the archive itself predates the
new API -- here the archive is *newer* than this driver's build
config).

- **`query_ed_mode()`**: added a `secure/sefun/ed_compat.lpc` simul_efun
  shim (byte-identical fix to `foundation2`'s), approximating it via
  `in_edit(this_object())` (available under `OLD_ED`): returns 0 while
  editing, -1 otherwise -- lossless for every real caller in this
  codebase, which only ever branches on `-1` vs. not.
- **`lib/editor.lpc`**: rewrote to the same pattern as `foundation2`'s
  fixed version -- `eventEdit()` now calls the old `ed(file,
  "__ed_exit_dispatch", !creatorp())` directly (the driver's own comm
  layer routes raw input straight to its C-level editor while a
  session is active, so this object no longer drives the edit loop
  itself), with a new `__ed_exit_dispatch()` callback replacing the
  old `process_input()`-based loop. One convenience lost: the original
  used `ed_cmd("$a")` right after starting to drop mortals/empty-file
  edits straight into insert mode; there's no LPC-level way to feed a
  just-started real `ed()` session a synthetic command, so editing now
  always starts at ed's normal command prompt.
- **`secure/cmds/creators/lsed.lpc`** (a scripted, non-interactive
  batch editor -- "run this list of ed commands against a file"): has
  **no OLD_ED equivalent at all**. Unlike a single interactive `ed()`
  session (fire-and-forget with an exit callback) or `query_ed_mode()`
  (approximable via `in_edit()`), there is no LPC-level way to feed a
  running OLD_ED session commands one at a time and read back its
  output, which is this tool's entire design. Left as a graceful
  "not supported on this driver build" message rather than left
  uncompilable -- a creator-only scripting convenience, not part of
  this project's core player/creator verification path.

## 4. Runtime (non-compile-time) bugs found and fixed

### 4.1 `daemon/help.lpc`'s `LoadIndices()` crashed on every single boot

Not caught by `lpcc_check.sh` (the file compiles and loads fine
standalone) -- only surfaced because `lpcc --batch` also *executes*
each object's `create()`, and because this file is transitively
reachable during a real boot (it's not itself preloaded, but gets
loaded on first `help` use, and this project's batch check loads
every file regardless). `LoadIndices()`'s "commands" index builder
chains several `get_dir(DIR_X + "/*.lpc")` calls with `+`:

```c
tmp = get_dir(...) + get_dir(...) + ... + get_dir(DIR_SPELL_VERBS + "/*.lpc") + ...;
```

`verbs/spells/` and `verbs/undead/` (`DIR_SPELL_VERBS`/
`DIR_UNDEAD_VERBS`) don't exist in this archive (the spell *objects*
themselves live in `/spells/` and do exist -- only their player-facing
"cast"-style verb wrappers were never shipped) -- `get_dir()` on a
missing directory returns `-1` (an `int`), and `array + int` is a hard
runtime error ("Bad type argument to +. Had array and int"), confirmed
via `log/runtime`. Guarded both sites with `pointerp(get_dir(...)) ?
get_dir(...) : ({})`. The identical pattern in `lib/detect.lpc`'s
"detect magic" skill (2 sites, `map(get_dir(DIR_SPELL_VERBS + ...))`,
plus a `spells[random(sizeof(spells))]` that would also break on an
empty result) was fixed the same way, falling back to a graceful "you
do not detect any magic" message.

### 4.2 `secure/lib/connect.lpc`/`connect.real`: see \S2 above

The by-hand `static`->`nosave` + array-dialect fix on the file that
only becomes live after the first successful admin registration.

## 5. Admin account seeding

Created live through the mud's own first-boot installation wizard
(`secure/lib/connect.lpc`, before it self-replaces with `connect.real`
-- see \S2), not a save-file hand-edit: `id fluffos`, password
`fluffwiz123`, male, default display name, email
`fluffos@example.com`, real name blank, race `human`.

One recovery needed: an earlier test run of the installer completed
successfully once, but a subsequent connection then hit the
`connect.real` static/array bug (\S2/\S3.4) and crashed before I could
verify it -- in the process of restarting to retry, I deleted the
already-correctly-created admin save file
(`secure/save/creators/f/fluffos.o`) along with its intended test
state, not realizing the installation had actually already fully
succeeded. The *second* registration (after the real fix) went through
this codebase's **normal** new-player flow instead of the one-time
installer (which only ever fires for the very first account), landing
the save file under `secure/save/players/` rather than `secure/save/
creators/`. `secure/cfg/groups.cfg` already had `fluffos` correctly
listed under `(SECURE)`/`(ASSIST)` from the first, successful
installer run (a config-file edit, not a save file, so it survived).
Manually moved the save file to `secure/save/creators/f/fluffos.o`
(exactly matching what `secure/lib/connect.lpc`'s own `InputEmail()`
does: `mkdir(DIR_CRES + "/" + Name[0..0]); rename(DIR_PLAYERS + ...,
DIR_CRES + ...)`) and recreated `realms/fluffos/workroom.lpc` (copied
from the shipped `realms/workroom.lpc` template, matching the
installer's `cp()` step) to match the state a clean single successful
run would have produced. `secure/daemon/master.lpc`'s `player_object()`
picks the `DIR_CRES` path automatically based on `file_size()` at
login time, so this is functionally identical to going through the
installer -- verified live afterward (see \S6/README.md "Admin
account").

Also found and fixed in the process: `secure/cmds/creators/
update.lpc`'s argument-reconstruction loop (`args += " " + foo` for
every surviving non-flag token) always left a stray leading space on
the rebuilt `args`, which made the file-list `explode(args, " ")`
downstream produce a spurious leading empty-string entry --
`update <path>` with an explicit filename argument produced **no
output at all** (confirmed live, before the fix). `update` with no
argument (update-current-environment) was unaffected, since it never
re-explodes `args`. Fixed with `args = trim(args)` after the
reconstruction loop. Verified live: `update /cmds/players/inventory`
now correctly prints `/cmds/players/inventory: Ok`. (Separately,
`update /secure/cmds/creators/update` -- updating the very command
object currently executing the update -- still produces no visible
"Ok" text, but this is the file destructing/reloading itself
mid-execution losing its own continuation before the final print, a
general LPC self-update gotcha rather than a bug specific to this
port; every other target file works correctly.)

## 6. Known pre-existing gaps (not fixed -- content/archive corruption,
   not driver-compat)

Per this project's standing rule against inventing missing game
content/design, the following 9 files still fail `lpcc_check.sh`
(576/585 pass) -- all non-preloaded, none block boot or the
player/creator verification path:

- **`daemon/combat.lpc`** and **`secure/sefun/values.lpc`**: both
  genuinely truncated mid-file in the *original raw archive itself*
  (confirmed by reading the raw `.c` source before any conversion
  touched it -- `daemon/combat.c` cuts off mid-string-literal inside
  an array literal at line 54 of 110, `secure/sefun/values.c` is only
  14 lines and cuts off mid-`switch`). `values.lpc` is additionally
  orphaned -- never `#include`d into `secure/sefun/sefun.lpc`'s
  simul_efun bundle, so it isn't even reachable at runtime.
- **`daemon/services/ucache.lpc`**: a genuine fragment file (like its
  7 siblings in `daemon/services/`), meant to be textually spliced
  into `daemon/services.lpc` via `#include` -- the `#include` line
  itself was missing from the original archive despite `create()`/
  `GetServices()` already assuming it was present (`#ifdef
  SERVICE_UCACHE call_out(... eventCompactUcache ...)`), meaning
  `eventCompactUcache()` etc. were referenced but never actually
  defined in the compiled program -- a real (if latent -- nothing
  calls it until the first `call_out` 3600s after boot) runtime
  "undefined function" bug. **Fixed** by adding the missing
  `#include` (matching its 7 siblings); the file's own *standalone*
  `lpcc` failure is now the expected, harmless kind (it depends on the
  parent's `inherit`/`#include <daemons.h>` provided via the splice,
  same as how its siblings work) -- added a defensive `#include
  <daemons.h>` to it directly too, matching `channel.lpc`'s
  precedent, but `eventSave()` still needs the parent's `inherit
  LIB_DAEMON` and can't be made to compile fully standalone without
  restructuring the fragment pattern itself.
- **`daemon/tmp/A_WEARON.lpc`**: one of 33 files in `daemon/tmp/` that
  are clearly wizard scratch/debug leftovers (each is a 2-line
  "`#include <X_types.h>`; `int f() { return SOME_CONSTANT; }`"
  snippet, evidently saved by some interactive eval/dump tool) rather
  than real mudlib source. This one typos `A_WEARON` for the real
  `A_WEAPON` constant (`include/armour_types.h`) -- left as-is rather
  than guessing at and "fixing" what is essentially found evidence of
  a long-ago wizard's typo, not real content.
- **`daemon/war.lpc`**: `class war`/`class team` (defined in `include/
  war.h`, which this file never `#include`d) **fixed**, along with a
  typo in the header itself (`class team agressor;` -> `aggressor;`,
  to match every real usage). But `eventDeclareWar()` still references
  an undefined `WAR_INTERVAL` constant (no value specified anywhere in
  the archive), an `obs` local used without declaration, and an
  `enemy` object variable that's read (`enemy->GetKeyName()`) but
  never assigned anywhere in the function (only `War->enemy`, the
  *class field*, is ever set) -- this looks like an abandoned/
  never-finished "declare war" feature in the original archive. Not
  in `secure/cfg/preload.cfg`, so it never blocks boot. Left
  undone rather than inventing the missing design.
- **`domains/Ylsrim/broken/jar.lpc`**: `inherit LIB_CAPTURE;`, but
  `lib/capture.lpc` (the target file) doesn't exist anywhere in this
  archive at all -- a real missing-content gap (a whole "capture a
  creature in a container" component library, used by exactly this
  one lightning-bug-jar example object), not a missing macro like
  \S3.3's cases. Its 2 sibling "broken" disease-item examples
  (`cold.lpc`/`flu.lpc`) only needed the `LIB_GERM` macro fix and now
  compile clean.
- **`secure/daemon/bugs.lpc`**: a bug-tracking daemon requiring
  `PACKAGE_DB` (which this driver build does have) against a specific,
  long-defunct external MySQL server hostname
  (`nightmare.imaginary.com`) hardcoded in `Connect()`. Has real,
  fixable typos in its first half (an `Undefined function Connect`
  forward-reference issue, a `tmp`/`reolution`/`bug_id` set of
  copy-paste typos matching this archive's general typo pattern) but
  its `GetBugs()` function is **also genuinely truncated** in the
  original raw archive (unbalanced braces, references an undeclared
  `ret`, trails off mid-statement) -- since the file can't compile
  clean regardless of the first-half fixes, and it depends on an
  external service that no longer exists either way, left entirely
  undone rather than partially patching a file that still won't
  compile.
- **`secure/daemon/remote.lpc`**: literally headed "from the
  Foundation II LPC Library" in its own file comment -- a file copied
  in from a *different* codebase generation whose `eventWrite(int fd,
  ...)` raw-file-descriptor socket API doesn't match this archive's
  own `LIB_SERVER` (`secure/lib/net/server.lpc`, whose `eventWrite`
  takes `(object owner, mixed val, int close)` instead). Adapting
  `remote.lpc`'s whole raw-fd-keyed connection/event model to the
  object-based API it's actually inheriting here would mean
  redesigning several functions, not a mechanical compat fix -- and
  it's already commented out of `secure/cfg/preload.cfg` in the
  shipped archive (a creator-only Remote Creator Protocol daemon).
  Left undone.
- **`cmds/creators/mraces.lpc`**: `#include <preset_npc_races.h>`,
  which doesn't exist anywhere in this archive (genuinely missing
  content, not a rename/path issue -- searched the whole tree).
  A creator-only "list preset NPC races" debug tool; left undone.

## 7. Skipped/no-fix bug-class checks that turned up nothing

- **`add_action()` bare-function-value vs. `NO_ADD_ACTION`**: this
  driver supports native `add_action()` and this codebase uses it
  normally (10 files, both string-name and closure-value forms) --
  not the `skylib`-class bug.
- **Missing `creator_file()`/`get_root_uid()`/`get_bb_uid()`**: also
  missing here (same `PACKAGE_UIDS` requirement as `foundation2`/
  `merentha`/`lpuni`), fixed the same way -- reusing this codebase's
  own `secure/sefun/security.lpc:file_privs()` privs-category
  classification (`ASSIST`/`CMDS`/`GENERAL`/`MUDLIBPRIV`/`SECURE`/
  domain-name) rather than inventing a new uid scheme, with the same
  `sscanf(str, "%s#%d", base, ext) != 2 -> base = str` clone-suffix
  guard `foundation2` needed for the same reason (an unmatched `%s`
  target defaults to int `0`, not `""`, which would otherwise crash
  `file_privs()`'s string-indexing on every non-cloned preload path).
- **`explode()` on `SANE_EXPLODE_STRING` edge cases**: no
  `tmi2`-class `explode('/', '/')`-shaped call sites found in this
  archive.
- **Bundled `runtime_config.h` stale indexing**: present but harmless
  here, see \S3.6.

## 8. WASM pass

**Update (2026-08-26, another session)**: promoted `wasm_status` from
`""` to `playable`. Booted clean on the first try, zero fixes needed --
unlike most sibling libs from the recurring `dump_socket_status`-in-
simul_efun pattern, this codebase apparently doesn't have that file (or
never inherits it eagerly). Verified with a scripted WASM session:
login (`fluffos`/`fluffwiz123`), the multi-page general/creator/admin
news pager, and arrival in `/domains/default/room/start` with the
correct room description. `look`/`score`/`quit` weren't recaptured
distinctly in this transcript (absorbed by the news pager, same as the
native testing initially hit -- see \S7) but are already verified clean
under native testing above.

## 9. Sibling sweep of the dsIII §7.121 currency-float bug — NOT APPLICABLE, this lib doesn't have the affected functions

`AGENTS.md` §7.121 documents a currency/economy bug in `dsIII` (the
Dead Souls 3.x lineage's shared `secure/sefun/economy.lpc`):
`query_base_rate()`/`query_player_money()`/`query_base_value()`/
`query_value()` do real floating-point exchange-rate math but are
declared `int` with no `to_int()` on the return, flagged for a sibling
sweep across `ds386`/`dsI`/`dsII`/`dshakkard`/`deadsouls_fluffos`.

This lib's `secure/sefun/economy.lpc` is a much smaller, earlier
Nightmare-IV-era file — it only defines `currency_rate()`,
`currency_inflation()`, `currency_mass()`, `currency_value()`, and
`mud_currencies()` (all already correctly `to_int()`-wrapped where they
return `int`). The four suspect functions (`query_base_rate()`,
`query_player_money()`, `query_base_value()`, `query_value()`) don't
exist anywhere in this archive (`grep -rn` across the whole tree found
zero matches), and `lib/teller.lpc`'s `eventExchange()` computes its
own exchange amount inline (`val = amount / currency_rate(str1); ... i
= to_int(val * currency_rate(str2));`) with the `to_int()` already
correctly present — no gap. `lib/props/value.lpc` has no `SetBaseCost()`
or any currency-rate math at all. **Checked, confirmed not applicable**
— this lib's economy code predates the buggy function shapes entirely,
so no fix was needed or made.

## 10. Deep functional test (round two, §10.7)

Full continuous playthrough via a raw Python socket script against
`~/src/fluffos/build-debug/src/driver`, admin account `fluffos`/
`fluffwiz123` (per §5 above). This lib had never had a round-two pass
before this session. Two real programming bugs found and fixed live;
everything else checked came back clean.

### 10.1 `lib/std/room.lpc`'s single-inherit `replace_program()` "fold"
optimization crashes ANY speech (`say`/`ask`/`tell`) in a just-loaded
room for its first ~5 minutes, driver-wide, on every simple room

`create()` ended with:

```c
if( replaceable(this_object()) && !GetNoReplace() ) {
    string *tmp= inherit_list(this_object());
    if( sizeof(tmp) == 1 ) {
        replace_program(tmp[0]);
    }
}
```

— a classic MudOS-era memory optimization: a room that only does
`inherit LIB_ROOM;` and adds nothing but its own `create()` gets its
compiled program folded into the single shared base-class program once
`create()` finishes, since nothing else in it is ever called again.
This still works correctly on this driver in the end state, but the
*timing* doesn't: `replace_program()`'s effect is deferred to this
driver's periodic `remove_destructed_objects()`/`replace_programs()`
sweep, which only runs **every 5 minutes** from boot
(`backend_register_tick_events()` in `~/src/fluffos/src/backend.cc`),
not after every command the way an original-era MudOS did. Any object
with a pending replace sits in a "cannot bind a functional to an
object with a pending replace_program()" state
(`vm/internal/base/function.cc`'s `make_functional_funp()`) until that
sweep fires — and `lib/std/room.lpc`'s own `eventHearTalk()`
(`TALK_LOCAL` case) builds a `filter()` closure
(`(: (int)$1->is_living() && $1 != $(who) :)`) on the room object
itself. Since `/domains/default/room/start` (the very first room every
new player lands in) is exactly this shape (bare `inherit LIB_ROOM;`),
**every single `say`/`ask`/`tell` heard in that room during its first
~5 minutes after being loaded (i.e. essentially every fresh boot)
hard-crashes** with that error, caught only as a generic "A runtime
error occurred, use 'bug -r' to report it" for the speaker. Confirmed
live: a fresh `ask <anyone> to <anything>` in the start room within
~1 minute of boot reliably crashed (`log/runtime`), and the identical
command 5+ minutes after boot worked cleanly. **Fixed** by dropping the
`replace_program()` call from `lib/std/room.lpc`'s `create()` entirely
— it is purely a memory micro-optimization with no functional
consequence once it lands, so removing it just means ordinary rooms
keep their own (tiny, already-compiled) program instead of being
folded into the shared one; `SetNoReplace()`/`GetNoReplace()` are left
in place as harmless now-unused API. Verified live: `say`/`ask`
immediately after a fresh boot (well inside the old 5-minute window)
now work cleanly with zero `log/runtime` entries. This is a new bug
shape — not a match for any existing AGENTS.md `§7.*` entry — added as
a new entry (see AGENTS.md for the number) since `replace_program()`'s
"fold a single-inherit object into its parent program" idiom is a
generic MudOS/Nightmare/Dead-Souls-era pattern likely to recur in
sibling libs that never got a §10.7 pass yet.

### 10.2 `lib/combat.lpc`: `Wimpy` auto-flee threshold initialized as a
0.0-1.0 fraction into a declared-`int` field — an exact instance of
AGENTS.md §7.124 (previously found on `nightmare4`, a close sibling of
this very lib's own "closer to Nightmare IV" lineage)

`private int Wimpy;` was initialized in `create()` with `Wimpy = 0.20;`
— a fraction, not the 0-100 percentage that `percent()`,
`cmds/players/wimpy.lpc` (`wimpy on` sets `23`, caps user input at
`30`), and the runtime check itself (`Wimpy < percent(hp, max)` in
`eventReceiveDamage()`) all consistently expect. This driver silently
truncates a float assigned to a declared-`int` variable at the point
of assignment (confirmed directly via `eval int x; x = 0.20; return
x;` → `0`), so `Wimpy` was actually `0` for every character from
`create()` onward — and `eventReceiveDamage()`'s very first line,
`if( !Wimpy ) return x;`, meant the entire auto-flee-at-low-health
safety net was **silently dead for every character, from the very
first one ever created, with zero compile error and zero crash** —
exactly AGENTS.md §7.124's shape, byte-for-byte the same buggy literal
(`Wimpy = 0.20;`) as the already-documented `nightmare4` instance.
`SetWimpy(float wimpy)`/`float GetWimpy()` carried the same secondary
mismatch `nightmare4` had too: declared to return `float` instead of
`int` (matching the field's own real type and its only real callers),
which meant a nonzero value round-tripped through a real float on
return, corrupting the player-facing `wimpy` command's own percentage
display (`"Percentage: 20.000000%"` instead of `"20%"`, confirmed live
pre-fix). **Fix**, identical in shape to `nightmare4`'s: `Wimpy = 0.20;`
→ `Wimpy = 20;`, and `float SetWimpy(float wimpy)`/`float GetWimpy()` →
`int SetWimpy(int wimpy)`/`int GetWimpy()`. Verified live end-to-end,
not just the default value: a fresh character's bare `wimpy` command
now reports `"Percentage: 20%"` (was `"Percentage: 20.000000%"`
pre-fix, the exact `nightmare4`-shaped display corruption), and a
direct test — spawn a cloned `traveller` NPC, cut the test character's
HP to 58/390 (~15%, below the 20% threshold) via `eval`, then
`attack traveller` — now correctly triggers the auto-flee: the
character was moved out of the room entirely (fled from
`/domains/default/room/start` to `/domains/Ylsrim/room/bazaar` via
`eventWimpy()`'s "go out" → fallback-to-any-valid-exit logic) after
taking one more hit, surviving at 49/390 hp instead of continuing to
fight to death. Pre-fix, this exact sequence would never have fled at
all (`Wimpy` being `0` short-circuits the check unconditionally).
Extended AGENTS.md §7.124's "confirmed instances" note rather than
adding a new entry, since this is the identical bug shape on a lineage
sibling of the lib §7.124 was originally found on.

### 10.3 Full playthrough coverage (all confirmed clean except the two
bugs above)

- **Registration + race selection**: registered `Testwind`
  (English name, human, male fighter) through the full
  `secure/lib/connect.lpc` flow (name → confirm → password → confirm
  → gender → display name → email → real name → race `list`/`pick`).
  Clean throughout.
- **Newbie help**: `news/newbie` is an empty placeholder file (no
  actual newbie-help content shipped in this archive) — the intended
  test path had to be reconstructed from room descriptions and NPC
  `long` text instead (this is what led to `domains/Ylsrim`'s fighter
  hall / Roshd Burlyneck NPC as the class-join path).
- **Movement**: full navigation `start` → `bazaar` → `kaliid4` →
  `kaliid5` → `fighter_hall`, and `bazaar` → `s_bazaar`. Directions
  only work as `go <word>` or the single-letter aliases
  (`n`/`s`/`e`/`w`/`u`/`d`/`ne`/`nw`/`se`/`sw`, from
  `lib/nmsh.lpc`'s `Aliases` mapping) — a bare full word like `north`
  is NOT itself a command (no `add_action("north", ...)` anywhere;
  only `go.lpc`'s `SetRules("STR", "into STR")` and the single-letter
  aliases exist). Confirmed this is the actual shipped design (not a
  bug) by reading `lib/nmsh.lpc` directly — flagging here only because
  an early test round mis-typed bare directions and initially looked
  like a broken movement system before the aliasing scheme was found.
- **Class join**: `domains/Ylsrim/npc/fighter.lpc` (Roshd Burlyneck,
  `LIB_LEADER`) via `ask roshd to join fighters` — works correctly
  (`ask X about Y` is NOT supported by this codebase's `ask` verb,
  since it has no `"about"`-stripping rule in `SetRules()`; the
  NPC's own description text literally says `ask him to "join
  fighters"`, i.e. the `LIV to STR` rule, which is the one that
  actually calls `eventAsk()` — `LIV STR` alone just speaks the
  sentence audibly with no NPC response). `score`/title correctly
  updated `Newbie Wanderer` → `Newbie Fighter`, `Human Commoner` →
  `Human Fighter`. `ask roshd to describe fighters` silently produces
  no visible output beyond the player's own echoed line — traced to
  `lib/leader.lpc`'s `eventPreview()` paging
  `DIR_CLASS_HELP "/" + GetClass()` (`/doc/help/classes/fighter`),
  which doesn't exist anywhere in this archive (`doc/` only ships
  `CHANGES`/`README`, no `help/` subtree at all) — genuine missing
  content, not a code bug (`eventPage()` on a missing file returns
  `"File not found."` as a string that `eventPreview()` never prints).
  Left as-is per this project's standing rule against inventing
  content.
- **No safe-sparring mechanism exists in this lib** (grepped for
  `spar`/`practice`/`dummy`-as-training-target — `lib/std/dummy.lpc`
  is an unrelated hidden-scenery-item base class, not a combat
  target). Used the domain's own placed wandering `traveller` NPC
  (level 5, `domains/Ylsrim/room/s_bazaar`) as the weakest reachable
  live opponent instead — `domains/Ylsrim/npc/balrog.lpc` (level 8,
  the domain's other low-level NPC) turns out to be dead/orphaned
  content: grepped the whole tree and it is never placed by any room
  or `SetInventory()` anywhere, only referenced by its own file and by
  `secure/cfg/races/balrog` (a playable-race entry, not a placement).
- **Combat**: `attack <target>` engages normally, exchanges
  proper damage messages, correct `hp`/`mp`/`sp` status-bar updates,
  skill-improvement messages ("You are a bit more adept with your
  melee attack/defense"), and resolves cleanly (traveller wandered off
  mid-fight per its own `SetWander(25)`, ending combat with no
  crash — `GetInCombat()` correctly returned to `0` afterward).
- **Death/resurrection**: this lib's death model is a **two-stage
  "become a ghost, then regenerate" system**, not permanent one-shot
  death. `body::eventDie()` toggles `GetUndead()` as a side effect
  (`SetUndead(!GetUndead())`); a mortal's first death flips it to `1`
  and routes through `player::eventDie()`'s `else` branch (message,
  `NewBody()`, half-heal, move to `ROOM_DEATH`
  `/domains/default/room/death`) — confirmed live via `eval
  ...->eventDie()`: correct "Consciousness passes from you..." message,
  landed in "Off the mortal coil", `score` correctly showed "the
  ghost"/"level 1 undead Human Fighter". The death room's `regenerate`
  command correctly calls `eventRevive()` + moves back to
  `ROOM_START`, confirmed live: `score` afterward correctly showed
  the character alive again ("the unaccomplished", no longer
  "undead"). **This subsystem is NOT silently broken here** (unlike
  the sibling `es1` finding flagged in this session's task brief) —
  full death→ghost→regenerate cycle verified live end to end.
  - A **second** `eventDie()` while already undead flips the flag back
    to `0` (mortal) and takes the `if(!GetUndead())` branch, which
    calls `eventDestroyUndead(agent)` — initially suspected as an
    undefined-function crash (same shape as the wxddym/shenmo `addn()`
    class of bug from this session's earlier sweeps), but on closer
    reading `lib/player.lpc:116` DOES define it, just as a permanently
    **empty stub** (`nosave void eventDestroyUndead(object agent) {
    }`). Confirmed live: a second forced death produces no crash and
    no visible effect at all beyond the title reverting from "the
    ghost" to "the unaccomplished" — this looks like an intentional
    "permanent death" hook that was simply never implemented in this
    archive. Left as an **observed content/design gap, not fixed**
    (deciding what permanent death should actually do is exactly the
    kind of content/design judgment call this project's scope
    excludes) — documented here rather than guessed at.
  - The death room's alternate `wander` command (an admitted secondary
    path alongside `regenerate`) moves to
    `/domains/campus/room/admissns`, a room from a `campus` domain
    this archive never shipped (only `default`/`Ylsrim` exist here) —
    `eventMoveLiving()` handles the missing destination gracefully
    (`eventMove()`'s own `find_object`/`catch(call_other(...))` fallback
    returns `0` cleanly), so this is a soft no-op ("You remain where
    you are") rather than a crash. Missing content, not a fix-worthy
    bug.
- **`get`/`drop`**: work correctly (verified with a cloned
  `/domains/Ylsrim/etc/pole`).
- **Shop/economy**: `buy ITEM from VENDOR` / `sell ITEM to VENDOR`
  verbs exist and route correctly to `lib/std/vendor.lpc`'s
  `eventSell()`/`eventShowItem()`, but a live end-to-end transaction
  was **not reachable this session**: the shops (`max`/armourer,
  `shiela`/weapon vendor) are day/night-gated
  (`domains/Ylsrim/room/armoury.lpc`'s `CheckOpen()` destructs the
  vendor NPC entirely at night) and this session's test window landed
  during in-game night both times it reached the armoury — confirmed
  this is the shop's own intentional day/night design (not a bug) by
  reading `CheckOpen()` directly. Separately, `armoury_storage.lpc`/
  `weaponry_storage.lpc` (the `SetStorageRoom()` targets `eventSell()`
  reads stock from) ship with **no preset `SetInventory()`** at all —
  so even during the day, `buy` would report "I have nothing like
  that to sell" until a player first sells something there, or an
  admin stocks it by hand. This looks like the intended
  "vendors buy your loot, no premade retail stock" design for this
  minimal example domain, not a missing-content bug, but is flagged
  here as **not fully verified live** (economy testing performed;
  the buy/sell code paths were read and are structurally sound, but
  a real day-side purchase was never actually completed).
- **`quit` + `debug.log`/`log/runtime` grep + reconnect after a real
  wall-clock gap**: `quit` prints the normal "Please come back another
  time!" every time; `debug.log` stayed empty and `log/runtime`'s line
  count did not change across every quit/reconnect cycle in this
  session (checked after each one, not just once). Reconnected after
  a real ~60+ second gap (not simulated) mid-session: `score`/`i`/
  `look` all correctly reflected the exact pre-quit state (title,
  class, room, inventory).
- **Standing cross-cutting bug-pattern sweep** (§7.121 float-in-int,
  §8.3a `private`+`add_action`/`call_out` demotion, §7.112 unguarded
  `init()` call_out chains, §7.122 autoload duplication, §7.123 bare
  file-scope assignment, §7.126 stale-`.c` door data, §7.129
  `tell_room()`/`message()` literal-`0` exclude, §7.130 unconditional
  `query_idle()`, §7.131 `find_living()`/`find_player()` registration,
  §7.132 `map()`-over-mapping argument binding, §7.133 undefined
  disconnect apply, §7.134 uninitialized array field, §7.135/§7.30
  missing lazy-init guard): grepped for every one of these shapes
  explicitly. All came back clean/not-applicable in this codebase
  except §7.124 (already covered in §10.2 above) — see the commit's
  companion AGENTS.md edit for the one-line summary of what was
  checked for each. Notably, this codebase's collections are
  overwhelmingly eagerly initialized in `create()` (`Quests = ({});`,
  `Exits = ([]);`, `DummyItems = ({});`, etc.) rather than relying on
  a lazy-init-on-first-access idiom, so the whole §7.30/§7.135 family
  of bugs doesn't really have the right shape to occur here in the
  first place. `find_living()`/`set_living_name()` (§7.131) is
  correctly wired (`lib/npc.lpc`/`lib/interactive.lpc` both call
  `set_living_name()`), confirmed live via `eval find_player(...)`
  working correctly throughout every test above.

### 10.4 Test character cleanup

All throwaway test-character saves (`Testwind`, `Wimpycheck`,
`Wimpye2e` — the last one never actually completed registration) were
deleted before committing, per this project's standing convention —
only the seeded `fluffos` admin account (`secure/save/creators/f/
fluffos.o`) remains under `secure/save/`.

### 10.5 Sibling-sweep check for ds386's round-two `eventRevive()` float bug (2026-08-27)

`ds386/NOTES.md`'s round-two pass found a NEW `AGENTS.md` §7.121-class
bug not covered by this lib's own §10.2/§7.124 Wimpy fix: `eventRevive()`
feeding float arithmetic (`GetMaxHealthPoints() * PERCENT_HP`-style
expressions) into `AddHealthPoints()`/`AddMagicPoints()`'s `int`
parameters. Checked this lib's own `lib/player.lpc:eventRevive()`
specifically for that shape: **not present**. This codebase's
`eventRevive()` only calls `eventCompleteHeal(GetMaxHealthPoints())`
(a full heal, no arithmetic) for HP and `AddMagicPoints(-(GetMaxMagicPoints()/2))`
for MP — plain integer division, no `PERCENT_MP`/`PERCENT_HP` float
`#define`s exist anywhere in this file. No fix needed; confirmed clean
by reading the code (no live re-test required for a no-op finding).

## Shop (2026-09-04 librarian slice)

No `hobbled()` in this generation (older Dead Souls V / Nightmare-IV
shape; `lib/body.lpc` heart_beat has no limb check). Creators inherit
`LIB_INTERACTIVE` only — `AddCurrency()` is on `LIB_PLAYER`/`living`,
so the seeded admin cannot hold a purse (`money` prints "coders don't
get salaries here!").

**Bug found and fixed (`compile_object` letter-dir mkdir):**
`secure/daemon/master.lpc` created `DIR_PLAYERS` and
`DIR_PLAYERS/<letter>/` with a chained `else if`. The first mortal
on a tree that has no `players/` yet (this archive only shipped
`creators/`) hits `mkdir(DIR_PLAYERS)` and then skips the letter
bucket. `SetPassword()` saves immediately, before `Setup()`'s
`create_save()`, so registration dies with `Could not open
/secure/save/players/s/<name>.o.tmp for a save` and the connect
object falls into a `>`/`What?` limbo. Later Dead Souls
(`deadsouls_fluffos`) already uses independent `if`s. Changed the
letter-dir line from `else if` to `if`. After reboot, mortal
`shopdsj` / `Play2026x` registered cleanly.

**Paid buy:** in-game day (`SEASONS_D->GetTimeOfDay()` = `"day"`),
Max present in `/domains/Ylsrim/room/armoury`. Storage ships empty
(intentional "vendors buy loot" design from §10.7). Admin cloned
`/domains/Ylsrim/armour/artrell_armour` into `armoury_storage`, then
`find_player("shopdsj")->AddCurrency("electrum", 40000)` and
`eventMove`'d the mortal to the armoury. `ask max to browse` listed
`001 a suit of leather armour`. `buy leather armour from max`:
"Here is a suit of leather armour for 29943 electrum!", inventory
the armour, purse 40000→10057 electrum (40000−29943). Integer
`GetCost()` (value 150 × bargaining markup × electrum rate
~68.83). No remaining programming bug on the buy path.

**拜师 analogue:** `ask roshd to join fighters`, already verified
in §10.7 (2026-08-27). Not re-run. Throwaway `shopdsj` save removed
before commit; `shopdsi` never got a save file (failed on the
mkdir bug).

## 深度功能测试（§10.7，2026-10-03）— compile warnings

Scope: every compiler warning the driver prints for this lib, fixed at its source
(AGENTS.md Conventions, 2026-10-03; KB 04 §6.10). Method: `python3
scripts/lpc_warnings.py dsI --fix` over all 585 `.lpc` files, a hand pass over what the
tool lists, a golden-master comparison of the 130 `lib/` programs against HEAD
(`scripts/ds_oracle.py`, KB 08 §10.12), and a pristine-tree live boot
(`scripts/pristine_tree.sh`; admin `fluffos`/`fluffwiz123`, a fresh mortal registered,
look/score/inventory, a 26-command admin battery).

Result: 1387 distinct diagnostics → 28, all of them in the nine files that never compiled
(§6 below). The 125 that survived the mechanical pass were one structural family, solved in
a second pass (below).

Mechanical (tool): 34 `#pragma no_warnings`-style lines deleted; 875 `nosave` functions
→ `protected` and 199 left public because the name is called through `->` or as a
function pointer; 115 unused locals removed (8 by hand); 2 unknown escapes; 16 `varargs`
on arg-count mismatches. The `nosave` function is the historical `static`→`nosave` port
artifact: the driver ignores the modifier on a function, so those functions were public
to every object; `protected` restores the original `static`. The oracle on the 130
`lib/` programs: 769 `pub`→`hid` flips, no other change in function resolution; every
flipped name was grepped for cross-object callers (the survivors are `this_object()->f()`
or driver callbacks: `add_action`, `input_to`, `filter(..., "fn", this_object())`).

Real bugs found while doing it (all fixed):
- `secure/include/lib.h` redefined `LIB_LIMB` to the non-existent `/lib/limb`; severing a
  limb died at `new(LIB_LIMB)` (KB 06 §7.210).
- `daemon/soul.lpc`: `res == who;` where `res = who;` was meant.
- `lib/living.lpc` `CanCastMagic()`: `if( !env ) "You are nowhere!";` lost its `return`,
  so a living with no environment went on to `env->GetProperty(...)`.
- `cmds/creators/force.lpc`: the usage line `"Force whom to do what?";` lost its `return`.
- `secure/cmds/players/tell.lpc`: `return ("help", ...)` is the comma operator and
  returned only the second value.
- `lib/npc.lpc` kept a private `Level` that collided with the inherited one; renamed
  `NpcLevel` (it is `nosave`, no save-file impact). `lib/nmsh.lpc` declared a second,
  unused `CommandFail` (the real one is in `lib/command.lpc`); removed.
- `lib/interactive.lpc` `SetId()`/`SetCapName()` were `void` but have value-returning
  siblings and callers; now return `UserId`/the name. `lib/std/limb.lpc`
  `int GetSaveString()` → `string`; `lib/command.lpc` `string GetClient()` → `int` (it
  returns 0); `secure/include/socket.h` had `ERROR_STRINGS 32` but 33 error codes and no
  `EEBADDATA`; `classes.h`/`races.h` had a stray `;` after a closing brace.
- `lib/std/room.lpc` `RemoveItem()`/`SetItems()` were `void` with bare `return`s in a
  family that returns `mixed`; `secure/cmds/creators/update.lpc` prototype type fixed.
- Unknown escapes (`"%s\.%s"` in `secure/daemon/letters.lpc`) and an empty `if` in
  `daemon/intermud.lpc` removed.

The `help` command is broken in a fresh clone and on the site (`get_dir()` of
`secure/cmds/common`, which the archive ships empty, returns 0): see KB 06 §7.212; the
eight directories the code names are now in `scripts/wasm_keep_dirs.txt`.

**Structural pass (same day): one file reached through two inherit paths.** The 60
`Redeclaration of global variable` + 37 `inherited from both X and X` warnings came from
five classes (KB 06 §7.213 has the mechanism): `LIB_CONTAINER` inherited `LIB_RADIANCE` and
`LIB_OBJECT` inherits it too, so `npc`, `interactive` (hence `player`/`creator`) and
`storage` (hence `corpse`, `limb`, `trap`, the chests) each carried two copies; `LIB_LIVING`
inherited `LIB_SMELL` next to `LIB_OBJECT`'s, and `corpse` inherited `LIB_SMELL` once more.
Fixes: `container.lpc` no longer inherits `LIB_RADIANCE` (its function returns the
contents' light; the classes that are both object and container already add
`object::GetRadiantLight()`, so the totals do not change; no room, container or holder
sets its own radiance, and the old branch for it divided by zero at ambient 0);
`living.lpc` lost `LIB_SMELL` and its pass-through `direct_smell_obj()`; `corpse.lpc`
lost the redundant inherit. The parser applies that exist on both sides
(`direct_look_obj`, `direct_look_at_obj`, `indirect_look_at_obj_word_obj`,
`inventory_visible`) are now spelled out in `npc.lpc` (object side wins, as the inherit
order made it) and `player.lpc` (living wins); `CanSell` existed twice with the same body
(`value.lpc` and `events/sell.lpc`), the copy in `value.lpc` is gone; `GetSave()` of
`lock`/`close`/`bait` collided with `item`'s: `seal.lpc` returns both lists, `storage.lpc`
and the pole leaf return `item::GetSave()` (nobody calls `GetSave()` virtually here).
Golden-master oracle against the first commit: only the intended differences (removed
duplicate variables and functions, the explicit resolutions, the two `GetSave()`
contents), `GetSaveString()` of every probed object unchanged. Live: pristine boot with no
warnings, `help` works, a fresh mortal registered, walked, looked, smelled, listened and
fought the Traveller (limb names and damage lines as before).


## 深度功能测试（§10.7，2026-10-05）— 主控 author_file()/domain_file()

驱动的 mudlib_stats 包在主控载入时各调用一次 `author_file(<主控文件>)` 和 `domain_file("/")`，要求返回字符串。本库这两个 apply 只为 domains / realms 目录下的文件返回名字，其余返回 0，所以每次启动都打印 `author_file() in the master file does not work, using root_uid as fallback` 和 `domain_file() in the master file does not work, using bb_ui as fallback` 两行，网页版每位访客的终端里都看得到。`secure/daemon/master.lpc` 改成与 fluffos 组织维护的 Dead Souls 上游（`deadsouls_fluffos`）相同的写法：其余文件的域返回 `"BACKBONE"`，作者返回 `"NONAME"`。域等于 backbone 域时驱动让对象沿用创建者的域，与返回 0 时相同；作者统计（`author_stats()`）多出一行 `NONAME`，汇总 realms 目录以外的对象（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比，主控载入段只少了这两行。

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 8 sites in 6 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value). Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). What it was: `prompt` / `editor` messages were never marked `MSG_NOWRAP` (`msg_class == "prompt" && msg_class == "editor"`). Changed: `/lib/interface.lpc` (1).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 1 terms). Changed: `/lib/lead.lpc` (1).

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/secure/sefun/sefun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## `help <topic>` on a plain clone and the help menu's column widths (2026-10-21, KB 06 7.212, 7.337)

The help daemon guarded `verbs/spells` and `verbs/undead` by hand, but `secure/cmds/common` (an empty directory of the archive, missing in a `git clone`) was still added unguarded: without it the first `help <topic>` printed `A runtime error occurred` (`Bad type argument to +. Had array and int`) and every later topic "could not be found". Every directory is now read through `DirList()` (`get_dir(pattern) || ({})`), the hand guards folded in; `help look` answers with the four directories removed (`PLAY_RMDIRS`). The numbered menus were cut to nonsense (`help commands`: `[1] a[2] a[3] b[4] b`, the same for `help races`): `/daemon/terminal` `no_colours()` hands `terminal_colour()` a table whose `RESET` is empty, FluffOS gives an empty `RESET` the ANSI reset sequence (15 bytes, written back into the table), so `strip_colours()` kept escape codes and `arrange_string()` cut every cell short. `no_colours()` maps `RESET` to a backspace and deletes it afterwards (the cure of the Dead Souls 3.x sefun); `help races` lists `[1] artrell [2] dwarf ...` in columns. Changed: `/daemon/help.lpc`, `/daemon/terminal.lpc`.

## Creator commands with no argument: the 0 goes straight into an efun (2026-10-21, KB 06 7.336)

Typed with no argument, a creator command gets 0 in its string parameter, and these commands hand it to an efun in their first statement: `Bad argument 1 to ...` at run time; nobody had run them. Each was confirmed without a login by calling `main()` with 0 inside one `lpcc` eval (`scripts/lpcc_bare.py`), then `scripts/lpc_fix_bare_arg.py` put a guard in front of the first use: a file with `GetHelp()` prints it and `return 1;`; one with no `help()` gets `return notify_fail("...\n");`. Changed (3 files, the efun that took the 0 in brackets): `/cmds/creators/force.lpc` (`sscanf`), `/cmds/creators/move.lpc` (`sscanf`), `/secure/cmds/creators/banish.lpc` (`lower_case`). Load check HEAD against the tree: no regression.

## `add_action()` registrations of functions nobody defines, second round: objects behind a macro path or that the static scan cannot settle (2026-10-21, KB 06 §7.349)

The first round's static scan could not read objects that inherit through a macro path (a `#define ROOM STD_DIR "room/room"` whose body starts with another macro) or an inherit it could not resolve, and skipped them as `UNSURE`; the second round fixed the resolver, rescanned, and asked `function_exists()` of those objects in a running driver. An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 1 registrations in 1 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/lib/bboard.lpc` (`cmd_save`). Most frequent: `cmd_save` x1. 

## Combat probe with the seeded administrator (2026-10-22): clean

`scripts/play_combat_probe.py dsI --account ... --clone ...`: the administrator cloned `/obj/friend`, `/domains/Ylsrim/npc/balrog` into its room and attacked each for 20 s (2 fights read): no driver line and no error text on the screen. (KB 08 §10.16)

## Pointers `(: name :)` to functions the object never defines (2026-10-22, KB 06 §7.355)

A `(: name :)` in an `item_desc` / `inquiry` / `chat_msg_combat` names a function that neither the object, its headers nor its parents have a body for: it compiles, and the use raises `*Undefined lfun pointer called: name` (`look THING` / `ask NPC about TOPIC` fail on the spot, a combat or idle chat pointer fails inside the NPC's `chat()` and the rest of that heart beat is skipped). `scripts/lpc_scan_callout_targets.py --kinds=lfun`. 1 more function(s) stay missing (other 1): the prototype is there and the body is lost, or it was never written, and no sibling lib's copy of the file can be copied as it is (it lacks the function, needs helpers this lib does not have, or has another signature); nothing invented: `/secure/lib/net/ftp.lpc`:`eventCmdPass`.

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 2 subdirectories of `log/`: `log/chan` (`secure/daemon/chat.lpc`), `log/harass` (`lib/interface.lpc`). Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. This lib's `log_file()` is `write_file(LOG_DIR + file, text)` and raises the same error for a missing directory (measured). `log/chan`, `log/harass` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## 深度功能测试（2026-11-03，values.lpc 截断）

`secure/sefun/values.lpc` 在 `convert_value` 的 `switch(val[1])` 处截断（EOF），sefun 无法编译。同系 dsII/ds386 等已将 `convert_value` 收成 `return 1` 并保留 `round()`；从 dsII 整文件恢复。证明：HEAD values FAIL unexpected EOF；树 PASS。

## 深度功能测试（2026-11-03，combat.lpc BLADES 截断）

`daemon/combat.lpc` 的 BLADES 在 damage<50 的半截字符串处截断（同 raw），后续 `$agent_name` 被解析成 `$var illegal outside of function pointer`。按 nightmare4 同点收束：在 damage<30 段末补 `}) });` 关闭数组并丢掉残缺段；`mixed array`→`mixed *`。证明：HEAD combat FAIL（$var×3）；树仍 FAIL（Undefined BLUNTS/KNIVES/PROJECTILES + GetMove `list` Illegal lvalue）。

## 深度功能测试（2026-11-03，combat.lpc GetMessages/#if 0）

收口后的尾与 nightmare4 一致：`GetMessages`（仍引用未随截断保留的 BLUNTS/KNIVES/PROJECTILES）整段 `#if 0`；`GetMove` 声明 `mixed list`。证明：先前 FAIL；树 `PASS /daemon/combat`。remote/war/bugs 仍按 NOTES 搁置。


## 深度功能测试（2026-11-03，memcheck / check_memory efun）

`secure/cmds/creators/memcheck.lpc` 裸调 `check_memory()`；FluffOS build-debug 无此 efun（需 DEBUGMALLOC），alone-scan `Undefined function check_memory`。`#if efun_defined(check_memory)` 包住，否则提示不可用。证明：HEAD FAIL；树 PASS。

## KB 06 §7.379 — 空信箱 save_letter（2026-11-10）

IIPS `save_letter` 空箱索引（KB 06 §7.379，2026-11-10）。

## `log/` keep 行补回与 environment() 空指针守卫（2026-11-10，KB 06 §7.358）

与 nightmare4 同族：`wasm_keep_dirs.txt` 里本库的 `log/*` 行曾全部丢失；已 `--apply`/`--merge` 补回。`lib/interactive.lpc` / `lib/talk.lpc` 对空 `environment()` 的 `call_other` 加了守卫（与 nightmare4 同一处）。

## 深度功能测试（§10.7，2026-11-10，Ylsrim 再测）

机械扫描（chat_empty / enable_player / mud_port / getdir_strip / member_array_char / cat_unchecked / keep_dir / cmp_chain FIX / cond_assign / literal_or / not_literal）对本库已空；本轮对 Dead Souls I 做 §10.7 再测（`scripts/pristine_tree.sh` + build-debug driver，port 40225）。

- **注册 / 重登**：`testaa` 新建（name→confirm→password→gender→email→race `pick human`→news）与既有角色重连均入局，控制台无 runtime error。
- **移动**：`start` → `d` → bazaar → kaliid → fighters hall / church；方向仍仅 `go <word>` 或单字母别名（`lib/nmsh.lpc`），与 2026-10-03 NOTES 一致，非 bug。
- **职业**：`ask roshd to join fighters` → score 变为 Newbie Fighter / Human Fighter；skills 列出 fighter 主副技能。
- **教堂门**：`press button` 只切换 `SetLocked`（听见 click），仍须 `open door` 再 `enter church` 才进得去——示例门设计，非锁死。进堂见 Ix'Tala；`s` 可出。
- **常用命令**：`look` / `i` / `inventory` / `score` / `who` / `say` / `help commands`（pager `q` 退出）/ `quit` 正常；全程 `debug`/`driver` 控制台安静（无 `*Error` / `Warning:` / Bad argument）。
- **lpc_warnings**：与既有 NOTES 一致——`mraces` / `war` / `bugs` / `remote` / `A_WEARON` / `ucache` 等 creator/daemon 残件仍 FAIL，玩家可达路径未触及；未新增可修告警。

本轮无新编程缺陷。NEXT：alone leftovers（cmp_chain `body:other` 等）仍 skip-heavy；下一 thin 可挑 dsII / Discworld / Nightmare 栈中较早的 2026-11 条目。

## 深度功能测试（§10.7，2026-11-15，重测）

pristine + build-debug（归档端口 `40225`，测试端口 `49225`）。`scripts/play_login.py` 完成注册与基础游戏内命令验证（`rc=0`、`out_errs=0`、`log_hits=[]`），无未捕获 runtime error 或新增可修警告。本轮无新编程缺陷。

## 缺失目录 `get_dir()` 返回 0 保护修复（2026-11-15，KB 06 §7.391）

- 修复 `lib/detect.lpc` `else` 分支第 82 行：此前第 49 行已保护，但第 82 行仍在 `/verbs/spells/` 缺失时将 `get_dir()` 返回的 `0` 传入 `map()` 并触发 `spells[random(0)]` 越界；现补充 `|| ({})` 与 `if (!sizeof(spells))` 优雅回退。
- 已通过 `lpcc_eval.py` 修前（`*Bad argument 1 to EFUN map()`）→ 修后 `ZZT detect_magic=ok` 及 `play_boot.sh` + `play_stop.sh`（port 47303）验证。
## `/daemon/verbs.lpc` `get_dir()` 返回 0 崩溃修复（2026-11-19，KB 06 §7.391）

- 为 `daemon/verbs.lpc` 中 `DIR_VERBS` 及子目录 `*.lpc` 的 `get_dir()` 补全 `|| ({})` 空数组兜底。
- 验证：`lpcc_eval.py --at /open/zzeval.lpc` 加载 `/daemon/verbs` `PASS`（`v=1`），`play_boot.sh` + `play_stop.sh`（port 47339）零错误，`scripts/lint.py` 零告警。

### 深度功能测试（2026-11-29 Readiness Pass Wave 2）
- 注册/重登/漫游零报错；修复 `/cmds/creators/mraces.lpc` 缺失 `<preset_npc_races.h>`（改用 `load_object(RACES_D)->GetRaces()`），`cmds/` 达到 36/36 全加载。

## Readiness C2 Wave 2 深度复测（2026-12-18）

- 登录/重登：`play_survey.py --relogin` 新人 `11` 步进入起始房 `[d]`，`0` 实机报错，重登 `in:0`；修复后复测相同。
- 漫游：`play_walk_probe.py` `1` 房 / `2` 步 / `0` 发现（起始房只有 `down`/`enter`，本库方向须用单字母 `d` 或 `go <dir>`，探针的整词 `down` 只会停在原地，属既有设计）。手工补测：`d` → 中央集市 → `n` / `w` / `e` → 战士公会 / 教堂街 / 集市南端，全程控制台无报错；教堂木门要先 `open door`，酒馆 `lars` 在 `enter pub` 之后，均非 bug。
- 指令巡检：`play_sweep_lib.py`（quick，`118` 个凡人指令 / `460` 行）`0` 控制台报错；`7` 条 findings 全是设计内的提示符/分页器：`bug`、`praise`（编辑器，`q` 关闭）、`converse`（`.` 关闭，`4` 种参数形状）、`help`（`more` 分页器 `stuck-reconnect`）。
- 战斗：`play_combat_probe.py` 因起始房无 NPC 报 `no ids in the start room`（`0` findings，`play_combat_probe` 仅认整词方向）；手工 `attack roshd`（战士公会，`Roshd Burlyneck`）`5` 场：回合、被击杀成鬼魂、`Off the mortal coil` 死亡房、`regenerate` 复活回起始房均 `0` 控制台报错。（本库动词是 `attack`，没有 `kill`；`Lars` 酒馆与 `priest` 教堂在 `0` 级新人身份下不可达。）
- 编译告警：`lpc_warnings.py` `579` 份可编译、`6` 份不可编译，`0` 条真实告警；不可编译者均无法在玩家路径上到达，保持原样（moot）：`daemon/services/ucache.lpc`（`daemon/services.lpc` 的 `#include` 片段，`eventSave` 由包含方 `inherit` 提供，文件内自述）、`daemon/tmp/A_WEARON.lpc`（缺 `A_WEARON` 的遗留碎片）、`daemon/war.lpc`（半成品，无任何 `WAR_D` 引用，缺 `GetEnemies`/`WAR_INTERVAL`，需要归档里没有的上游代码）、`secure/daemon/bugs.lpc`（孤儿，`BUGS_D` 指向 `/daemon/bugs`）、`secure/daemon/remote.lpc`（RCP 端口 `PORT_RCP` 远程守护，`eventWrite` 签名依赖上游 socket 库，归档缺失）。`lpc_load_census.py` 抽样 `296/300` 载入，余下 `4` 个即上述 `ucache`/`A_WEARON`/`remote` 与故意写坏的示例 `domains/Ylsrim/broken/jar`。
- 可达性：`lpc_reach_census.py` 对本库给出 `NOSTART`（起始房由 `DIR_STANDARD_DOMAIN "/room/start"` 宏拼接，脚本只识别字面量 `START_ROOM` 字符串），因此用 load census 的抽样数字代替；`domains/` 下仅 `default` 与 `Ylsrim`。
- 修复 `/domains/default/room/death.lpc` `wander()`：幽灵在死亡房输入 `wander` 会被送往归档里不存在的 `/domains/campus/room/admissns`（后期 Dead Souls 的 campus 域），实机复现 `A runtime error occurred`，鬼魂留在死亡房；改为送回现有的 `ROOM_START`（`regenerate()` 已用同一宏），保留 LF。`lpcc` 编译 `rc=0` 无告警，死亡后 `wander` 由报错转为进入起始房，`regenerate` 仍正常复活。
- 端口 `48520..48525`；所有驱动按单元停止，`0` 残留；运行期产物已复原。
