# Mortal Remains -- porting notes

Source: `git clone https://github.com/clockworksoul/MortalRemains` (commit
`3e9c6a98f9f78629d6e693570f698a043be634d2`, cloned 2026-08-26). The
repo's own `README.md` is a short first-person note from "Cyanide", the
mud's original admin, releasing the code into the public domain: "Mortal
Remains was based on the TMI-2 mudlib version 1.4 alpha." Confirmed
genuine and sizeable before investing further effort: 13,515 files,
85MB raw, real multi-year (1997-2000) wizard-authored content across
dozens of home directories, a real historical `log/runtime`/`log/log`
with entries dated back to 1999-2000, and archived player save data
(`.o` files) for real accounts from that era. Slug `mortremains`,
number 929, port 40231.

## 1. Two subtrees excluded/noted before conversion

- **`lima-1.0a8/`** (top-level sibling of `1.4alpha/`): a completely
  separate, self-contained mudlib (the Lima mudlib) with its own
  `lib/`, `etc/config.lima`, driver-build scaffolding. Nothing under
  `1.4alpha/` references it (confirmed by grep). Excluded from
  `raw/`/`work/` entirely before running `convert_lib.sh`, matching
  this project's convention for bundled-but-unrelated codebases.
- **`adm/AFD/`** (~870 files, inside the real mudlib root): a
  completely orphaned, self-contained alternate object-system snapshot
  (its own `body.c`, `room.c`, `object/prop_logic.c`, etc., with its
  own `attic/`/`old/` subdirectories) that nothing anywhere else in the
  live tree inherits, includes, or references (confirmed: `grep -l
  "adm/AFD"` across the rest of the tree returns zero hits). Left in
  place, undocumented as dead weight -- not deleted, not fixed. This
  subtree alone accounts for roughly a third of the compile sweep's
  remaining failures (515 of ~3287 in the first pass); none of it is
  reachable from the live game.

## 2. Conversion

Pure ASCII archive (English-language mud) -- confirmed via a
pre-check (`grep -rlP '[\x80-\xFF]'` found zero non-ASCII source
files) before running `convert_lib.sh`, so the encoding step was a
no-op as expected. 7928 `.lpc` files after the `.c`->`.lpc` rename;
9208 literal `.c"` references fixed; 284 local angle-bracket includes
converted to quotes; 214 files touched by the `static`->`nosave`
sweep. One collision from the `static`->`nosave` sweep, per AGENTS.md
\S4.3's known class: `u/l/lysander/workroom.lpc` had a `"static":
"..."` mapping key (a help-topic word, not a path) that the sed
rewrote to `"nosave":...`; reverted by hand. No `#define nosave
static`/`#define protected static` compatibility-shim collision found.
All headers resolve through a single global `/include/` directory (no
`<local.h>`-style per-directory includes anywhere in this codebase),
so no `get_include_path()` master apply was needed.

## 3. The master-boot-blocking crash: `explode("/", "/")` returns an
   EMPTY array on this driver, not MudOS's two empty strings

The single highest-impact bug in this port, and the hardest to
diagnose -- a completely silent crash with no error text printed
anywhere, discovered only via `gdb --batch -x 'catch throw' -x run`.

Boot got as far as compiling master.lpc and simul_efun.lpc cleanly
(warnings only), then aborted with just:

```
The simul_efun (/adm/obj/simul_efun) and master (/adm/obj/master) objects must be loadable.
Please check log files for exact error.
```

...with genuinely nothing else in `debug.log`, `log/runtime`, or
stdout -- the driver's own `mudlib_error_handler` path apparently
swallows the underlying error text when it fires this early in boot
(worth a look for whoever hits this again, but not investigated
further here since the crash itself was fully diagnosed another way).
A gdb backtrace on the C++ exception throw nailed it exactly:

```
#1  error_handler (err=0x... "*Array index out of bounds.\n")
#2  error (fmt=0x... "Array index out of bounds.\n")
...
#5  apply_master_ob (fun=5 [APPLY_DOMAIN_FILE], num_arg=1)
#6  set_master (ob=...)
```

`set_master()` (part of the driver's `PACKAGE_MUDLIB_STATS`
bootstrap, called from `init_master()` the moment `master.lpc` first
loads) calls `master->domain_file("/")` to establish the backbone
domain name. `master.lpc`'s `domain_file()`:

```lpc
string domain_file( string filename )
{
    string *path;
    path = explode( filename, "/" );
    if( !path ) return "NONAME";
    switch( path[0] )        // <-- crashes here for filename == "/"
    { ... }
}
```

The original TMI-2 authors clearly wrote this expecting old MudOS's
`explode("/", "/")` to return `({ "", "" })` (or at least some
non-empty array) -- `path[0]` would then safely be `""`, falling
through to `default: return "NONAME";`. This driver's sane-explode
semantics instead return a genuinely **empty** array for that input,
so `path[0]` throws `Array index out of bounds.` immediately, before
`master_ob` is even fully live, aborting the whole boot. `author_file()`
has the exact same latent defect (same `if (!path) return...` guard
that never checks `sizeof(path)`), though it happens not to be
reachable with an empty-array input from this driver's own bootstrap
call (it's invoked with the master file's own path, which always
explodes non-empty). Fixed both defensively:

```lpc
if( !path || !sizeof(path) ) return "NONAME";
```

This is the same underlying "SANE_EXPLODE_STRING empty-array edge
case" bug class flagged in this project's general checklist, just
hitting a master-apply chokepoint instead of ordinary mudlib code, and
therefore fatal to the entire boot rather than a single feature.

## 4. `ref` is a reserved word on this driver (`__REF_RESERVED_WORD__`)

Confirmed via the compiler source (`lexer_utils.cc`: `{"ref", L_REF,
0}`) and this driver's own advertised feature list
(`__REF_RESERVED_WORD__` in its startup dump) before touching
anything. Four sites used `ref` as a plain identifier (parameter or
local variable name):

- `adm/daemons/channels.lpc` (**preloaded**) -- `object ref` parameter
  to `create_channel()`, plus a local `object ref;` in
  `register_channel()`. Renamed to `refob`.
- `adm/daemons/ref_d.lpc` -- `string ref;` local in `resolv_ref()`.
  Renamed to `refname` (only the identifier; the quoted string key
  `"ref"` used elsewhere in the same function via
  `this_player()->query("ref")` is untouched, since that's genuinely a
  property name, not the reserved word).
- `cmds/file/_changelog.lpc` -- `void pop_coder(int ref)`. Renamed to
  `refidx`.
- `u/c/cyanide/working/channelsFE.lpc` -- a personal wizard-sandbox
  draft copy of `channels.lpc` with the identical bug shape; fixed for
  consistency even though it's not reachable from anything live.

`cmds/object/_ref.lpc` (a genuine "ref" command implementation) was
checked and does NOT hit this bug -- it only uses `ref_name` and the
quoted string `"ref"`, never a bare `ref` identifier.

## 5. `inherit` textually after global variables -- four independent
   instances, one with severe cascading impact

The classic \S6.1 dialect bug ("Illegal to inherit after defining
global variables"), but this codebase has it as a **recurring
authoring habit** rather than a single shared-header bug -- found
independently in at least 4 completely unrelated files, plus ~200
more scattered across individual non-preloaded personal content files
(see \S8 below):

- **`adm/daemons/rebootd.lpc`** (**preloaded**) -- `int count_down =
  28800;` before `inherit TIME_D; inherit DAEMON;`. Reordered.
- **`adm/daemons/registryd.lpc`** -- `int active = INACTIVE; mapping
  reg_map = ([]);` before `inherit "/adm/daemons/timezone";`. This one
  is called (unguarded) from `logind.lpc`'s very first `get_name()`
  handler on every login attempt (`REGISTRY_D->query_active()`), so a
  broken `registryd.lpc` meant **every single connection attempt**
  crashed with `*No program in object '/adm/daemons/registryd'!` the
  instant a name was typed. Reordered.
- **`std/monster.lpc`** -- `object tmp; nosave int speed, hb_status;`
  before `inherit LIVING;`. **The single biggest compile-sweep win in
  this port**: `std/monster.lpc` is the universal NPC/monster base
  class (every mob, animal, and non-player creature in the entire
  ~13,500-file archive ultimately inherits it), so this one fix
  resolved **1770 of the ~3287** first-pass compile failures in a
  single edit -- a textbook instance of AGENTS.md \S6.4's "one shared
  root cause, not N bugs." Reordered.
- **`d/Ancients/rooms/wizrm.lpc`** -- `object maker;` before `inherit
  ROOM;`. This is "The Immortal's Hall", the room every *promoted
  wizard* lands in on login (distinct from the ordinary player start
  room) -- a broken copy meant every wizard login crashed with `*No
  program in object '/d/Ancients/rooms/wizrm'!` right after the news
  screen, immediately followed by a secondary `*Bad argument 3 to EFUN
  message()` from the failed move. Only surfaced once the admin
  account was actually promoted to wizard and logged back in (see \S7)
  -- ordinary player accounts never touch this file. Reordered.

## 6. `std/user/tsh.lpc`: `private inherit` + qualified super-call
   (`Name::func()`) is rejected by this driver even from the SAME
   file that declared the private inherit

A new driver-dialect finding for this project's catalog. `tsh.lpc`
does `private inherit STACK_ADT;` (a directory-stack push/pop/query
ADT) and then, from **within its own `pushd()`/`popd()`/`dirs()`/
`initialize_tsh()` functions**, calls the base class's functions via
the qualified super-call syntax: `stack::push(path)`, `stack::pop()`,
`stack::query_stack()`, `stack::alloc(pushd_size)`. This is the
idiomatic way to reach a privately-inherited base's functions and
compiles fine on many LPC drivers -- but this driver's compiler
(`compiler.cc`'s function-lookup logic) rejects ANY qualified
`Name::func()` call to a function whose inherit was declared
`private`, unconditionally, with no special case for "the caller is
the very file that declared the private inherit":

```cc
if (tmp == -1 || (ip->type_mod & DECL_PRIVATE)) {
  yyerror("Called function is private.");
  goto invalid;
}
```

Confirmed by compiling `tsh.lpc` standalone (not just as part of a
larger inheritance chain) -- identical 4 errors either way, ruling out
any interaction with how `tsh.lpc` itself later gets inherited into
`std/user.lpc` via `include/user.h`. Fixed by dropping the `stack::`
qualifier -- privately-inherited functions remain directly (unqualified)
callable from within the declaring file on this driver, so `push(path)`,
`pop()`, `query_stack()`, `alloc(pushd_size)` resolve correctly without
the qualifier. (A separate, pre-existing dangling reference in the same
file -- `history::hist_alloc(hist_size)`, where no `HISTORY_ADT` is
ever inherited at all -- was investigated and left alone: this driver
does NOT flag it as a compile error at all for reasons not fully
tracked down, and a code comment in the same block ("According to Beek,
the next 2 lines should go, but that kills history completely") shows
the original authors already considered this code suspect; not a
driver-compat blocker either way, so left as pre-existing dead-ish
content per policy.)

## 7. Master's `valid_write()`/`valid_read()` bare-equality fallback
   never matches the driver's extension-appended filename (\S7.49)

Exactly the catalogued bug class. `master.lpc`'s `valid_write()`/
`valid_read()` fall back to `file == data_file(user) ||
file == user_data_file(user)` when the group/path-based ACL doesn't
otherwise grant access -- but `data_file()`/`user_data_file()` both
return the BARE path (no extension), while this driver's
`save_object()`/`restore_object()` efuns pass the FULL filename
(`.o` already appended) to the master apply. The two never matched,
so **every player's own save silently failed ACL** the moment a real
save fired. This didn't show up at boot or at `look`/`score` -- it
first fired at the password-confirmation step of brand-new character
registration (`std/connection.lpc`'s `set("password", ...)` triggers
an autosave via `save_data_conn()`), with the exact symptom AGENTS.md
predicts: `*Denied write permission in save_object().` Fixed both
functions:

```lpc
return( file == data_file( user ) || file == data_file( user ) + ".o" ||
  file == user_data_file( user ) || file == user_data_file( user ) + ".o" );
```

## 8. THE most severe bug: `exec()`'s ACL wrapper's `deep_inherit_list()`
   check silently denied EVERY new character's connect(), forever

The single most severe bug found in this port -- it silently blocked
**100% of new character registrations** from ever completing, with no
compile error, no crash, and no log entry of any kind; only a generic
mudlib message ("Error connecting to your body... try again...") that
looked at first glance like ordinary content/flavor text.

`std/connection.lpc`'s `connect()` (called as the very last step of
character creation, from `newuserd.lpc`'s `finish_up3()`) does:

```lpc
if (!exec(body_ob, this_object())) {
    write("Error connecting to your body... try again...\n");
    body_ob->remove();
    remove();
    return 0;
}
```

`exec` here isn't the raw driver efun -- it's shadowed by a mudlib ACL
wrapper in `adm/simul_efun/overrides.lpc`:

```lpc
nomask int exec(object to_obj, object from_obj) {
    ...
    New = base_name( to_obj );
    if( New != CONNECTION && member_array("std/body.lpc",
        deep_inherit_list( to_obj ) ) == -1 )
        return 0;
    ...
}
```

The intent is clear: allow `exec()` onto the player's own connection
object, OR onto anything that inherits `std/body.lpc` (i.e. a real
player body). But this driver's `deep_inherit_list()` efun
(`array.cc`) always prepends a leading slash to every returned program
name (`add_slash(pr->filename)`), returning `"/std/body.lpc"` --
never the bare `"std/body.lpc"` the mudlib code checks for. Since
`body_ob` for a brand-new character is never itself equal to
`CONNECTION`, this `member_array()` call ALWAYS returned `-1`, and
`exec()` ALWAYS returned `0` -- **every single new character's
connect() failed**, `body_ob` and the connection both got destructed,
and the game silently dropped the player with a plausible-sounding
"try again" message that, if actually retried, would fail exactly the
same way every time.

Diagnosed by temporarily instrumenting `connect()` to print
`interactive(this_object())` / `interactive(body_ob)` / the literal
return value of `exec()` (confirmed: both preconditions for a
*successful* `exec()` held -- `this_object()` interactive, `body_ob`
not yet interactive -- yet `exec()` still returned `0`), which ruled
out the driver's own `exec()` efun and pointed straight at a mudlib
override; `grep -n "^int exec\|nomask int exec"` then found it in one
shot. Fixed the one-line string comparison:

```lpc
if( New != CONNECTION && member_array("/std/body.lpc",
    deep_inherit_list( to_obj ) ) == -1 )
    return 0;
```

Verified with a fresh full registration end to end (see \S10) --
character creation completes, `connect()` succeeds, the new player
lands in the real game world instead of being silently dropped.

## 9. Smaller fixes

- **`AVERAGING_NUM.0` float-promotion dialect** (\S6.3's catalogued
  class) -- `adm/daemons/usage_d.lpc` (**preloaded**) and its
  near-identical twin `adm/daemons/usage_i.lpc`, both `if (times ==
  AVERAGING_NUM.0)`. Rewritten as `(AVERAGING_NUM * 1.0)`.
- **`TYPE array NAME` old-MudOS declaration dialect** -- 5 sites in
  `u/c/cyanide/public_html/cgi/autodoc.lpc` (a wizard's personal
  web-CGI handler object, real LPC despite living under
  `public_html/`), e.g. `string array commands = get_dir(...)`.
  Rewritten as `string *commands`.
- **Undefined variable `k`** (pre-existing author typo, not a
  conversion artifact) -- `std/body/attack.lpc`'s `output_attack()`
  has TWO near-identical `for` loops over `contents`; the first
  correctly declares `for (int k=0; ...)`, the second just says `for
  (k=0; ...)` with no type, so `k` was never declared in that scope.
  Fixed by adding `int`.
- **`std/private_room.lpc` (+ 10 near-identical copies across wizard
  homes) -- `void`-declared functions whose bodies use a macro that
  unconditionally returns a value.** `CHECK_PROT(n)` expands to `if
  (check_prot(this_player(), n)==0) return 1;`; six functions
  (`guest_add`/`guest_ban`/`guest_remove`/`guest_unban`/`guest_list`/
  `guest_help`) use this macro but were declared `void`, producing
  `error: Type of returned value doesn't match function return type (
  int vs void )` -- 6 sites x up to 11 independently-copy-pasted files
  (`std/private_room.lpc`, `std/attic/private_room.lpc`, and personal
  `workroom.lpc`/`lroom.lpc`/`wrkrm.lpc`/`wrkrm2.lpc` copies belonging
  to `chronos`, `cyanide`, `zur`, `kyako`, `ashdraven` (x2), `gasman`,
  and `dyrin`'s attic (x2)) for 639 raw error lines total. Verified all
  11 copies share the exact same six-function shape before applying a
  uniform, `libs/mortremains/work`-scoped sed to all of them (fixed
  9/11 outright; the two `wrkrm2.lpc` copies -- `ashdraven`'s and
  `dyrin`'s attic copy -- still fail for a separate, pre-existing,
  unrelated reason, see \S11). Fixed by changing the six functions'
  declared return type from `void` to `int` (both the forward
  prototypes and the definitions) -- their return value was already
  effectively meaningful (via the macro) and universally ignored by
  every caller either way, so this changes nothing observable.

## 10. Admin account seeding

Registered `fluffos`/`Mud@2026` through the real, full registration
flow (name -> confirm -> password -> confirm password -> email -> real
name -> stat/race/gender/alignment menu -> "done" -> confirm) exactly
like any other new character, landing in the real starting room (The
YMAA, Decatur) with `look`/`score`/`who` all producing correct output,
then a clean `quit` that closes the connection.

Granting admin here needed **two separate, independent steps**,
neither of which alone was sufficient -- worth recording since this is
a new bug-class shape for this project's \S1.5 catalog:

1. **File-permission ACL** (`adminp()` / write access): this codebase
   gates `adminp()` through `master()->query_member_group(name,
   "adminaccess")`, backed by the DATA file `adm/etc/groups`
   (`(adminaccess)    (admin):spooner`). Added `fluffos` to that line
   (`(adminaccess)    (admin):spooner:fluffos`) -- this alone grants
   full read/write ACL everywhere (`adm/etc/access`'s `(/)` line
   grants `(adminaccess)[rw]`), confirmed live via `update <path>`.
2. **Wizard command-set / rank flag**: file-permission ACL is
   completely separate from whether the *in-game command dispatcher*
   ever offers wizard commands at all. That's gated by a `wizard`
   property on the CONNECTION save object (checked by
   `std/body.lpc`'s `init_setup()`: `if ((int)(link->query("wizard")))
   { set("wizard", 1, MASTER_ONLY); enable_wizard(); }`, called on
   EVERY login via `logind.lpc`'s `enter_world()` -> `user->BODY_OB->
   setup(0)` -> `init_setup(0)`, not just first-time creation) plus the
   body's own `PATH` property (which command directories are
   searched). The mudlib's own normal promotion path
   (`cmds/adm/_makewiz.lpc`) requires an ALREADY-active admin to run
   it in-game -- but the archive's only pre-existing admin accounts
   (`cyanide`, `chronos`) have real, unknown 1999-era passwords, and
   `AUTO_WIZHOOD` (a global "everyone who registers becomes a wizard"
   switch) is `#define`d then immediately `#undef`ed in `config.h`
   (deliberately disabled by the original authors -- flipping it back
   on would be a content/behavior change affecting every future
   registration, out of scope here). Instead, replicated exactly what
   `_makewiz.lpc` itself does, directly on the save DATA: appended
   `wizard 1` to `data/std/connection/f/fluffos.o`, and in
   `data/std/user/f/fluffos.o` changed the body's saved
   `"wizard":0` to `"wizard":1` and `"PATH":"/cmds/std"` to
   `"PATH":"/cmds/std:/cmds/object:/cmds/xtra:/cmds/file:/cmds/wiz"`
   (the exact `NEW_WIZ_PATH` macro value `_makewiz.lpc` would have
   assigned). Verified live end to end on the NEXT login (not the same
   session): wizard news section appears, `who` shows the `[NEO]`
   alignment marker, login correctly routes to "The Immortal's Hall"
   (the wizard start room, itself needing the \S5 `wizrm.lpc` fix to
   even load), and `update /std/room` succeeds with "Updated and
   loaded." -- this project's canonical read+compile ACL smoke test.

## 11. Compile sweep results and known remaining gaps

`lpcc_check.sh`'s full batch sweep, after the fixes above: **6246
pass / 1682 fail** out of 7928 total `.lpc` files (78.8% pass rate).
Given this archive's real composition -- an entirely orphaned ~870-file
dead subtree (\S1) plus roughly 13,000 files of genuine, messy,
multi-author 1997-2000 wizard-home content including abandoned drafts,
truncated experiments, and personal scratch files -- this is
consistent with (proportionally messier than, but the same *kind* of
gap as) the handful of non-boot-critical failures documented on
smaller, cleaner archives elsewhere in this collection. None of the
remaining failures are preloaded or reachable from the standard
registration/gameplay path exercised in \S10. Breakdown of the
remaining 1682:

- **~515 attributable to `adm/AFD/`** (\S1) -- entirely dead, orphaned
  code, not investigated further.
- **~200 more scattered instances of the \S5 "inherit after global
  variables" bug**, now diffuse across individual non-preloaded
  content files (personal monsters/spells/rooms/items) with no single
  file responsible for more than 5 occurrences -- the shared-root-cause
  phase is exhausted (per AGENTS.md \S6.4's own guidance: fix the
  *shared* causes, don't blindly bulk-fix scattered per-file instances
  in a 13,000-file archive). Left as a known, mechanically-identical,
  low-priority content gap.
- **Missing headers, truncated files, and genuinely abandoned/dead
  experiments scattered across personal wizard homes** (`u/*/`) --
  e.g. `#include shit.h`, `#include /players/jyd/lib/strings.h`
  (a path from a different, unrelated mud entirely), a wizard's own
  `.plan.lpc`/`plans/plan76453.lpc` scratch files. Per this project's
  policy, not fabricated or fixed -- these predate this port and are
  not driver-compat issues.
- **Two `wrkrm2.lpc` copies** (`u/a/ashdraven/rooms/wrkrm2.lpc` and
  `attic/dyrin/rooms/wrkrm2.lpc`) still fail after the \S9 CHECK_PROT
  fix, for an unrelated, pre-existing reason (`warning: Non-void
  functions must return a value` at a bare `return;` in an
  `int`-returning function, present in the ORIGINAL archive before any
  of this port's edits) -- confirmed via the pre-fix sweep log that
  this was already a separate failure mode on these two files
  specifically (their `wrkrm.lpc` siblings in the same two home
  directories compile clean). Not investigated further; personal,
  non-preloaded, non-boot-critical content.
- **A pre-existing, cosmetic author bug in `cmds/object/_update.lpc`**
  (the wizard `update` command itself): `if(extract(file,
  strlen(file)-2, strlen(file)-1) != ".lpc") file += ".lpc";` compares
  a 2-character slice against a 4-character literal, so the condition
  is ALWAYS true and `.lpc` gets appended even when the caller already
  included it (`update /std/room.lpc` -> looks for
  `/std/room.lpc.lpc`, "does not exist"). Harmless in normal use since
  players conventionally omit the extension (`update /std/room` works
  correctly, verified in \S10); left alone as original-author content,
  not a driver-compat issue.

## 12. Genuine outbound network connection at boot -- do not sweep into
    automated reboot loops

`adm/daemons/channels.lpc` (**preloaded** by default) calls
`I3_DAEMON->query_chanlist()` from its own `create()`, which
auto-loads `adm/daemons/network/I3.lpc`. That file's `create()`
unconditionally does:

```lpc
router_socket = clone_object(SOCKET, SKT_STYLE_CONNECT_M,
                             I3_ROUTER, (: read_callback :),
                             (: close_callback :) );
```

`I3_ROUTER` is `"205.218.122.131 9000"` -- a real, hardcoded public IP
from the Intermud-3 network circa 1999-2000 (almost certainly long
dead by now, but the attempt itself is real and unconditional on
every boot; a live `ss`/`ping` check during this port's own test boots
found no established connection or SYN-SENT socket, consistent with
that address being unreachable today, not with the mudlib refraining
from trying). Also opens a local **listening** socket on `__PORT__ +
3` (40234 for this port assignment) for `OOB_TCP`. This is genuine,
intended upstream functionality (the same class of finding as `imud`
and `dsI` elsewhere in this collection), not a bug to patch away -- but
per this project's established convention, **`mortremains` should not
be swept into high-frequency automated re-boot/deep-test loops** the
way most of this corpus safely can be, since each boot is a real
outbound network event, even if the far end is currently unreachable.

## 13. Verification performed

- Full clean boot with zero fatal errors, `Initializations complete.`
  reached, driver idles normally in its event loop (confirmed by
  letting a `timeout` SIGTERM catch it mid-`epoll_wait`, not mid-crash).
- A brand-new character (`Fluffos`) registered end to end through the
  REAL menu-driven creation flow (name, confirm, password, confirm
  password, email, real name, stat-reroll/race/gender/alignment menu,
  "done", confirm) -- landing in the real starting room (The YMAA,
  Decatur), not a void or error state.
- `look`, `score`, `who`, and a clean `quit` (server closes the
  connection) all verified producing correct, well-formatted output
  post-login.
- Admin account (`fluffos`/`Mud@2026`) verified on a SEPARATE, later
  login: wizard news section, `[NEO]` marker in `who`, correct routing
  to the wizard start room, and `update /std/room` succeeding
  ("Updated and loaded.") -- this project's canonical read+compile ACL
  smoke test.
- `log/debug.log` and `log/runtime` (the latter a real historical file
  dating to 1999-2000, confirmed via `stat` that this port's own test
  sessions never appended to it once the fixes above landed) both
  clean of any new fatal errors across every verification pass above.
- Outbound-network check performed (\S12) -- no established connection
  found live, but the code path and hardcoded target address are real
  and documented regardless.
- WASM status: not attempted (`wasm_status` left `""` per task scope).

## 深度功能测试（§10.7，round two） / Deep functional test (AGENTS.md §10.7)

First real *playthrough* pass on this lib (the onboarding session above
only verified registration + `look`/`score`/`who`/`quit` + the admin
promotion). Read `help newbie` first (points at "the fellow in the
center of town" for starter equipment/leaflet/map, and `help classes`
names Alucard at the Intersection as the class-hall directory), then
played a full, continuous session as a real English-named character
(`Bramwell`) on the native driver, using a second admin connection
(`fluffos`/`Mud@2026`) only for `update`s and diagnosis. Found and
fixed four independent, severe, live-blocking bugs plus one duplication
bug -- collectively the newbie helper, ~95% of ordinary room-to-room
movement, and two of the five advertised class halls were all
unreachable before this pass, none of it visible to `lpcc_check.sh`,
a clean boot, or the earlier registration-only smoke test.

### 1. `cmds/std/_go.lpc`'s extension-check slice is 2 characters, not 4 -- blocks essentially every ordinary room exit whose destination path literal already includes `.lpc`

The single most severe bug found in this pass. `cmd_go()` (the
function underlying every directional movement command -- `north`,
`east`, etc. all alias to `go <dir>`) does:

```lpc
fn = exits[dir];
if (fn[<2..<1] != ".lpc") {
    fn += ".lpc";
}
if (file_exists(fn)) {
    to = find_object_or_load( exits[dir] );
    ...
```

`fn[<2..<1]` is only the LAST TWO characters of the path, which can
never equal the 4-character string `".lpc"` -- so the append always
fires. If the room author's own `exits` mapping literal already ends
in `.lpc` (confirmed the overwhelming majority convention in this
archive: 4597 grepped exit-value literals include `.lpc` explicitly,
vs. 225 that don't), `fn` becomes a doubled `...lpc.lpc` path that
`file_exists()` correctly reports as missing, so `cmd_go()` prints
"The mists of creation are still active in that direction" and the
move silently fails -- indistinguishable from an actually-unbuilt
room. Reproduced live: moving `east` from the very first room
(`startroom.lpc`'s only non-wizard-gated exit, to
`d/Prime/Central/room/road0_0.lpc`, the Intersection) failed this way
immediately after registration; `south` from the same room happened to
work only because it points at `WIZHALL` (`/d/Ancients/rooms/wizrm`,
no `.lpc` suffix in the macro) and is wizard-gated besides, which is
exactly why this was invisible to the earlier onboarding pass (it
never actually walked a second room).

This is very likely a **port-introduced regression, not a pre-existing
1997 bug**: the archive's real extension was `.c`, and this project's
own `convert_lib.sh` does a blanket literal `".c"`->`".lpc"` string
rewrite as a normal part of conversion (per \S2 above, "9208 literal
`.c\"` references fixed"). The original line was almost certainly
`fn[<2..<1] != ".c"` -- a correct 2-character check against the
original 2-character extension -- and the automated rewrite updated
the string literal but had no way to know it also needed to update the
slice-length arithmetic next to it. This is the exact bug class
catalogued in AGENTS.md \S7.118 ("hardcoded 2-character-extension math
left over from the archive's original naming"), just manifesting as an
"always append a redundant extension" checking bug rather than that
section's "always corrupt a derived key" stripping bug -- worth adding
to that section's watch-list shape. (A cosmetically-identical but
functionally harmless sibling of this exact slice-vs-literal-length
mismatch was already documented pre-existing in this same lib's own
\S11, in `cmds/object/_update.lpc` -- that one predates conversion and
never bit because players conventionally omit the extension when
typing `update`.)

**Fix**: `fn[<2..<1]` -> `fn[<4..<1]` (the last 4 characters,
correctly matching the 4-character `.lpc` string). Verified live:
after `update /cmds/std/_go`, `east` from the Intersection correctly
loaded and entered `road0_0.lpc`, and the entire pit-fighter-guild
navigation route below (10 more moves) worked cleanly end to end.

### 2. Newbie-helper NPC `u/c/chronos/alucard.lpc` -- and, as a direct consequence, the room that clones him -- both failed to load at all

`Alucard` is the exact NPC `help newbie`/`help classes` point players
at for starter equipment and class-hall directions, cloned into
`d/Prime/Central/room/road0_0.lpc` ("the Intersection", one room east
of the start room) via `reset()`. His file has the classic \S5
"inherit after global variables" defect (`string *PUNC;` declared
before `inherit MONSTER;`), the exact same bug class as 4 other
individually-fixed instances documented in \S5 above. What's new here:
because `road0_0.lpc`'s own `create()`/`reset()` calls
`clone_object("/u/c/chronos/alucard.lpc")`, and this driver propagates
an inherited file's compile error up through the caller, **the room
itself failed to compile and load** (confirmed identical in
`lpcc_fail.log`) -- so this one `inherit`-ordering typo alone took out
both the newbie helper AND the entire Intersection room (compounding
with bug \S1 above, since bug \S1's "mists of creation" symptom was
the FIRST thing masking this one until \S1 was fixed and `east`
actually attempted to load the destination).

**Fix**: moved `inherit MONSTER;` above `string *PUNC;` (same pattern
as \S5). Verified live end to end: after `update`ing both the file and
the room, `Bramwell` walked east into the Intersection, `Alucard` was
present, `say help` triggered his `process_say()`/`help()` handler,
and he handed over the real starter kit (`boots`, `leaflet`, `bat`,
`armour` clones) exactly as the newbie doc promises.

### 3. Two of the five class halls Alucard advertises had the identical \S5 defect, blocking `join` entirely

`d/class/warrior/pit_fighter/rooms/pitfighterguild.lpc` and
`d/class/warrior/Sharpshooter/room/SS_guild.lpc` -- two independently
copy-pasted files sharing the same header comment ("Pit pit fighter's
guild ilz code ... Cyanide corrupted this room") -- both declare
`mapping skills = ([]); mapping min_levels = ([]); int *v_skills, ...`
before `inherit GUILD;`. Reproduced live: walking the pit-fighter-guild
route Alucard gives ("5 south, 2 east, 2 south, and 1 west" from the
Intersection) hit `*No program in object
'/d/class/warrior/pit_fighter/rooms/pitfighterguild'!` on the final
step. Per AGENTS.md \S6.4/this lib's own \S11 guidance (fix
shared-root-cause bugs found live, don't blanket-sweep the ~200
scattered non-preloaded instances), both were fixed individually since
they sit directly on the newbie class-acquisition path this pass is
meant to exercise -- the other three halls Alucard mentions (mages,
thieves, priests) do NOT have this defect (checked via `lpcc_fail.log`
before touching anything).

**Fix**: reordered `inherit GUILD;` above the global variable block in
both files (same pattern as \S5/\S2 above). Verified live: `Bramwell`
(strength 15, meets the pit fighter's `base_stat/strength >= 10` gate)
successfully `join`ed, title changed to "Cage Cleaner"/"Level 1 Pit
fighter", and received "A Pit Fighter's Scars" (the class marker
item). The Temple of Talos (priest hall, 2e/1s from the Intersection)
was also reached and correctly, gracefully rejected `join` for not
being chaotic evil -- confirming the rejection path itself works fine
and this is content gating, not a bug.

### 4. `d/class/rogue/obj/dummy.lpc` (this lib's own safe-sparring/backstab-testing dummy) had a broken array literal, AND a crash-on-clone bug hiding behind it

This file's own `long` description ("This is a dummy to test you
backstab out on ... type halt to stop your onslaught") makes clear
intent: a zero-risk training target (`execute_attack()` is hardcoded
to always return 0, so it can never actually hurt a player), matching
AGENTS.md \S10.7 point 3's "find the lib's own safe-sparring mechanism"
guidance. It failed to compile at all: `set("damage", ({ 0 )} );` has
`)` and `}` swapped (should be `({ 0 }) )`), cascading into further
spurious errors on every line after it in the same function. Fixed the
bracket swap -- but doing so exposed a SECOND, real bug underneath:
`adm/daemons/catalog_d.lpc`'s `get_level()` (which every wizard
`clone` invocation runs automatically, to register the new monster in
the summoning catalog) does
`counter = ((int *)wep->query("damage"))[1];` -- unconditionally
indexing element 1 of the `"damage"` array. Every other monster in
this codebase sets `"damage"` as a 2-element `({min, max})` array
(confirmed via `alucard.lpc`'s `({3, 30})` and the real combat-damage
code in `std/body/attack.lpc`, which reads both `damrange[0]` and
`damrange[1]`) -- but `dummy.lpc`'s array had only ONE element even
after the bracket fix, so cloning it live threw `*Array index out of
bounds.` (reproduced: `clone /d/class/rogue/obj/dummy` as admin,
confirmed via `/log/runtime`'s stack trace pointing at
`catalog_d.lpc:187` <- `cmd_clone` <- `cmd_hook`).

**Fix**: `({ 0 })` -> `({ 0, 0 })`, matching the universal 2-element
convention and the object's own intent (a target that deals zero
damage either way). Verified live: `clone /d/class/rogue/obj/dummy`
succeeded cleanly after the fix (correctly auto-cataloged, no error),
and a full live fight (`kill dummy`) confirmed the safe-sparring
guarantee end to end -- every one of the dummy's attacks reported
"does nothing to you" while its `receive_damage()` correctly echoed
back each hit's damage ("Dummy screeches: You just did N points of
bludgeoning damage"), with zero crashes and zero risk to the player
across dozens of combat rounds.

(Separately, `dummy.lpc`'s own `long` text tells players to "type halt
to stop your onslaught" -- `halt` is in fact a **wizard-only** command
(`cmds/wiz/_halt.lpc`; no player-facing equivalent exists,
`cmds/std`/`cmds/object` have no `_halt`/`_flee`/`_stop`). An ordinary
player typing `halt` gets a plain `What?`. This is pre-existing 1997
flavor-text content, not something the port touched, and fixing it
would mean either adding a new player command or rewriting the
dummy's documentation -- a content/behavior decision, not a
programming bug, so left alone and just noted here per the task's
scope boundary.)

### 5. Class-marker items ("A Pit Fighter's Scars") permanently duplicate across disconnect/reconnect cycles -- new AGENTS.md \S7.122

Found by accident while doing the required \S10.7 step-5
quit-then-relogin check: `Bramwell`'s `i` after a real quit-and-relogin
cycle showed **five** copies of "A Pit Fighter's Scars" (only one was
ever legitimately granted, via a single `join`). Root-caused and fixed
-- full writeup, including why the fix targets the reload side rather
than reordering the save/destroy calls, is in AGENTS.md \S7.122 (new
entry, since this exact `auto_load`/`compute_autoload_array`/
`destroy_autoload_obj`/`load_autoload_obj` mechanism is verbatim
shared TMI-2 lineage code per its own header credit to "Truilkan@TMI",
and is a plausible sibling-check candidate for any other TMI-2-based
lib in this corpus). One-line summary: `std/user.lpc`'s quit paths
save the character (baking any carried auto-load item into the normal
serialized inventory) before removing that item from inventory, and
`net_dead()` never removes it at all -- so a subsequent full restore
recreates the item twice (once from the leftover inventory data, once
from the separate `auto_load` re-clone list), with no dedup) on either
side. Fixed in `std/user/autoload.lpc`'s `load_autoload_obj()` by
skipping any `auto_load` entry whose `base_name()` already matches an
object already present in inventory. Verified live: a further clean
quit-and-relogin on the already-corrupted `Bramwell` character held
steady at 5 copies (did not grow to 6) after the fix landed --
confirms no further duplication, though the fix does not retroactively
clean up the pre-existing 5 (left as visible evidence on the test
character rather than hand-edited away).

### 6. Currency/economy check (per this pass's mandate to watch for the \S7.121 float-corruption shape)

Checked `std/shop.lpc`, `std/bank.lpc`, `std/coins.lpc`, `std/pub.lpc`,
`std/buy_only_shop.lpc`, `std/container.lpc`, and
`adm/daemons/gang_d.lpc` (every file referencing `credits`/`price`/
`cost`/`gold`) for the \S7.121 shape (a function doing real float
arithmetic but declared to return `int` with no `to_int()`). **Clean**
-- this lib's economy code is plain-integer throughout with no float
arithmetic anywhere in the money path; `std/shop.lpc`'s
`get_ob_value()` in particular already guards every branch
(`intp()`/`mapp()`/`pointerp()` checks) before returning. No instance
of this bug class found.

### 7. Verification performed

- Full continuous playthrough as `Bramwell` (male human, pit fighter):
  register -> `look`/`score`/`i` at the start room -> navigate to the
  Intersection (bug \S1) -> meet Alucard and receive starter equipment
  (bug \S2) -> navigate to the Temple of Talos (correctly, gracefully
  rejected -- content gating, not a bug) -> navigate to the Pit
  Fighter Class Hall (bug \S3) -> `join` (received class marker item)
  -> `score`/`i` confirming the class, title, and item -> live combat
  against the fixed training dummy (bug \S4), including a `score`
  mid-combat showing "is attacking Dummy" state -> `quit` (mid-combat,
  correctly dropped non-wielded unequipped items) -> `debug.log`/
  `log/runtime`/`log/log` grepped clean after every fix and after the
  quit -> reconnected after a real wall-clock gap, confirmed a genuine
  fresh restore (full news splash + "Last logon" banner, not a silent
  same-session reattach) with class/stats/credits all correctly
  persisted -- but also surfaced bug \S5 (item duplication) this way.
- Distinguished the two reconnect variants explicitly per \S10.7 point
  5's own warning: several intermediate reconnects during testing
  showed the bare `Reconnected.\n` single-line response (a live/
  interactive session reattach), while the post-quit reconnect showed
  the full news/banner sequence (a genuine `restore_object()`) --
  confirmed this distinction actually matters for this lib (only the
  latter path is where bug \S5 accumulates further duplicates).
- Shop/economy: code-reviewed only (bug \S6 above) -- did not reach a
  live shop transaction with real gold in this pass; stated explicitly
  as unverified-live per \S10.7 point 6, not silently presented as
  tested.
- Death/respawn: **not reached live** in this pass (budget went to the
  five bugs above instead) -- stated explicitly as unverified-live per
  \S10.7 point 6.
- Admin `update` used to hot-load every fix above without a full
  reboot; each fix's live effect was independently confirmed (a room
  becoming enterable, an NPC appearing and responding, a `join`
  succeeding, a `clone` no longer crashing, a duplicate count no
  longer growing) rather than just trusting a clean recompile.
- Test characters left as evidence: `Bramwell` (pit fighter, the main
  playthrough character, 5 duplicate scars pre-fix visible as
  evidence), plus several earlier fresh-name attempts
  (`Wrenmoor`/`Corvasel`/`Dorrick`/`Halvard`/`Perrin`) left in various
  partial-registration or early-exploration states as ordinary
  incidental test debris from iterating on the navigation script.
- No new fatal errors in `log/debug.log`/`log/runtime`/`log/log` from
  any of the above beyond the ones being actively diagnosed and fixed.
- Driver killed cleanly by exact PID after this pass; no automated
  reboot loop was set up, consistent with \S12's standing caution
  about this lib's genuine outbound I3 connection attempt at boot.

## WASM status audit (2026-09-01)

`playable`. Booted `~/src/fluffos/build-wasm/src` via
`scripts/wasm_client.js` -- clean boot, zero fixes needed; the
preloaded channel daemon's outbound I3 socket-connect attempt (\S12)
fails silently/gracefully under WASM's no-`sockets` build without
affecting anything else. Full session verified: real TMI-2 registration
flow (name, y/n confirm, password + confirm, email, real name, the
1/2/3/4/5/6/0 stat-optimization menu), landing in The YMAA (Decatur),
`look`/`score`/`quit` all correct.

## 深度功能测试（§10.7，2026-10-03）— TMI-2 sibling fixes

Found on `tmi2` (same TMI-2 1.4alpha code) and checked here on a throwaway
copy of the committed tree (`git archive` + fixes, fresh driver):

- **`eval` was dead on any fresh checkout.** `/open` does not exist in the
  tree (the archive never had it; `work/tmp` is tracked, `open` is not), so
  the admin `eval` command (`cmds/adm/_eval`, needs `path -add /cmds/adm`)
  failed with `*Wrong permissions for opening file /open/eval.<name>.lpc for
  append. "No such file or directory"`. Added `work/open/.gitkeep`; `eval`
  runs afterwards.
- **`suicide`: the "busy" flag was never released after an abort.**
  `confirm_suicide()` answered "Suicide attempt aborted." and set `busy = 1`,
  so after one `n` every player got "the suicide command is presently busy"
  until the daemon was reloaded; a player who vanished at a prompt wedged it
  the same way. `busy` now holds the player in the dialog and is cleared on
  abort; a holder that is no longer interactive does not block anyone.
  Reachable here by ordinary players (level 3+). Verified: prompt, `n`, prompt
  again; second player mid-dialog gives "busy" to the first; after the
  second disconnects the first can start the dialog again. (To reach the
  dialog the level-3 gate was bypassed in the throwaway copy only; the
  committed gate is untouched.)
- **A connection dropped at the "Press ENTER to continue" prompt raised an
  error in `net_dead()`** (`Bad argument 3 to EFUN message()`: the body has
  no environment yet; `base_name(environment(TO))` below it fails the same
  way), skipping the rest of the function. Guarded both uses with
  `if (environment())`. Verified: register, drop at the pager, relogin: no
  `log/runtime` entry, login works.

`die()` here has no ghost body (the death room handles the aftermath and the
body is not restored from its save file), so the coin duplication found in
`tmi2` does not apply, and `remove()` has no `seteuid(euid)` line, so the
`tmi2` failure of a `call_out`-driven first removal does not apply either.
Formatter not run (minimal edits).

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 11 line(s) in 6 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 here-document block(s) repaired (1 with the terminator glued to the last text line, 0 with it indented), so `End of file in text block` no longer hides the room or object behind them: `u/c/cattt/needswork/king.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-05）— 主控 author_file()

驱动的 mudlib_stats 包在主控载入时调用一次 `author_file(<主控文件>)`，要求返回字符串，否则每次启动都打印 `author_file() in the master file does not work, using root_uid as fallback` 一行，网页版每位访客的终端里都看得到。本库 `adm/obj/master.lpc` 的 `author_file()` 只为 `/u/<字母>/<名字>/` 下的文件返回作者，其余返回 0。而且驱动传入的路径是 `"/"` 加上配置里的 `/adm/obj/master`，即 `//adm/obj/master`，sane 模式的 `explode()` 会保留一个开头的 `""`。`praise` 和 `find -author` 直接调用 `master()->author_file()`，把 0 当作“没有作者”，所以没有把 0 改成字符串。现在先去掉空段（`explode(...) - ({ "" })`），`/adm` 下的文件返回 `ROOT_UID`（与同文件 `domain_file()` 的 `adm` 分支一致），这样也回答了开机探测；`/u` 分支加了长度检查（原来 `/u/<x>` 这样的短路径取 `path[2]` 会越界出错，而 author_file() 在每个对象载入时都会调用）（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比（主控和 preload 全程），只少了这一行。

## 深度功能测试（§10.7，2026-10-06）— 编译警告（机械部分）

`scripts/lpc_warnings.py mortremains --fix`：删 16 处 `#pragma save_binary` 之外，631 个 `nosave` 函数改 `protected`（102 个去掉修饰），删 1188 个未用局部变量，补 32 处 `varargs`、32 处缺返回值的 `return;`；`lpc_audit_removed_locals.py` 复核 1901 个，0 个需要处理。改动的 622 个 `.lpc` 在只含被跟踪文件的树里 HEAD 与新版各编一次，发现一处回退：`adm/AFD/object/prop_logic.kenny.lpc` 的修饰符分行写（`nomask` / `private` / `nosave` 各占一行），工具没看到上一行的 `private`，把 `nosave` 改成了 `protected`，成了编译不过的 `private protected`；手工改回 `private`，工具已修正（逐行向上看纯修饰符行）。启动警告 97 → 8，错误 0。实测 `fluffos` 登录、`look`（Immortal's Hall）、`score`、`i`、`who`、`quit` 正常。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 9 处比较、1 处去后缀（如 `obj/tools/paintbrush.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

## 深度功能测试（§10.7，2026-10-10）— 两个重复的全局变量（照 tmi2 修法）

重新整库扫描（分块扫描器）发现 2096 条 `Redeclaration of global variable`，分布在 1054 个文件里，根源只有两处，都在 TMI-2 基础类中，tmi2 已于 2026-10-03 修过（`4db43f60e6b`）：
- `std/living/spells.lpc` 的 `object target` 与 `std/body/attack.lpc` 的战斗目标 `target` 同名。法术目标只在 spells.lpc 内部使用，改名为 `spell_target`（与 tmi2 的文件逐字相同，玩家可见的文字不变）。
- `std/monster.lpc` 又声明了一次 `mapping alias`，它的 `create()` 本想清空身体（`std/body/alias.lpc`）的别名表，清空的却是自己的副本；怪物的 `add_alias`/`remove_alias` 操作的是一个 0。删掉重复声明。
`/d/` 下 300 个怪物文件及三个基础类在 HEAD 与工作树各载入一次：246 -> 246 通过，无回退；抽样 40 个文件的重复声明警告全部消失。

## 深度功能测试（§10.7，2026-10-10）— 编译警告整理（续）：返回类型、基础类

- `std/cmd_m.lpc` 的 `clean_up()` 声明为 `void`，而驱动按返回值决定是否再调用它（0 表示不再调用）；照 tmi2 改为 `int clean_up() { destruct(this_object()); return 0; }`，八个命令的 `int clean_up()` 因此与基类一致。`std/object/ob_logic.lpc` 的 `set()` 原型写成 `void`，定义（`std/object/prop.lpc`）返回 `int`，照 tmi2 改正。
- 60 个房间、物品的 `int reset()` 与基类 `void reset()` 不符（驱动不看 `reset()` 的返回值），改为 `void`（`scripts/lpc_fix_return_types.py`）；`kyton.lpc` 的 `heart_beat()`、三件兵器的 `unwield()`（`return ::unwield(...)` 改为调用后返回）、两个 `return ::reset();` 同样处理。
- `cmds/object/_load.lpc`：原型 `int help();` 与返回字符串的定义不符；改正原型后暴露出 `cmd_load()` 里的 `return help();`——不带参数的 `load` 把帮助文字当返回值交给命令分派器，屏幕上什么也不显示。改为 `write(help()); return 1;`。
- `lpc_twin_port.py` 从 tmi2 移植 4 个与之逐字相同的文件（`prune_logdir`、`_debugmalloc`、`_diff`、`_fref` 里只在 `#if` 分支里用的局部变量移进分支）；`u/c/chronos/objmaker/toy.lpc` 多余的 `inherit OBJECT;` 删去。
改动的文件及继承 `cmd_m`/`ob_logic` 的 119 个物件 HEAD 与工作树各载入一次：112 -> 113 通过，无回退，这批文件的警告 92 -> 12。剩下的主要是 `logind.lpc`、`user.lpc`（及 `adm/AFD/` 下的旧副本）里只在 `#if` 分支用到的局部变量，需逐个移进分支。
- 2026-10-10（续）：只在不启用的 `#if` 分支里用到的局部变量移进分支：`adm/daemons/logind.lpc`（`NO_REMOTE_LOGINS` 的 `a1..a4`/`local_host`/`pattern`、`NO_SHUTDOWN_LOGIN` 的 `sd_time`，与 tmi2 相同）、`std/user.lpc` 及 `std/attic`、`adm/AFD` 下 7 份旧副本的 `before`/`after`（整段放在函数开头的 `#ifdef PROFILING` 里——tmi2 当初把两个声明分开放进第一个 `if` 里，启用 `PROFILING` 时后面的用法会找不到变量，tmi2 一并改正）、`std/shop.lpc` 的 `tmp`（`#ifndef ONE_SHELF`）、`cmds/std/_channels.lpc` 的建频道变量（`#ifdef NO_NEW_CHANNELS ... #else`）、`learn.lpc` 的调试串 `foo`。9 份 `user.lpc` 的原型 `protected int create_ghost();` 改为与 `std/body.lpc` 一致的 `object`；`adm/AFD/USER.lpc` 两参数的 `move_object(this_object(), ob)` 写成 `move_object(ob)`（逗号表达式本来就是这个效果）。改动的 12 个文件 HEAD 与工作树载入 6 -> 6，无回退，警告 38 -> 0。`d/class/rogue/Assasins/obj/dagger.lpc` 在一个函数里面定义了另一个函数，本来就编译不过，未动。
- 2026-10-10（续）：8 份 `user.lpc` 的 `PROFILING` 代码里 `rsuage()` 是 `rusage()` 的笔误，改正；`std/user.lpc` 开、关 `PROFILING` 都能编译。

## 深度功能测试（§10.7，2026-10-11）：“无副作用表达式”警告复查

- `adm/AFD/lock.lpc`（及 `attic/`、`old/` 两份副本）：`if (str == "none"); {` 多了分号，`pick_lock()` 无论参数都会执行。去掉分号。
- `adm/daemons/ref_d.lpc`：`(: $(tmp1), $(tmp2) :)` 是逗号表达式，只返回函数名字符串而不是 `tmp1->tmp2` 的函数指针；改为 `(: call_other, $(tmp1), $(tmp2) :)`。
- `d/Ocean/Main/mon/turtle.lpc`、`turt.lpc`：唯一一句闲聊写在 `set("chat_output", ({` 之前，数组是空的；挪进数组。
- `d/Prime/Park/room/path9.lpc`：`set("listen"); "You hear birds…",` 把描述丢了；改为 `set("listen", "…")`。
- `cmds/wiz/_resist.lpc` 是作者没写完的命令，按原样保留。7 个对象载入无回退。

## Compile warnings (2026-10-13)

`scripts/toolkit_fix.sh` round plus hand fixes; no warnings left in compiling files. The 20 changed objects load the same at HEAD and in the tree (HEAD PASS 16, tree PASS 16, regress 0).

- `std/monster.lpc` prototyped `create_ghost()` as `int`; the definition it inherits from `std/body.lpc` returns the ghost `object`. Prototype fixed.
- `std/board/bboard.lpc` overrode the object's `int clean_up(int inherited)` with `void clean_up()`; it is now `int clean_up(int inherited) { return 0; }`, which keeps the board's choice (0: never clean up).
- `adm/daemons/flock.lpc` defined `PRIVATE` as `nosave` and used it on two functions; it is now `protected`.
- `reset()` as `void` in `adm/AFD/Dark/Prime/rooms/field1.lpc` and `d/Planar/Baator/phlegethos/out01.lpc` (the latter by the toolkit, its `return 1;` became `return;`); an empty `if (!str) { }` stub removed from `cmds/wiz/_resist.lpc`; `u/d/darkg/private/pornomag.lpc` names the `clean_up()` the driver already used; the shops' `tmp` local moved where it is read.
- 19 headers and files redefine a global macro with a local meaning (the AFD domains' `ARMOR(x)` and `GUILD`, `NO_NEW_CHANNELS`, `TP`, `POSS`, `FIND`, `STD_HELP`, `__tmi__`, `OB_RESOLVER`): each now has `#undef` first. The local value was already the one in effect.

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 6 sites in 4 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value). Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).

## Inherit order (2026-10-14)

220 files never compiled with `Illegal to inherit after defining global variables`. FluffOS takes every `inherit` before the first global; the MudOS this lib ran on did not care. Two shapes: a global (`int found;`) above `inherit ROOM;` (the AFD Dark domain rooms, `/d/Arctic/Sebastian` monsters, `_shout`, `_who2`, `obj/net/www`), and `#include <m_spells.h>` above the `inherit` in every mage and priest spell and spell object (`/d/class/wizard`, `/d/class/priest`, `/d/Ocean/Main/spells`).

- `scripts/lpc_fix_inherit_order.py` moved each offending line below the last `inherit`, then a `toolkit_fix.sh` round cleared the warnings the newly loading files exposed (32 nosave functions, 27 bare returns, 103 unused locals, 2 varargs).
- `include/m_spells.h` declared its nine school tables (`ABJURATION` … `UNIVERSAL`) as global mappings. `std/spell.lpc` includes it too, so every spell redeclared all nine. They are now `#define` mapping literals; the only reader, `d/class/wizard/std/daemons/learn.old`, still works.
- `light`, `dark`: `check_magic_resist(TP, …)` passed the caster object where the caster level goes; now 0, which makes the function use the caster's level. `bladebarrier_ob` passes `master->query_level()` instead of `master`.
- `d/Planar/Astral/monsters/githyanki.lpc`: `return 1;` in a `void special_attack()` became `return;`. `pool.lpc` and `sewer.lpc` (cyberparty): `int reset()` → `void reset()` (as in `std/room.lpc`). `vocalize_ob` dropped a `DEBUG` macro identical to the one in `debug.h`.
- 248 objects checked HEAD vs tree in fresh drivers: 190 newly loading, 0 regressions. Still failing, left alone: content missing from the archive (`SK_BSD`, `/d/Outer/Sigil`, `monster.h`), and AFD attic copies of old `monster.lpc` and rooms calling `add_exit`/`set_value`, which this lib's `std/` no longer has.

- 2026-10-14: 32 files did not compile with `Type of returned value doesn't match function return type ( int vs void )`: a function declared `void` (or with no type) returns a value, which the old driver passed to the caller. Functions whose value a caller reads (add_action handlers, commands, helpers) now carry the type they return: `Prompt()`, `advance_level()`, `buy_func()`, `death()`, `die()`, `display_tag()`, `get_language2()`, `get_signature_item2()`, `hit_function()`, `populate()`, `receive_object()`, `scan_room()` …. In driver applies whose value is ignored (`init`, `reset`, `heart_beat`, `create`) the return is now bare (`{ ::init(); return; }` keeps a call). HEAD vs tree in fresh drivers: 32 objects, 23 newly loading, 0 regressions (`scripts/lpc_fix_void_return.py`, KB 04 §6.3).

- 2026-10-14 (follow-up): functions retyped `int` above that still had a bare `return;` now `return 0;` (same value); `die()` overrides that the void-return fix had made `int` are `void` again, as in `std/body/attack.lpc`. `cmds/object/_qc.lpc`: `default : "[!] ILLEGAL BONUS VALUE!";` dropped the message; it now assigns `msg`.

- 2026-10-14: 2 file(s) used `array` on its own as a type (`array names;`), which this driver reads as a plain name (`Illegal lvalue`); now `mixed *`, every declarator starred (`scripts/lpc_fix_array_type.py`) (KB 04 §6.1, §6.3). HEAD vs tree in fresh drivers: 2 objects, 1 newly loading, 0 regressions.

## Removed predefine `SAVE_EXTENSION` (2026-10-18, KB 04 6.11)

Older MudOS predefined `SAVE_EXTENSION` (`".o"`) in every LPC object; the FluffOS ChangeLog (COMPAT_BUSTER) removed it in favour of `__SAVE_EXTENSION__`. This lib never `#define`s it, so each file that names it was `Undefined variable 'SAVE_EXTENSION'` and the object never loaded. Now `__SAVE_EXTENSION__` (`scripts/lpc_fix_predefined_macro.py`): `adm/AFD/attic/save.lpc`, `adm/AFD/board/archive.lpc`, `adm/AFD/save.lpc`, `adm/daemons/network/netmail.lpc`, `adm/daemons/virtual/o_server.lpc`, `cmds/adm/_netmail.lpc`, `obj/shells/shsh.lpc`. Loaded one by one with `lpcc` after the change: 6 pass, 1 still stop on another error (`adm/daemons/network/netmail`: syntax error, unexpected L_BASIC_TYPE, expecting L_ASSIGN or ';' or '(' or ',').

## Room `reset()` raised on a missing monster file (2026-10-18)

`std/room.lpc` did `living(ob)` and `ob->move()` on the result of `new()` of a monster file the archive lacks: `Bad argument 1 to living()`, the room never loaded (24 rooms in the sample). Both lookups now `continue` on 0.

## Base classes the lib did not ship, restored from sibling libs (2026-10-18, KB 04 6.15)

These base classes are not in the lib, so every object that inherits them (rooms, NPCs, items) failed to load (`inherit XXX;` with no macro, or `inherit "/std/...";` with no file). A sibling lib carries the file and shares many files byte for byte with this one, so the file is copied as it stands: `/d/Conf/voting_room` <- tmi2, 1 object(s) inherit it, sample 1/1 load. Each base was loaded alone and a sample of its users after it; a base that did not load, or none of whose users did, was taken back (`scripts/lpc_restore_bases.py`).

## Hand pass after the repair round (2026-10-19, KB 04 6.10)

- `std/attic/monster.lpc` (retired; nothing inherits it): the prototype `protected int create_ghost();` named a function the file never defines and clashed with `std/body.lpc`'s `object create_ghost()` (`does not match current function in return type`): removed. `mapping alias;` redeclared the body's `alias`, and `create()` only writes `([ ])` into it: the declaration is removed so the body's variable is the one that gets set (the same line sat in esI's `std/npc.lpc`, KB 04).
- `u/n/nsd/fair/room/mirrors10.lpc`, `moonwalk.lpc`, `u/t/tyran/spider/rooms/spcave20.lpc`: `int reset() { ...; return ::reset(); }` over the room base's `void reset()`: now `void reset()` with `::reset();`.
- `u/z/zur/priv/AC1.0/`: `base.lpc` inherits `make_room.lpc` and then includes `ac.h` again for its macros, so `ac.h`'s `nosave string fname; nosave string file;` were declared twice (`Redeclaration of global variable`). `base.lpc` defines `AC_INHERITED` before the include and `ac.h` skips the two declarations then (the pattern of xiyouji's `ground.h`).

The seven objects were loaded at HEAD and in the tree: no regression.

## Punctuation the conversion lost, put back (2026-10-19, KB 03 4.6)

3 file(s) lost a semicolon, comma, quote or the closing `}` at the end of the file and did not load. The file stopped one or two `}` short (its last byte or two went missing); appended: `/d/class/rogue/bandit/cmds/_pick.lpc`, `/u/i/islair/ddagger.lpc`, `/u/m/moltar/volcano/monsters/caverat.lpc`. Loaded at HEAD and in the tree: all 3 were failing before, none regressed (`scripts/lpc_restore_from_twin.py`, `lpc_fix_eaten_quote.py --comma`, `lpc_fix_eof_braces.py`).

## Unused locals in objects that load since their punctuation came back (2026-10-19, KB 04 6.10)

Objects that did not compile until the lost punctuation was put back still carried unused-local warnings: 2 file(s): `/d/class/rogue/bandit/cmds/_pick.lpc`, `/u/m/moltar/volcano/monsters/caverat.lpc`. The unused declarations are deleted; loaded at HEAD and in the tree, still loading, no warnings.

## Old-driver type slack: missing arguments, untyped parameters, array initializers, `class` variables (2026-10-19, KB 04 6.19, 6.20)

MudOS filled the missing arguments of a call with 0, took an untyped parameter as `mixed`, never compared a declared type with its initializer and let a variable be named `class`; this driver refuses all of it at compile time and the whole object fails. 11 file(s) fixed: `/adm/AFD/attic/body.lpc`, `/adm/AFD/attic/connection.lpc`, `/adm/AFD/attic/smartmonster.lpc`, `/adm/AFD/body.lpc`, `/adm/AFD/connection.lpc`, `/adm/AFD/old/body.lpc`, `/adm/AFD/old/connection.lpc`, `/adm/AFD/old/smartmonster.lpc` ... (11 in all) (the repair rounds of `scripts/lpc_round_files.py`: zeros written out at the call, `mixed` for untyped parameters, `string X = ({...})` given its star, void functions returning values, and `class` variables renamed `pick_class`). Loaded at HEAD and in the tree, per file: 9 of them failed before and load now, none regressed.

## `x == "a" || "b"`：后面的字符串常量永远为真（2026-10-19，KB 06 §7.281）

`if (arg == "yuyou" || "yu you")` 里的 `"yu you"` 是非空字符串，永远为真，整个条件对任何 `arg` 都成立；作者要的是每个字符串都和变量比较。在每个字符串前补上变量和运算符（`scripts/lpc_fix_literal_or.py`；`forrest2.lpc` 是 `dir == "north" && "south"`，手工改成 `(dir == "north" || dir == "south") && ...`）：`/adm/AFD/Dark/Circus/rooms/c_3.lpc`（2 处）、`/adm/AFD/Dark/Keldros/rithik/obj/ledge.lpc`（1 处）。

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). Changed: `/adm/AFD/Dark/Circus/mon/ugoat.lpc` (1), `/adm/AFD/Dark/Circus/rooms/c2.lpc` (1).

## A `string` that holds a number (2026-10-20, KB 04 6.22)

`u/j/jyd/tool.lpc`: `string tmp` holds an index (`tmp >= sizeof(u) || tmp < 0`): `mixed tmp` (`scripts/lpc_fix_cast_cmp.py`). A wizard tool; it still fails on the errors behind it (an `object` variable that holds an array, `assign()` and `disp()` defined nowhere).

## Every `call_out_info()` entry has three elements (2026-10-20, KB 06 7.287)

The driver answers `({ object, function, delay })` without the call_out's arguments, so code that reads the fourth element `info[i][3]` (the `callouts` command, `calloutd`, the `cod` tool) died with `Array index out of bounds` on the first line of the list. Now `(sizeof(info[i]) > 3 ? info[i][3] : 0)` (`scripts/lpc_fix_callout_info.py`). Changed: `/cmds/xtra/_callouts.lpc` (1), `/obj/tools/aclock.lpc` (1), `/obj/tools/cod.lpc` (3).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 2 terms). Changed: `/adm/AFD/Dark/Keldros/rithik/rooms/fields.lpc` (1), `/adm/AFD/Dark/Prime/rooms/field.lpc` (1).

## `socket` / `dumpsocket` commands: `dump_socket_status()` is not in this driver (2026-10-20, KB 06 7.291)

These wizard commands do `write(dump_socket_status());`, a MudOS efun FluffOS lacks, so they did not compile. The simulated efun file now defines `dump_socket_status()`: the same table from `socket_status()` (a build without the sockets package, the WASM one, gets the header only; `scripts/lpc_add_sefun.py dump_socket_status`).

## `tail` command: `tail(file)` is not in this driver (2026-10-20, KB 06 7.291)

`cmds/*/tail.lpc` calls the MudOS `tail()` efun, which FluffOS lacks, so the command did not compile. The simulated efun file now defines `tail(file)` (the compatible version of the Discworld family: the last 20 lines or so from a full line, 1 when the file exists; `scripts/lpc_add_sefun.py tail`).

## 深度功能测试（§10.7，2026-10-20）— TMI-2 的 show / boardcheck

`mortremains` 带着 TMI-2 的 `cmds/wiz/_show.lpc` 和 `cmds/xtra/_boardcheck.lpc`，与 tmi2 逐字节相同，缺的东西也相同（没有 `dns_master`，`boardcheck` 的 25 块留言板一块都不在）；改法同 tmi2（KB 06 §7.293、§7.299）。`cmds/std/attic/_party.lpc` 是备份目录里的 `party`，不是指令，没动（它的 `help()` 与 tmi2 的同样有问题，KB 06 §7.292）。

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/adm/obj/simul_efun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 1 个存档共 1 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。改动：`/data/adm/daemons/doc_d/Root.o`（1 处）（共 1 个存档）。

## `std/body/attack.lpc` 的 `die()`：“坏死亡调用”的日志读了还没赋值的 `killer`（2026-10-21，KB 06 §7.348）

`hit_points >= 0` 时 `die()` 被误调用，日志要写 "bad death call by ..." 和 `file_name(killer)`，但 `killer` 要到几行之后才赋值（`last_attacker` 或 `previous_object()`）。这一处改成 `file_name(previous_object())`（调用者就是“坏调用”的来源），后面真正的死亡记录不动。改动：`/std/body/attack.lpc`。

## `add_action()` registrations of functions nobody defines, second round: objects behind a macro path or that the static scan cannot settle (2026-10-21, KB 06 §7.349)

The first round's static scan could not read objects that inherit through a macro path (a `#define ROOM STD_DIR "room/room"` whose body starts with another macro) or an inherit it could not resolve, and skipped them as `UNSURE`; the second round fixed the resolver, rescanned, and asked `function_exists()` of those objects in a running driver. An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 7 registrations in 5 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/adm/obj/adm_staff.lpc` (`immunestaff`), `/adm/obj/summon_ob.lpc` (`rename`), `/d/Ocean/Main/room/beach.lpc` (`swim`), `/d/attic/Prime/Dagaard/dilligaf/obj/bone.lpc` (`extinguish`, `light_fatty`), `/d/attic/Prime/Dagaard/dilligaf/obj/bone2.lpc` (`extinguish`, `light_fatty`). Most frequent: `extinguish` x2, `light_fatty` x2, `immunestaff` x1, `rename` x1, `swim` x1. 

## Combat probe with the seeded administrator (2026-10-22): clean

`scripts/play_combat_probe.py mortremains --account ... --clone ...`: the administrator cloned `/d/Prime/Magehouse/monsters/mole12`, `/d/Prime/Sewers/generic/monsters/zombie`, `/d/Prime/Cyanide/monsters/slime`, `/d/attic/Outer/Sigil/monsters/ambar`, `/d/attic/Prime/Tormeid/mon/queen`, `/d/Ocean/Main/mon/siren` into its room and attacked each for 20 s (1 fights read): no driver line and no error text on the screen. The first fight (`zombie`, 53 rounds) ended with the administrator in the death room; the other five files cloned there without a driver line and no further fight started. (KB 08 §10.16)

## A macro parameter inside a string literal: `MON(queen)` named a file called `x` (2026-10-22, KB 06 §7.352)

The area headers of Mortal Remains (`/d/attic/Prime/Tormeid/defs.h`, `/d/Prime/Norva`, `Petzoo`, `Cyanide`, `/d/Ancients/ancients.h`, `/d/attic/Outer/Sigil`, 14 headers under `/adm/AFD/`, `/std/buy_only_shop.lpc`, `/include/m_spells.h` and `p_spells.h`) define their path macros the way a traditional K&R preprocessor reads them: `#define MON(x) BASE + "mon/" + "x"`. The old MudOS replaced the parameter inside the string; FluffOS follows ANSI C and does not, so `MON(queen)` expanded to `.../mon/x`: every room exit, monster, weapon and shop item named through these macros pointed at a file called `x`. `scripts/lpc_fix_macro_strparam.py` rewrites them with the ANSI stringize operator (`"x"` -> `#x`, `"/d/Ancients/rooms/x"` -> `"/d/Ancients/rooms/" #x`): 79 macros in 24 files. Over the 836 rooms of the six areas, HEAD vs tree: rooms that load 750 -> 829, exits that name an existing file 543 of 1,638 -> 1,765 of 1,788 (the 23 left are rooms the archive lacks). Message-only macros (`assert`) were left.

## `new(MISSING)->move()` / `carry_object(MACRO(..))->wear()` chains guarded (2026-10-22, KB 06 §7.73 addendum)

A statement `new(PATH)->move(...);` / `carry_object(ARMOR_D("x"))->wear();` whose path names no file of this archive: `new()` answers 0 and `->move()` on it raises `Bad argument 1 to EFUN call_other()`. In `create()` the object never loads, in `reset()` every spawn below the first missing one is skipped on every reset. 6 statement(s) in 6 file(s) (`clone_object`) are now `{ object new_ob = new(PATH); if (new_ob) new_ob->move(...); }` (`scripts/lpc_guard_carry_object.py --new`: the path is resolved with the macros the file itself sees, an ambiguous macro or a virtual-object path is left). Load check of the 6 changed files, HEAD vs tree: 0 load at HEAD, 1 load now (1 newly loading, 0 regress).

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 2 subdirectories of `log/`: `log/adm/harass` (`cmds/std/_harass.lpc`), `log/harass` (`adm/AFD/body.lpc`). Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. This lib's `log_file()` is `write_file(LOG_DIR + file, text)` and raises the same error for a missing directory (measured). `log/adm/harass`, `log/harass` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## 深度功能测试（2026-10-27，§7.209 负下标区间残渣）

`[0..-N]` / `[1..-1]` 等改为 `[0..<N]` / `[1..<1]`。
## 深度功能测试（2026-11-03，priest learnspell 薄别名 §6.15）

公会房继承 `/d/class/priest/std/learnspell`，本体在 `…/daemons/learnspell`。薄别名。证明：路径 HEAD FAIL → 树 PASS。



## 深度功能测试（2026-11-09，AFD 路径薄别名 §6.15）

若干对象继承 `/std/raise_stats`、`/std/living/{healing,alignment}`、`/d/Conf/conf_room`，本体在 `/adm/AFD/…` 与 `/d/attic/Conf/conf_room`。薄别名。`/d/Dark/Prime/obj/monolith` 本体仍有类型错误，暂不别名。证明：四别名 listcheck HEAD FAIL → 树 PASS。


## 深度功能测试（2026-11-09，AFD living 碎片薄别名 §6.15）

`adm/AFD/living` 继承缺失的 `/std/living/{experience,magic,kill_reward}`；本体在 `/adm/AFD/living/…`。薄别名。证明：三别名 HEAD FAIL → 树 PASS；`living.lpc` 仍有其他缺失基类。

## 深度功能测试（2026-11-10，AFD armor_class 薄别名 §6.15）

`adm/AFD/living` 继承缺失的 `/std/living/armor_class`；本体在 `/adm/AFD/living/armor_class`。薄别名。证明：listcheck 3 对象 HEAD 1 PASS / 2 FAIL → 树 3 PASS（别名与 `living.lpc` 新载入）。

## 深度功能测试（2026-11-10，chronos_doll / factionhall 薄别名 §6.15）

`/d/attic/Outer/Sigil/toys/chronos_doll` 继承缺失的 `/u/c/chronos/toys/chronos_doll`，本体是同目录 `doll`；`foundry1` 继承 `/u/i/ilzarion/factionhall`，本体在 attic `factionhall`。薄别名。`factionhall2` / `clapper` / `watch` 仍无同库本体，暂留。证明：listcheck 6 对象 HEAD 2 PASS / 4 FAIL → 树 6 PASS。
## NTFS 路径规范化（2026-11-14，#30）

新闻文件改用 `_` 分隔（同步改 `adm/daemons/news.lpc` 与 `cmds/adm/_setnews.lpc`）；`obj/tools/con.lpc`、`u/z/zur/std/con.lpc`、`u/b/blood/newbie/maze\` 及大小写重名文件/目录（`USER_old.lpc`/`_More_old.lpc`/`Area_old`）统一规范化。`lpcc_eval` 实测 4 条历史新闻全数解析，重启动 PASS。

## 深度功能测试（§10.7，2026-11-15，重测）

pristine + build-debug（归档端口 `40231`，测试端口 `49231`）。`scripts/play_login.py` 完成注册与基础游戏内命令验证（`rc=0`、`out_errs=0`、`log_hits=[]`），无未捕获 runtime error 或新增可修警告。本轮无新编程缺陷。
## 修复 `/adm/Fooland/cave.lpc` `set ("light", 1") ;` 多余后缀引号导致的整室编译崩溃（2026-11-20，KB 06 §7.408）

- `/adm/Fooland/cave.lpc` 第 11 行 `set ("light", 1") ;` 多出后缀双引号，导致下文 `@BiteMe` 及全部房间字符串奇偶反转并在文件尾触发 `End of file in string`，整室无法加载。
- 删除 `1` 后的多余双引号改为 `set ("light", 1) ;`（保留原 LF 格式）。
- 验证：`lpcc_eval.py`（`--at /adm/Fooland/zzeval.lpc`）由 `--head` `End of file in string` 编译失败转为通过（`light=1 short="Bazz's cave" eq=1`）；`lpc_format_changed.py --apply` 零重排；`scripts/lint.py`（`unquoted-set-string` 规则扩展覆盖整型后缀引号，共 `79` 条规则）全库与 `--fast` 零错误零告警；`play_boot.sh`+`play_stop.sh` 启停正常且无残留驱动。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/d/attic/Prime/Dagaard/dilligaf/monster/lordsoth.lpc`（共 `1` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-12-14 深度测试、移动 `_go`/主机名 `_hostname` 修复与告警清零（Wave 2）

- 巡检基线：`play_survey --relogin` `in/0err`；`sweep`/`walk` 在全部方向移动（`/cmds/std/_go.lpc:107` 将 `mapping tmp` 传入 `replace_string` 编译失败）与 `hostname`（`/cmds/std/_hostname.lpc:16` 未连接 I3 时对 `0` 调用 `keys()` 崩溃）触发实机报错；`lpc_warnings` 在 `7,087` 份可编译文件中检出 `10` 条多重继承冲突告警（`adm/AFD/{,attic/,old/}living.lpc`）。
- 修复：
  - `cmds/std/_go.lpc:33,106` 将 `tmp` 改声明为 `mixed tmp;` 并以 `stringp(tmp)` 保护 `replace_string()`。
  - `cmds/std/_hostname.lpc:14-27` 对 `I3_DAEMON->query_mudlist()` 补充 `mapp(list)` 与 `idx != -1` 守卫，不可用时回退 `"localhost"`。
  - 在 `adm/AFD/{living,attic/living,old/living}.lpc` 显式转发 `alignment::query_align`/`query_alignment`/`set_alignment` 及 `magic::cast_spell`，保持与 FluffOS 默认选取一致并消除歧义告警。
- 复测：`play_walk` 由卡死起始室转为干净漫游 `14` 间房 / `42` 步（`0` 发现）；登录实测 `go me`/`east`/`west`/`hostname`/`hostname me` 全部正常且控制台 `0` 报错；`lpc_warnings` 确认全馆可编译文件达 `0` 真实编译告警。
