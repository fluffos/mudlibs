# ds-hakkard ("Hakkard World") -- porting notes

Source: `git clone https://github.com/hakkard-dev-team/ds-hakkard`
(commit `06cb87d3cf026ec393cb40969ab14e2426df7f7b`, cloned 2026-08-26).
A prior research pass already confirmed this is genuinely distinct
content, not a duplicate of any lib already in this collection, so this
session went straight to a full onboarding pipeline. Repo top level:
`README.txt`, `UNIX_INSTRUCTIONS.txt`/`WINDOWS_INSTRUCTIONS.txt`,
`License.txt`, `bin/` (driver-config scaffolding, ignored -- this
project uses its own driver), `extra/` (build scaffolding, ignored),
`lib/` (the real mudlib root). Slug `dshakkard`, number 185, port
40230.

## 1. The real finding: this is a ds386-based GAME, not a distinct Dead Souls release -- and its engine layer was never committed to git

The task brief (based on domain-name overlap with `dsII`) suggested
checking `dsII`/`dsIII`'s fix catalog first. That produced a more
specific and more important finding: **this repo's engine is
`ds386`/`deadsouls_fluffos` (Dead Souls 3.8.6), not `dsII`**, and the
repo **never once committed its `secure/` directory, or its top-level
`log`/`save` directories, to git history at all**.

- `README.txt`'s banner ("The Dead Souls 2 Mud Library / Released
  December 2005... This document last updated: 28 Jan 2008") is the
  exact same stale placeholder text `dsIII`'s NOTES.md already flagged
  as predating that archive's real content -- not evidence this is
  actually a 2006 "Dead Souls II" release.
- **Domain roster is the real signal**: `lib/domains/` has `campus`,
  `cave`, `default`, `examples`, `learning`, `Praxis`, `town`, `Ylsrim`
  -- exactly `ds386`'s 9 domains minus `amigara` -- plus three genuinely
  bespoke domains, `lennar`, `lennarmanor`, `northernwastes` (a custom
  fantasy setting: manor rooms, NPCs, a shared `virtual/` room-server
  trio). `dsII` only ever had 4 domains (`campus`, `default`, `town`,
  `Ylsrim`) and never had `cave`/`examples`/`Praxis`/`learning` at all
  -- those are exclusively `ds386`-generation content.
- **Directory-layout match**: `lib/`'s own top-level dirs (`cfg cmds
  daemon doc domains estates ftp include lib log news obj open powers
  realms save shadows std tmp verbs www`, plus a gitignored `secure`)
  are the exact same set as `ds386`'s raw archive at the same level.
- **Byte-level match on shared files**: `lib/daemon/command.c` (the
  command-dispatch table) is byte-identical to `ds386`'s raw
  `daemon/command.c` except for the exact two bugs `ds386`'s own port
  already found and fixed there (`static`->`nosave`, and the
  `file[0..<3]` slice-arithmetic bug). `lib/include/*.h` (32 files) is
  an exact filename-set match to `ds386`'s own top-level `include/`.
- **The `secure/` gap**: `.gitignore` contains exactly `lib/secure`,
  `lib/save`, `lib/log`, `fluffos-2.23-ds03/`, `*.bak`. `git log --all
  --oneline -- lib/secure` returns **zero commits, ever** -- this
  directory (containing `secure/daemon/master.lpc`, the whole
  `PACKAGE_UIDS` master-apply layer, `secure/sefun/sefun.lpc`, the
  admin-installer, etc.) is not recoverable from this public repo by
  any means (no tag, no branch, no reflog-adjacent commit touches it).
  Likewise the top-level `log`/`save` runtime directories were never
  committed.

This is best understood as: the `hakkard-dev-team` built their game's
custom domains and top-level content on top of a private/shared copy of
the stock Dead Souls 3.8.6 engine, and only ever published the
game-specific layer to this public repo -- the engine's `secure/`
scaffolding (and the empty runtime `log`/`save` dirs) were deliberately
or incidentally excluded via `.gitignore` and never appear anywhere in
this repository's history.

### 1.1 Filling the gap: sourcing `secure/` from `ds386`, verified file-by-file

Since `ds386` (already onboarded in this collection, already fully
driver-compat-fixed) is confirmed byte-identical to this repo wherever
they overlap, its raw `secure/` tree is the correct substitute --
supplying the SAME engine version this game was actually built against,
not inventing new content. Before trusting this, every `/secure/*` path
literally referenced anywhere in ds-hakkard's own non-secure code was
checked for existence in `ds386`'s `secure/`: of 34 distinct references,
only 4 didn't resolve, and all 4 are benign:

- `/secure/lib/net/ftp.c` -- only appears in `doc/old/CHANGES`
  (historical prose), not real code.
- `/secure/obj/roommaker` -- the one real reference
  (`domains/town/obj/chest.c:18`) is commented out.
- `/secure/obj/txt/spam.txt` -- read via `unguarded((: read_file(...)
  :))`, which returns `0` gracefully on a missing file; a genuine but
  harmless pre-existing content gap (this text file was never shipped
  in either archive), left undone.
- `/secure/save/users/d/descartes` -- only appears in doc-comment prose
  (`Example: SetMenuItems(...)`), not real code.

`raw/ds-hakkard/secure` was built as `ds386`'s raw
`secure/` copied in wholesale, then run through this project's own
`convert_lib.sh` alongside the rest of the tree so the whole `work/`
copy gets one consistent encoding/rename/`static`->`nosave` pass. The
resulting `work/secure` was then wholesale-replaced with `ds386`'s own
**already driver-compat-fixed** `work/secure` (confirmed byte-identical
raw source first via `diff -rq`), reusing that entire fix catalog for
free rather than re-deriving it:

- Missing `get_root_uid()`/`get_bb_uid()`/`creator_file()` master
  applies, `log_error()`-during-compile recursion guard (also found a
  second, ds-hakkard-specific instance of this same pattern class via
  `secure/sefun/timestamp.lpc`'s `TIME_D` call, already fixed in the
  synced copy),
- the stale `runtime_config.h` slot-numbering fix,
- `OLD_ED` vs. split editor API (`lib/editor.lpc`+
  `secure/cmds/creators/lsed.lpc` full rewrites),
- `__DIR__`/`__FLUFFOS__` macro collisions (`sconv.lpc`),
- `LIB_REMOTE` path fix,
- `SetLong`/`SetExternalDesc`/`SetInternalDesc` widened to
  `mixed`/`mixed *`,
- `daemon/books.lpc`'s mapping-vs-array mismatch,
- `domains/Praxis/supply2.lpc`'s `set_pre_exit_functions()` comment-out
  (ds-hakkard's own copy of this file differs from `ds386`'s only in
  `shop_long()`'s indentation -- the buggy call itself is untouched, so
  the identical fix/comment was applied here too).

**Two runtime-state directories under `secure/` needed care**: `ds386`'s
own `work/secure/{save,log,tmp}` are NOT pristine -- they carry `ds386`'s
own accumulated test-boot output (a populated Intermud `MudList` cache
in `save/mudinfo.o`, `ds386`'s own player/creator saves, etc.). These
three subtrees were rebuilt from the pristine RAW `secure/{save,log,tmp}`
(re-verified as pure ASCII, no encoding fixes needed) instead of copied
from `ds386`'s polluted `work/` copy, so ds-hakkard's committed state
reflects only this session's own fresh test boot, not `ds386`'s.

**A second, subtler instance of the same problem: `secure/lib/connect.lpc`
had already self-swapped.** `ds386`'s own admin-install test already
consumed its one-time installer -- `secure/lib/connect.lpc` in `ds386`'s
`work/` is no longer the 6,652-byte installer, it's the 30,913-byte
ongoing-login object (`connect.real`'s content), with the original
installer preserved alongside as `connect.first.lpc`. Copying `ds386`'s
`work/secure` wholesale therefore ALSO copied this post-install swap,
which silently broke the first-boot admin wizard test (a first attempt
produced an ordinary player account, not an admin, since the "installer"
being served was actually the normal registration flow). Fixed by
restoring `secure/lib/connect.lpc` from the still-present, still-correctly
-fixed `connect.first.lpc` before live-testing. `secure/cfg/groups.cfg`
and `secure/include/config.h`'s `DEBUGGER` define had the same
issue for the same reason (both already said `fluffos`, `ds386`'s own
installed admin name, instead of the `ADMIN`/`DEBUG_NAME` placeholder
tokens the raw archive ships) -- restored from the pristine raw values
before testing, then correctly re-populated by ds-hakkard's own,
freshly-run installer.

## 2. Conversion

`scripts/convert_lib.sh` against the combined `raw/ds-hakkard` tree
(ds-hakkard's own non-secure `lib/` plus the substituted `secure/`,
4,656 files): 4,622/4,656 already valid UTF-8, 2 clean re-conversions,
5 lossy (all in files shared byte-identically with `ds386`, whose own
already-fixed versions were copied in directly rather than re-deriving
the same Latin-1/mixed-encoding fixes: `doc/CREDITS`, `doc/help/players/
credits`, `domains/town/txt/mystery.txt`, `secure/sefun/translate.lpc`'s
mixed Latin-1/UTF-8 `FLUBS` curse-word array, `secure/save/functions.o`
deleted as a stale cache and regenerated fresh on first boot -- same
precedent as `ds386`/`dsIII`). 2,363 `.c` files renamed to `.lpc`, 1,490
files touched by the `static`->`nosave` sweep.

A whole-tree sync pass (custom Python script, not part of
`convert_lib.sh`) then compared every non-secure raw file against
`ds386`'s raw archive at the same relative path: **3,749 files were
byte-identical** and got `ds386`'s own already-fixed `work/` content
copied in directly; 257 files differ from `ds386` (ds-hakkard's own
customizations to shared stock files) and 82 exist only in ds-hakkard
(the bespoke domains plus a builder's personal realm, `realms/muirrum`)
-- these 339 files needed the fixes below applied fresh.

## 3. Driver-compat fixes applied to ds-hakkard's own (non-synced) files

### 3.1 Old-MudOS `TYPE array NAME` dialect (28 files, 109 sites)

Wrote a masked-text (string/comment-aware) Python regex fixer handling
the same shapes `dsII`/`dsIII` documented: single/multi-name
declarators, bare `array`, `class TYPENAME array NAME`, cast forms,
function return types. **Caught a real bug in the first draft before
trusting it on the whole tree**: the multi-name-list parser didn't
distinguish a genuine same-type comma list (`string array a, b;`) from
a FUNCTION PARAMETER LIST where a comma introduces a brand-new type
(`string array guilds, string other_param`) -- it mis-fired and
produced syntactically broken output (`string *guilds,*string
other_param`) on a test file. Fixed by peeking past each comma for a
new type-keyword before treating it as a continuation name; re-verified
against a battery of the exact shapes `dsIII`'s own session had to
hand-fix (function params, `class TYPENAME array Func()`, bare-array
return types, multi-name lists with a default value) before running it
for real. Ran clean: 28 files, 109 sites, including a real un-starred
`string oldparties = PARTY_D->GetOldParties();` bug in `lib/player.lpc`
(should be `string *oldparties` -- confirmed present byte-identically
in `ds386`'s own raw archive too, fixed the same way `ds386`'s own port
fixed it) and `lib/std/room.lpc`'s `SetLong()` wrapper (same too-narrow
`string`-only declaration `ds386`'s port widened, needed again here
since this file is one of ds-hakkard's own customized copies).

### 3.2 `OLD_ED` gaps in ds-hakkard's own customized files

`lib/nmsh.lpc` (a "differing" file) still called the undefined
`query_ed_mode()`; `lib/interactive.lpc` (also "differing") still
called the undefined `ed_cmd()` three times in its quit-path cleanup.
Both are the exact same OLD_ED-vs-split-editor-API bug `ds386`'s own
port already solved in its stock copies of these two files (confirmed
via `diff` that the surrounding code is otherwise identical) -- applied
`ds386`'s exact fixes: `nmsh.lpc`'s custom-prompt branch collapsed to
`if(0){...}` dead code, `interactive.lpc`'s three `ed_cmd()` calls
removed (the driver's own `destruct_object()` already calls
`save_ed_buffer()` automatically for a live `ed_buffer` under `OLD_ED`,
so this was only ever a redundant manual save).

### 3.3 `#define __DIR__` collisions in the bespoke domains

`domains/{lennar,lennarmanor,northernwastes}/virtual/{void,server}.lpc`
(6 files total, all new to this repo, not present in `ds386` at all)
had the old manual `#define __DIR__ "..."` idiom this driver's native
`__DIR__` predefine collides with. Removed all 6; the native value is
identical.

### 3.4 `domains/Praxis/supply2.lpc`

Covered in \S1.1 above -- same `set_pre_exit_functions()` comment-out
fix as `ds386`, applied to ds-hakkard's own slightly-reindented copy of
this file.

## 4. Missing runtime scaffolding: TWO gitignored directories the lpcc batch sweep exposed as cascading false failures

`secure/` wasn't the only gitignored gap. This repo's `.gitignore` also
excludes the top-level `lib/log` and `lib/save` directories (the
driver's configured `log directory : /log` and the non-secure daemons'
save location) -- **neither exists anywhere in this repo's git
history either**, and their absence has a much nastier effect than a
missing engine directory: `secure/daemon/master.lpc`'s own
`log_error()`/`error_handler()` machinery tries to write compile
warnings and runtime backtraces to `/log/catch`/`/log/runtime`, and
when that write itself fails with "No such file or directory", the
resulting SECOND error recurses through the same handler and corrupts
the diagnostic output for whatever ordinary file triggered the first
warning. This silently miscategorized roughly 35 files with nothing
worse than a harmless "Illegal to declare nosave function" or
"Redeclaration of global variable" warning (the exact same
isolated-compile-warning artifact class `ds386`/`dsIII` already
documented) as full batch-compile FAILures, and masked several files'
REAL underlying errors entirely (`daemon/stargate.lpc`, `obj/book.lpc`,
and every stargate-instance object in every domain were actually
failing because `daemon/stargate.lpc`'s `create()` tries to
`SaveObject()` to `/save/stargate.o`, which also didn't exist).

Fixed by creating both directories (`mkdir -p`) with the same
subdirectory skeleton `ds386`'s own `work/log`/`work/secure/log` use
(`errors/<every top-level dir>`, `chan`, `router`, `adm`, `archive`,
`watch`, `imc2_server`, `secure`, `reports`, `law/*`), then re-running
the full batch sweep, which dropped the failure count from 43 to 10
purely from this fix -- **before touching a single line of ds-hakkard's
own code**. Unlike `ds386`'s own committed repo (which commits zero
files under `log/`, meaning a truly fresh checkout of `ds386` would
hit this exact same cascading-failure class again), this port commits
a lightweight `foo.txt` placeholder (the same convention this codebase
itself already uses under `secure/log/{bak,network,adm,intermud}`) in
every otherwise-empty log subdirectory, so a fresh clone of
`libs/dshakkard` boots and compiles cleanly without anyone needing to
manually recreate this scaffolding again.

## 5. Live verification

Booted clean (`Accepting telnet connections on 0.0.0.0:40230.`,
`Initializations complete.`, zero fatal errors).

**Confirmed the same three real outbound network connections at boot
as `ds386`/`dsIII`**:

1. **IMC2** (`secure/daemon/imc2.lpc`, preloaded) -- confirmed live
   (`ss -tnp` showed `ESTABLISHED ... 97.107.133.86:8787`).
2. **Intermud-3** (`daemon/intermud.lpc`, preloaded) -- confirmed live
   (`ss -tnp` showed `SYN-SENT ... 50.116.16.90:5000`).
3. **`secure/daemon/autoexec.lpc`'s automatic dead-souls.net
   RELEASE_NOTES fetch**, one second after boot, zero player
   interaction required -- confirmed live and reproducible on every
   boot (`doc/RELEASE_NOTES_HTTP` freshly rewritten with real, current
   `HTTP/1.1 200 OK` content each time). Reset to the pristine
   originally-shipped copy before every commit in this session, same
   as `dsIII`'s precedent -- a future boot will regenerate it again,
   which is expected. **Do not sweep this lib into high-frequency
   automated re-boot loops.**

Tested with a raw Python socket client (`scripts`-equivalent ad hoc
`mudclient.py`), all required flows in one session, using this
project's standard admin identity (`fluffos`/`Mud@2026`):

1. **First-boot admin installation wizard**
   (`secure/lib/connect.lpc`, pristine installer restored per \S1.1):
   username -> confirm -> "13 years of age or older?" age gate ->
   "screen reader?" prompt (answered `n`) -> password/confirm -> display
   name (default) -> gender -> real name (blank) -> email -- completed
   successfully; the mud self-shut-down as designed (matching
   `ds386`/`dsIII`'s installer behavior). `secure/cfg/groups.cfg` and
   `secure/include/config.h`'s `DEBUGGER` define correctly ended up
   with `fluffos` in place of the `ADMIN`/`DEBUG_NAME` placeholders,
   and the account saved under `secure/save/creators/f/fluffos.o` (a
   real creator, not a player).
2. **Reboot + admin login**: `fluffos`/`Mud@2026` -> arrived in
   `/realms/fluffos/workroom` with wizard robe+hat, `people` showed the
   admin present, `boards` reported pending board messages, `score`
   produced a correct character sheet, `update` (current-room form)
   reported `Ok`, `look`/`quit` both correct.
3. **Ordinary new-player registration** (`Qinhakkard`, an ASCII name --
   this archive enforces the same strict `A-Z a-z ' -` name-charset
   check as `ds386`/`dsIII`, so a real Chinese name is out of scope
   here by the same adapted bar): name -> confirm -> age gate ->
   screen-reader prompt (`n`) -> password/confirm -> gender -> email
   (validated; a blank first attempt correctly rejected and
   re-prompted) -> race selection (`list`/`pick human` -- 8 races,
   identical set to `ds386`/`dsIII`) -> news pages -> landed in "The
   start room" (the `default` domain's entry point, an ASCII-art room
   map) with a correct HP/MP/SP status bar. `look`/`score`/`quit` all
   correct.
4. **Reconnect as the same character**: name -> password -> landed back
   in the same room with inventory intact, `score`/`quit` correct --
   confirms the reconnect path is a distinct, working code path.

2432 of 2440 `.lpc` files pass a full `lpcc_check.sh` batch compile
sweep (99.7%); the 8 that don't are broken down in \S6.

## 6. Known pre-existing gaps (not fixed -- content/archive design, not driver-compat)

All of the following match a class already documented on `ds386`/
`dsIII`/`dsII`, confirmed either byte-identical to `ds386`'s own raw
archive or a clearly out-of-scope leftover:

- **`/obj/stargate`**: `#include this is here on purpose to prevent
  this from loading` -- the same deliberate author anti-load trap as
  `ds386`'s identical file.
- **`/open/prog`** and **`/obj/area_room`**: builder-tool scaffolding
  templates never meant to compile standalone in place (written/copied
  by other in-game tools at runtime with placeholders substituted
  later) -- same non-bug class as `ds386`/`dsIII`'s identical files.
- **`/domains/campus/chamber/elevator`**: fails with a "Redeclaration
  of global variable" warning (harmless, same isolated-compile artifact
  `ds386`/`dsIII` already documented) -- and a closer look at
  `/log/runtime` this session found the SAME file also hits `*Bad
  argument 1 to sscanf` at runtime (`SetFloors()`'s `atoi(key)` call
  gets an int key from a mapping instead of a string). Confirmed
  byte-identical to `ds386`'s own raw `domains/campus/chamber/
  elevator.c` -- a genuine, but pre-existing and already-accepted,
  original-archive content bug, not something this port introduced or
  should fix.
- **`/domains/Ylsrim/broken/jar`**: `LIB_CAPTURE` has no implementation
  anywhere in either archive -- same pre-existing gap as `ds386`/`dsII`
  (the file is literally shelved in a `broken/` subdirectory).
- **`/secure/cmds/admins/opcprof`**: calls the `opcprof()` efun, which
  doesn't exist in this driver build at all -- same as `ds386`/`dsIII`,
  a creator-only diagnostic tool, not on any core path.
- **`/realms/muirrum/tmp/eegndioa1558469566`** (and 2 sibling files in
  the same directory): auto-generated QCS/`ed` scratch buffers from a
  builder's abandoned copy-and-edit session (filenames are a random
  8-char id + a Unix-epoch suffix from May 2019, matching this repo's
  actual commit history), each with a dangling relative `#include
  "../customdefs.h"` that only resolves from the ORIGINAL template
  file's location, not this `tmp/` scratch path -- the same class of
  found evidence of abandoned wizard debug scratch as `dsI`'s
  `daemon/tmp/A_WEARON.lpc` and `dsII`'s
  `secure/tmp/cratylus_CMD_EVAL_TMP_FILE.lpc`. Left as-is.
- **`/daemon/help`** (NOT preloaded, so not on the boot-critical path,
  but reachable the first time any player types `help`): `LoadIndices()`
  concatenates several `get_dir()` calls with `+`, including
  `get_dir(DIR_SPELL_VERBS + "/*.lpc")` where `DIR_SPELL_VERBS` resolves
  to `/verbs/spells` -- a directory `ds386` ships (confirmed present in
  its raw archive) but **ds-hakkard's own repository never shipped at
  all** (not gitignored -- genuinely absent from the tree, at any
  commit). `get_dir()` on a non-existent directory returns `0` (an
  int), not `({})`, which then fails the `+` concatenation with
  existing `array`-typed results ("Bad type argument to +. Had array
  and int."). This is exactly the kind of missing-content situation
  this project's methodology says not to paper over by inventing a
  `verbs/spells` directory or spell-verb files that were never part of
  the source -- left as a documented gap. Whether this game simply
  doesn't have a spellcasting-verbs system (plausible given the custom
  domain content) or the directory was accidentally omitted from the
  public repo is unknowable from this archive alone.

## 7. WASM pass

Not attempted this session (`wasm_status` left `""`). Given the
confirmed live outbound HTTP/socket behavior (\S5) and this being the
same `sockets`-package-dependent `secure/sefun/sockets.lpc` codebase as
`ds386`, a future WASM pass should expect to need the same
gut-the-function-bodies treatment `ds386`'s own WASM notes describe
before this lib can boot under WASM at all.

## 8. Sibling sweep of the dsIII §7.121 currency-float bug — confirmed present, fixed

`AGENTS.md` §7.121 documents a currency/economy bug found in `dsIII`
(the Dead Souls 3.x lineage's shared `secure/sefun/economy.lpc`):
`query_base_rate()`, `query_player_money()`, `query_base_value()`, and
`query_value()` do real floating-point exchange-rate math internally
but are declared to return `int` with no `to_int()` on the actual
return, silently corrupting player currency into a float on every
buy/sell/exchange. `ds-hakkard` shares this exact file byte-for-byte
with `ds386`/pre-fix `dsIII` and had the identical gap, plus the same
two sibling misses: `lib/teller.lpc`'s `eventExchange()` (`i = val /
currency_rate(str2);`) and `lib/props/value.lpc`'s `SetBaseCost()`
(`Cost = i * rate;`). Fixed identically (wrapped all four
`economy.lpc` returns plus both call sites in `to_int()`).

Verification here was **compile-only, not a full live transaction**:
attempting to reach the bank (`enter town` from the start room, the
same path used to verify `ds386`) hits a severe, unrelated,
pre-existing bug that makes the entire town domain unreachable — see
§9 below. Instead, verified the fix with `lpcc --batch` compiling the
three touched files directly (`/secure/sefun/economy`, `/lib/teller`,
`/lib/props/value`) against this lib's own `config.fluffos`: all three
`PASS`, no new errors introduced (only pre-existing, unrelated `nosave`
declaration warnings). `secure/sefun/economy.lpc` is also a
simul_efun file the driver compiles unconditionally at every boot, and
both the very first plain boot and the boot used for this check
compiled it clean with zero errors. Given the fix is byte-for-byte the
same edit already live-verified working on `ds386`, `dsII`, and
`deadsouls_fluffos` (identical code shape, identical `to_int()`
wrapping), this is considered sufficiently verified without a live
transaction.

## 9. `enter town` infinite error-handler recursion — ROOT-CAUSED AND FIXED

Follow-up dedicated pass (2026-08-27) to the blocker flagged below (originally
found while verifying §8's currency fix). Confirmed the crash is real and
reproduced it directly by booting the real driver and walking an ordinary
(non-creator) test character through registration into `enter town`: the
driver logged `"Error in error handler: *Object cannot be loaded during
compilation."` thousands of times a second and pinned a CPU core, matching
the original report exactly (a stale `work/log/debug.log` from that repro
alone grew to **8.9 million lines**).

**The directory-vs-file theory below was a correct but incomplete diagnosis.**
`log/errors/daemon` (and 20 sibling top-level names) really were
directory-shaped where the runtime error path wants a plain file, and that
*is* the event that first triggers the crash — but the actual bug that turns
one failed log write into an *unbounded* crash is in
`secure/daemon/master.lpc`'s own `error_handler()`, at the exact line the
crash trace names:

```lpc
rlog += load_object("/secure/cmds/creators/dbxwhere")->cmd(this_player(1)->GetKeyName());
```

Full chain: some file (in the reproduced case, a file under `/secure/`) emits
an ordinary compile warning ("Illegal to declare nosave function" — the same
harmless `nosave`-on-a-function idiom already catalogued elsewhere in this
codebase family as a non-bug) while the driver is compiling it, mid-compile,
as part of a lazy load triggered by an ordinary player action.
`master.lpc`'s `log_error()` apply handles that warning and does
`catch(write_file(DIR_ERROR_LOGS "/" + nom, ...))` — if `DIR_ERROR_LOGS "/" +
nom` is a directory (the `log/errors/daemon`-shape bug), `write_file()`
throws `"Wrong permissions for opening file ... Is a directory"` inside that
`catch()`. FluffOS still reports even a *caught* runtime error to
`master->error_handler(mp, 1)` for logging purposes. `error_handler()` sees
`this_player(1)` set to the ordinary player who triggered the lazy compile,
and — since they're not a creator — falls into the branch that builds an
admin-facing incident report, including an UNGUARDED
`load_object("/secure/cmds/creators/dbxwhere")` (an admin debug command,
essentially never already-loaded for an ordinary player's session). Since the
driver is *still* mid-compile at this point, that `load_object()` itself
throws `"Object cannot be loaded during compilation."` — from inside
`error_handler()` itself, uncaught. This re-enters the same mudlib
error-report path, which lands right back on the same `load_object()` line,
which fails the same way again — the driver's own re-entrancy counter bounds
any *single* burst to a handful of frames, but nothing stops the *next*
triggering event (the still-uncompiled file being touched again by the next
heartbeat/command) from restarting the whole cycle immediately, which is
what produces the observed effectively-infinite CPU-pinning loop. This is
the exact same "load-mid-compile" driver-compat class already documented in
`AGENTS.md` §7.60 (and already fixed once, elsewhere in this very function,
for `WEB_SESSIONS_D`, by checking `find_object()` before assuming an object
is loaded) — `dbxwhere` was simply the one call in this file that hadn't
gotten that same guard.

**Fix** (`secure/daemon/master.lpc`, `error_handler()`): wrapped the
`dbxwhere` lookup+call in `catch()`, degrading to a plain placeholder string
when it fails instead of letting the throw escape `error_handler()` itself:

```lpc
if( catch(rlog += load_object("/secure/cmds/creators/dbxwhere")
        ->cmd(this_player(1)->GetKeyName())) )
    rlog += "(dbxwhere unavailable -- driver mid-compile)\n";
```

This is a real driver-compat/programming bug fix (an unguarded call-other
that can throw during a well-known illegal window), not a content change.

**Also converted every remaining directory-shaped `log/errors/<name>` entry
to a plain empty file** (the 21 named in the original diagnosis below,
`cfg cmds doc domains estates ftp include lib log news obj open powers
realms save secure shadows std tmp verbs www` — `daemon`/`town`/`campus`/
`default`/`Praxis`/`Ylsrim`/`fluffos` had already self-healed into files
from earlier boots). This directory is gitignored (`.gitignore:24`), so this
change is local-only and does not affect a fresh checkout or get committed —
but it removes the *triggering* event entirely for this local checkout, on
top of the real code fix which removes the ability for that trigger (or any
future one shaped like it) to cascade into a crash.

**Verification**: killed the stale driver process, booted fresh
(`Initializations complete`, zero fatal errors), registered a brand-new
ordinary player (`Bugtestchartwo`, via a raw Python socket client — the
existing admin account bypasses the buggy branch entirely since creators
take a different, always-safe code path in the same function, so a fresh
non-creator registration was required to actually exercise the fix), and
walked: start room -> `enter town` -> `look` -> `north` (into an NPC-populated
room, "a dirty beggar" who spoke and gave an item) -> `look` -> `south` ->
`look` -> `score` -> `quit`. Every step produced correct, clean output with
**zero runtime-error messages** and the driver's own log
(`driver_stdout.log`, this run's actual live console/debug output — this
driver's `debug.log` file target is unused in non-daemon mode) had zero
`Error in error handler`/`Object cannot be loaded`/`Wrong permissions`/
`runtime error` lines anywhere. Confirmed the driver process stayed at
single-digit-to-teens CPU (idle-normal, not pinned) throughout, and killed it
cleanly by exact PID afterward. Before this fix, the identical
registration-then-`enter town` sequence reproducibly hit the crash within
one or two commands of entering town.

Test-only side effects (the ad hoc player saves, `RELEASE_NOTES_HTTP`'s
autoexec-refetched content, IMC2/vote/save-daemon state touched by the test
sessions) were reverted/removed before committing, per this project's
standing convention of not shipping test-session churn — the only committed
change is the `master.lpc` fix itself.

---

*(Original diagnosis, kept for reference — see above for the completed
root-cause and fix.)* While trying to reach the bank to verify §8 above,
`enter town` from the start room triggers a genuine, severe bug: the driver
enters an infinite `"Error in error handler: *Object cannot be loaded during
compilation."` recursion (`error_handler()` calling itself via
`/secure/cmds/creators/dbxwhere`'s own `load_object()` attempt while already
mid-compile) and pins one CPU core indefinitely until killed. Root-caused to
`log/errors/daemon` being **a directory** (containing a `foo.txt`
placeholder) rather than a plain file — the very first error the driver
tries to log after any runtime error anywhere hits `"Wrong permissions for
opening file /log/errors/daemon for append.\n\"Is a directory\""`, and
logging *that* failure recurses forever. Every OTHER top-level name was, at
the time, still a directory-with-`foo.txt` and could plausibly trigger the
identical crash the first time any runtime error happened to target one of
those categories.

## Sibling sweep of ds386's round-two `eventRevive()`/room.lpc/combat.lpc/beggar.lpc bugs (2026-08-27)

Per `ds386/NOTES.md`'s "Deep functional test (round two, 2026-08-27)"
section (the reference master for this whole lineage), checked all four
flagged bug shapes here. All four were present and fixed identically:

- **Bug #1, SEVERE (`eventRevive()` float corruption, AGENTS.md
  §7.121 class)**: `lib/player.lpc`'s `eventRevive()` fed
  `GetMaxMagicPoints() * PERCENT_MP` / `GetMaxHealthPoints() *
  PERCENT_HP` (float expressions, `PERCENT_MP`/`PERCENT_HP` being
  `0.95`/`0.70` `#define`s) directly into `AddMagicPoints(int x)`/
  `AddHealthPoints(int x, ...)`, corrupting `MagicPoints`/
  `HealthPoints` into floats on every single player death. **Fixed**
  by wrapping both in `to_int()`, matching `ds386`'s fix exactly
  (`AddStaminaPoints()` left untouched -- its backing field is
  genuinely `float` by design). **Verified live**: booted, logged in
  as admin (`fluffos`/`Mud@2026`), ran `eval object x =
  find_player("fluffos"); x->eventDie("test");` then `regenerate` --
  post-fix status bar showed `hp: 120/400  mp: 0/780`, clean integers;
  `save` confirmed the raw save file has plain integer
  `HealthPoints 120` / `MagicPoints 0` lines, no float.
- **Bug #2 (`replace_program()` fold, AGENTS.md §7.141)**: same
  MudOS-era fold present in `lib/std/room.lpc`'s `create()`. Removed
  it entirely, identical to `ds386`/`dsI`/`dsIII`.
- **Bug #3 (`Wimpy` fraction-vs-percentage, AGENTS.md §7.124 class)**:
  `lib/combat.lpc:65` had `Wimpy = 0.20;` plus `float SetWimpy`/`float
  GetWimpy`. Fixed to `Wimpy = 20;` and `int SetWimpy`/`int GetWimpy`.
  **Verified live**: `wimpy` command showed `Percentage: 20%`, a clean
  integer.
- **Bug #4 (`GiveMap()` reentrancy, `domains/town/npc/beggar.lpc`)**:
  same missing delivery-time `!present("town map",ob)` guard. Fixed
  identically to `ds386`.

Following this lib's own standing convention noted above, only the
four source-file fixes plus the admin account's post-test save state
were committed -- `RELEASE_NOTES_HTTP`/IMC2/vote/daemon-state test
churn and a stray `secure/tmp/*_CMD_EVAL_TMP_FILE.lpc` scratch file
were reverted/removed first. Killed the test driver by exact PID when
done.

## WASM bring-up (2026-08-27) -- `wasm_status` promoted to `playable`

First WASM-sandbox pass for this lib (`meta.json`'s `wasm_status` was
still `""` going in -- native verification above never touched the WASM
side). `~/src/fluffos/build-wasm/src/fluffos.js`/`.wasm` were already
built on this machine; `node` itself needed `~/.local/opt/node/bin` on
`PATH` (not on the default `PATH` in this shell, unlike the `ds386`
session's environment which had no `node` at all).

As predicted by this lib's own `meta.json` group_note and
`ds386`/`dsIII`'s precedent, this is the exact same Dead Souls 3.8.6
`sockets`-package-absent gap `ds386`'s own 2026-08-25 WASM pass already
diagnosed and fixed -- and since this port's entire `secure/` tree was
copied wholesale from `ds386`'s OWN already-WASM-fixed copy (see this
lib's onboarding section above), the fix mostly came for free:
`secure/sefun/sockets.lpc`, `sefun.lpc`'s `socket_address()` wrapper,
`secure/daemon/instances.lpc`, and `secure/lib/net/server.lpc` are all
byte-identical to `ds386`'s post-fix copies and loaded/compiled clean
under WASM with zero changes needed here. Confirmed via
`node scripts/wasm_client.js ~/src/fluffos/build-wasm/src libs/dshakkard`:
simul_efun and the master object both load cleanly (no "must be
loadable" fatal, unlike `ds386`'s pre-fix state), so the driver boots
all the way to the login prompt.

**One gap remains, and it's the same one `ds386` itself still has** (a
byte-for-byte diff of `secure/daemon/imc2.lpc` between the two libs
returns nothing): a handful of functions inside `secure/daemon/imc2.lpc`
(the IMC2 chat-network client) that `ds386`'s own 2026-08-25 fix pass
did not reach still call raw `socket_status()`/`socket_close()`/
`socket_create()`/`socket_error()` (lines 633-712, e.g. the
router-connect routine) and fail to *compile* under WASM (`Undefined
function socket_status`, etc.), same as `daemon/intermud.lpc`'s own
deliberate `#error "You should not try and load ... with no sockets
package"` self-guard. Since this is identical, in the identical file,
to `ds386`'s own current committed state -- and `ds386` is already
`playable` with this exact gap present and undocumented as a
per-lib issue (its own fix notes call out the incomplete sweep only for
the admin-tooling files, not `imc2.lpc`'s own remaining functions) --
this was left alone here too rather than diverging from the reference
lineage's accepted baseline: **both preload-time compile failures are
non-fatal** (the driver logs the error and simply proceeds without the
daemon, exactly like any other absent-daemon case in AGENTS.md §1.3c)
and neither the IMC2 nor the Intermud-3 outbound connection can
possibly matter under WASM anyway, since WASM has no sockets at all --
this isn't a regression from anything native play relies on.

Verified the full flow clean end-to-end via `wasm_client.js` against the
committed `work/` tree (already past the one-time installer --
`secure/lib/connect.lpc` was already swapped to the real login object
and `fluffos`/`Mud@2026` already seeded per the onboarding pass above,
so a WASM run reaches the normal login directly, same precedent as
`ds386`):

1. **Admin login** (`fluffos` / `Mud@2026`): password prompt -> three
   `Press <return> to continue:` news pagers (general/creator/admin
   news, one more than `ds386` hit since this lib's admin account also
   gets creator news) -> lands in `/domains/default/room/start` with
   the queued `.profile` commands (`people`/`uptime`/`boards`) firing
   correctly. Explicit `look`, `score` (correct level-1 Human Explorer
   sheet), and `update` (`/domains/default/room/start: Ok`) all produced
   correct output; `quit` cleanly disconnected
   ("Please come back another time!" + a `[Fluffos quits ds-hakkard]"`
   connections-channel message).
2. **Fresh new-player registration**, to also cover the
   first-boot-installer-flavored flow this lib is documented for
   natively: name (`Qinwtestd`, this lineage's strict `A-Z a-z ' -`
   charset) -> confirm -> age gate -> screen-reader prompt (`n`) ->
   password/confirm -> gender (`male`) -> email (validated; a blank
   first attempt correctly rejected and re-prompted, matching the
   native test) -> `pick human` (8-race list, identical set to native)
   -> two more news pagers -> landed in "The start room" (the `default`
   domain's ASCII-art entry point) with a correct `hp/mp/sp` status bar.
   `look`/`score` (`Qinwtestd the unaccomplished`, level 1 Human
   Explorer) both correct; `quit` cleanly disconnected and removed worn
   equipment on the way out.

Both flows produced zero uncaught runtime errors and no disconnects
other than the deliberate `quit`. Since `wasm_client.js` boots a fresh
in-memory MEMFS copy of `work/` per run and never writes back to the
host filesystem, none of this session's test characters or pager state
touched the committed tree (`git status` after both runs: clean) --
nothing needed reverting, unlike the native-driver testing sessions
above.

`wasm_status` promoted from `""` to **`"playable"`** in `meta.json`: the
core registration/login/play/quit loop is fully verified under WASM,
matching the bar `ds386`/`dsIII` were promoted at. The remaining
`imc2.lpc` compile gap is the same pre-existing, shared-lineage,
admin/network-tooling-only limitation already accepted as out of scope
for the playable/limited distinction on `ds386` itself -- not something
this port introduced, and not on the boot/login/play path.

## Sibling sweep: `become <class>` SetClass -> ChangeClass fix (2026-09-01)

Ported the fix from `riftsds` (AGENTS.md §7.195/§7.196; commit
`11216f003b1`) -- see `ds386/NOTES.md`'s identical write-up (same
session, same batch) for the full bug mechanism. Summary: the stock
Dead Souls "Praxis" demo guild-join rooms called `SetClass()` directly
instead of `ChangeClass()`, so the multi-class privilege gate
(`high_mortalp()`, which excludes creators too) always silently
rejected a fresh explorer's first class despite a success message
printing.

**Confirmed present here**, byte-identical to `ds386`/`riftsds`'s
pre-fix files: all six `domains/Praxis/*_join.lpc` files called
`SetClass()`; `secure/include/compat.h` was missing the same three
`query_name`/`query_cap_name`/`query_gender` mappings.

**Fix applied**: six `SetClass()` -> `ChangeClass()` edits, three
`compat.h` accessor lines added -- identical to `ds386`.

**Live-verified** with the seeded `fluffos` admin (`Class` reset to
`"explorer"` via `eval` between attempts): `become fighter`/`become
cleric`/`become mage` all now print the real success text and `score`
confirms the genuine class change ("You are a level 1 Human Fighter"/
"Cleric"/"Mage"). `become monk`/`kataan`/`rogue` were not tested here
(the same pre-existing missing-class-data gap already confirmed on
`ds386`/`dsIII`/`riftsds`'s identical `secure/cfg/classes/` directory
listing -- `explorer`/`fighter`/`mage`/`cleric`/`thief` only, no
`monk`/`kataan`/`rogue` data anywhere in this lineage).

Committed only the six join-file fixes and the three `compat.h`
mappings; incidental save-file churn from this session's boot (seeded
`fluffos` admin's `Class` field, player list, mudinfo, snoop, preload
saves) was left uncommitted. Killed the test driver by exact PID when
done.

## Deep functional test (first full §10.7 pass, 2026-09-03)

First continuous playthrough of the bespoke domains (`lennar`,
`lennarmanor`, `northernwastes`) plus stock town combat / shop / death /
class-join / quit-reconnect. Admin `fluffos`/`Mud@2026`. Prior work on
this lib was onboarding + sibling sweeps only — never a full §10.7 pass
against the custom content.

### Bug 1 (§7.11): missing `/save/economy.o` — every shop buy *Division by 0.0*

Onboarding rebuilt `/save/` from the pristine raw tree but never seeded
`economy.o`. Every other Dead Souls 3.x lib in this collection commits
that file (`ds386`, `dsIII`, `deadsouls_fluffos`, …). With an empty
`ECONOMY_D` currency map:

- `ECONOMY_D->__QueryCurrencies()` returns `({ })`
- `SetBaseCost("silver", N)` silently fails (`"Bad currency value"`)
- `buy ale from smort` (and any other costed purchase) hits
  `query_value()` → `baseval / rate` with `rate == 0.0` →
  `*Division by 0.0` at `secure/sefun/economy.lpc:70`

**Fix**: committed `work/save/economy.o` copied from `ds386` (same
engine, same stock currency table: copper/silver/gold/electrum/
platinum/dollars). Also hardened `query_value()` / `query_player_money()`
to skip or return 0 on non-positive rates so an empty economy degrades
instead of crashing. **Verified live**: `buy ale from smort` after
`AddCurrency("gold", 100)` delivers the tankard and deducts gold
(`99 gold` remaining).

### Bug 2 (§7.11): gitignored `/log` and `/secure/log` skeleton

`.gitignore` has `libs/*/work/**/log`, so NOTES §4's "commit foo.txt
placeholders" claim cannot survive a fresh checkout. Observed live:

- `master::log_error()` → `/log/errors/<domain>` → builder-visible
  "Wrong permissions" flood on every compile warning
- `chat::LogIt` → `/log/chan/connections` → error on every `quit`
- `LOG_D->LogSpecial` → `/secure/log/intermud/i3{,err}` → boot-time
  intermud noise

**Fix**:

- `master::log_error()`: `mkdir_recurse(DIR_ERROR_LOGS)` before write
- `secure/daemon/log.lpc::create()`: mkdir the known skeleton
  (`/log/{errors,chan,router,adm,secure,archive}`,
  `/secure/log/{intermud,network,adm}`, …); `LogSpecial` also
  assures the parent of its target file
- `chat::LogIt`: assure parent of `/log/chan/<chan>` before append

**Verified live**: wiped both log trees, rebooted — skeleton recreated
with zero "Wrong permissions"; quit prints a clean
`Please come back another time!` + connections-channel line.

### Bug 3 (§7.11): `STATISTICS_D->eventKill` mkdir only the leaf letter dir

`daemon/statistics.lpc` did `mkdir("/save/kills/f")` without ensuring
`/save/kills` itself exists. First kill of a rat threw
`Wrong permissions ... /save/kills/f/fluffos`. Fixed with
`unguarded((: mkdir_recurse($(file)) :))` on the letter directory.
**Verified live**: kill writes `(["a rat":1,])` under
`/save/kills/f/fluffos`.

### Playthrough checklist (all green after fixes)

- Admin login → Lennar Prancing Dolphin → Everett Square →
  Lennar Manor foyer → Northern Wastes village intersection
- Shop: buy ale from Sarum Smort
- Combat: mansion kitchen rats (limb sever / death channel / XP)
- Death/revive via `eventDie` + `regenerate`: `hp: 120/400` clean ints
  (prior §7.121 `to_int` fix holds)
- `become fighter` at Praxis fighter_join (prior ChangeClass fix holds)
- Quit + reconnect after wall-clock gap: Fighter class, XP, kitchen
  position all persisted; quit path clean

### Side fix this cycle (not dshakkard)

Ported the `！\xee\x93\xa2n` → `！\n` / `！”\n` string-corruption fix
from `qhxajh`'s waiter to `xajhxo` (`d/nanyang/npc/waiter.lpc`,
`d/city/nanyang/npc/waiter.lpc`, `d/menpai/shaolin/npc/huilun.lpc`,
`system/feature/command.lpc`) and the matching
`qhxajh` `system/feature/command.lpc` instance.

### Files touched

- `work/save/economy.o` (new, from ds386)
- `work/secure/daemon/master.lpc`
- `work/secure/sefun/economy.lpc`
- `work/secure/daemon/log.lpc`
- `work/secure/daemon/chat.lpc`
- `work/daemon/statistics.lpc`

## Heartbeat `hobbled(this_player())` (2026-09-04)

Shop already verified 2026-09-03 (`buy ale from smort`); not re-run.
Applied the same heartbeat fix as `dsIII`/`dsII`: `lib/body.lpc`
heart_beat now calls `hobbled(this_object())`, and
`secure/sefun/disable.lpc` returns `"No missing limbs."` when
`!objectp(ob)`. Verb-file `this_player()` checks left alone. Admin
`fluffos` / `Mud@2026` logged in after the edit (start room / people
showed Fluffos). Save-file churn from this boot left uncommitted.

## 2026-10-03 — elevator buttons

`domains/town/obj/ebutton1.lpc` and `ebutton2.lpc` called `car->SetDoor(1)`, the name the elevator had before
it renamed its own function `SetDoorClosed` (it shadowed `LIB_EXITS::SetDoor(dir, file)`); the old name
resolves to the inherited exit function and the call is a silent no-op, so the call buttons never closed the
car door. Changed to `SetDoorClosed(1)`, as in dsIII and ds386 (KB 06 §7.211). The rest of this lib's compile
warnings are still to do (queue: Dead Souls siblings).

## 深度功能测试（§10.7，2026-10-03）— compile warnings and inherit diamonds

Method: ds386's committed pass (`b04f640`: mechanical sweep, dsIII structural recipe, hand fixes; KB 06
§7.213-§7.216) applied with `patch` to this lib's twin files (1491 files; 37 hunks and 16 absent files left
over), `scripts/lpc_warnings.py dshakkard --fix` for the mechanical hunks that did not apply (44 `nosave`
functions -> `protected`, 7 dropped, 26 escapes, 2 `varargs`, 2 bare returns, 11 unused locals),
`scripts/lpc_move_decl.py` for `master.lpc`'s three locals that are only used in an inactive `#ifdef`,
`scripts/lpc_fix_strptr.py` for the last Praxis pointer (`orc_valley/guard.lpc`), and by hand the empty `if`
in `daemon/intermud.lpc`, `room.lpc`'s `SetSky()` return type and `opcprof.lpc` (the efun is gone from
FluffOS; same text as ds386). Verified with the golden-master oracle (263 programs, HEAD against working
tree) and a paired live session as admin `fluffos`/`Mud@2026`.

**Result: 4950 -> 6 distinct diagnostics**, all dead files: `obj/area_room.lpc`, `obj/stargate.lpc`,
`open/prog.lpc` (two errors) and a leftover editor temp file in a creator realm
(`realms/muirrum/tmp/eegndioa1558469566.lpc`, a `../customdefs.h` include and a syntax error).

This lib has the same three dummy hybrids as dsIII (trashcan, riverwater, seawater; no pool or spring
water): they define `isDummy()` instead of inheriting `LIB_BASE_DUMMY`, whose `create()` here does not
call `SetNoSink(1)` (ds386's does), so nothing else was needed. Oracle: 1763 `public -> protected` flips,
46 definer changes (chamber/vehicle door and language calls, player `CanGet`, trainer `init`, zpem
`MustCarry`/`MustWield`, seawater's door calls, turnable bots, poles, worn_storage glow, healer ambient light,
`virt_land` -> `room` `SetCoordinates`, the oob members, and the horse's five mount applies, which moved from
`LIB_MOUNT` to `LIB_LIVING` where the bodies are identical), 455 duplicate variables removed or renamed,
92 enter/knock/scratch/door functions the three hybrids no longer inherit through `LIB_BASE_DUMMY`
(KB 06 §7.213 kind 5), 88 glow rows (14 -> 7, KB 06 §7.215).

Live, paired: the trainer (leave and come back within two seconds: HEAD "I am already training you!", now
"You will have to start your studies anew" and a fresh lesson), `look` at the gallows and the throwing stone
(HEAD printed `long_func`), fixtures, search, zpem, horse, death and corpse. The comma pointers
`(: this_object(), "fn" :)` of the Praxis domain (29 sites in 21 files, the same as ds386) are still to do
(KB 04 §6.10).

## 深度功能测试（§10.7，2026-10-04）— Praxis comma-form function pointers

The 30 comma-form pointers in the 21 Praxis files and the target fixes made in ds386 (see its NOTES section of the
same date: `SetSearch` handlers return their text, the helm asks `GetMorality()`, `test_invis` takes the viewer,
`look_at_vault`/`look_at_manhole` restored as text) carry over here: `scripts/lpc_twin_port.py adopt ds386 dshakkard
--pre HEAD --apply` (all 21 are token twins: 12 byte-identical, 9 spliced into dshakkard's own spacing). All 21 files compile without a diagnostic, and a live spot check (`search field`,
`search mounds`, `look at mound`/`manhole`/`vault`/`treats`, the planning room, a voting hall) answers as in ds386.

## 深度功能测试（§10.7，2026-10-05）— 主控 author_file()/domain_file()

驱动的 mudlib_stats 包在主控载入时各调用一次 `author_file(<主控文件>)` 和 `domain_file("/")`，要求返回字符串。本库这两个 apply 只为 domains / realms 目录下的文件返回名字，其余返回 0，所以每次启动都打印 `author_file() in the master file does not work, using root_uid as fallback` 和 `domain_file() in the master file does not work, using bb_ui as fallback` 两行，网页版每位访客的终端里都看得到。`secure/daemon/master.lpc` 改成与 fluffos 组织维护的 Dead Souls 上游（`deadsouls_fluffos`）相同的写法：其余文件的域返回 `"BACKBONE"`，作者返回 `"NONAME"`。域等于 backbone 域时驱动让对象沿用创建者的域，与返回 0 时相同；作者统计（`author_stats()`）多出一行 `NONAME`，汇总 realms 目录以外的对象（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比，主控载入段只少了这两行。

## Deep test (§10.7, 2026-10-08) -- fixed-width `.lpc` suffix slices

The `.c` -> `.lpc` rename changed the string but not the slice width: `f[<2..] == ".lpc"` compares two characters with four and is never true (`!=` always true), so suffix filters and strips never ran or cut `x.l` (KB 06 §7.238). `scripts/lpc_lpc_suffix_slice.py --apply` fixed 1 comparison(s) and 1 strip(s) (e.g. `daemon/help.lpc`); the changed files load at HEAD and in the tree (fresh processes) with no regression.

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 13 sites in 10 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value); `x op= <float>` converted the float before the operation (zeroing `x` for a factor below 1) and is now `x = to_int(x op ...)`: `/lib/teller.lpc`（`total +=`）, `/secure/daemon/players.lpc`（`seed *=`）. Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). What it was: `prompt` / `editor` messages were never marked `MSG_NOWRAP` (`msg_class == "prompt" && msg_class == "editor"`). Changed: `/lib/interface.lpc` (1).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 9 terms). Changed: `/cmds/creators/cryptogram.lpc` (1), `/cmds/creators/rot.lpc` (1), `/domains/campus/npc/jennybot.lpc` (1), `/domains/default/weap/grenade.lpc` (1), `/domains/default/weap/plasma.lpc` (1), `/domains/default/weap/rpg.lpc` (1), `/domains/default/weap/torpedo.lpc` (1), `/lib/lead.lpc` (1), `/verbs/builders/reload.lpc` (1).

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/secure/sefun/sefun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## The suffix strip after a directory read (2026-10-20, KB 06 7.296)

After the `.c` -> `.lpc` rename the names read with `get_dir("*.lpc")` were still cut by two characters (`$1[0..<3]`): `baguadao.lpc` became `baguadao.l`, and every path built from it failed to load (stories, battlefields, events, help indexes, player-made item data, summon lists). Now `[0..<5]` (`scripts/lpc_fix_getdir_strip.py`). Changed: `/daemon/help.lpc` (2).

## `help <topic>` on a plain clone, the help index names, `telnet` and `setreboot` without an argument (2026-10-21, KB 06 7.212, 7.296, 7.336)

`help <topic>` loads `/daemon/help`, whose `LoadIndices()` adds `get_dir()` results with `+`: `secure/cmds/common`, `verbs/spells` and `verbs/undead` are directories the archive ships empty and a `git clone` does not have (git keeps no empty directory; the site recreates them from `scripts/wasm_keep_dirs.txt`). Booted without them, the first `help <topic>` printed `A runtime error occurred` (`Bad type argument to +. Had array and int`) and the half-built daemon answered every later topic with "no results". Every directory is now read through `DirList()` (`get_dir(pattern) || ({})`); `help look`, `help telnet`, `help races` and `help commands` answer with the four directories removed (`PLAY_RMDIRS`). `verbs/spells` and `verbs/undead` were not in `wasm_keep_dirs.txt` for this lib, so the site was affected too. The index also cut three characters from every command name (`f = function(string str) { return str[0..<3]; }`, assigned above the `get_dir()` calls where the 2026-10-20 pass does not look): `help commands` listed `abandon.l` and `help telnet` found nothing; now `[0..<5]`. The mortal `telnet` with no argument raised `Bad argument 1 to sscanf() Expected: string Got: 0` (the bare-verb sweep: `A runtime error occurred`), and the usage line it meant to print came from `this_object()->help()`, a function no object defines: it tests `!args ||` now and prints `GetHelp()`; the administrators' `setreboot` called the same missing `help()` and went on without a `return`, it prints its syntax and returns now. Changed: `/daemon/help.lpc`, `/secure/cmds/players/telnet.lpc`, `/secure/cmds/admins/setreboot.lpc`.

## Creator and administrator commands with no argument, the A* padding (2026-10-21, KB 06 7.336, 7.338)

The creator / administrator verbs had never been run, only compiled. Swept as the seeded administrator (`play_sweep_lib.py SLUG --wiz --account fluffos:Mud@2026 --shapes one`), seven of them raised on the bare command: `areaclone` and `cryptogram` (`sscanf(0, ...)`), `pause` (`lower_case(0)`), `html` (`read_file(0)`), `encre` (`player_save_file()` runs before the argument is looked at and raises `Bad argument 1 to save_file()`), `resolve` and `wget` (the daemons `RESOLV_D->eventResolve(0)` and `WGET_D->eventGet(0)` run `sscanf(0, ...)` / `strsrch(0, ...)`). Each tests the argument first and prints its `GetHelp()`. The A* sefun's `find_path()` (the creator command `astar`) died with `(s)printf(): Null pad string specified` because it pads the map with `sprintf("%N'\27's", "")`, a pad string that has no display width in FluffOS; it pads with spaces and replaces them, and `astar` prints its demo route again. The sweep must skip `removeraces` (it empties the race table: every NPC created afterwards fails in its heart beat). Changed: `/secure/cmds/builders/areaclone.lpc`, `/cmds/creators/cryptogram.lpc`, `/secure/cmds/admins/pause.lpc`, `/cmds/creators/html.lpc`, `/secure/cmds/admins/encre.lpc`, `/cmds/creators/resolve.lpc`, `/secure/cmds/creators/wget.lpc`, `/secure/sefun/astar.lpc`.

## `add_action()` registrations of functions nobody defines, second round: objects behind a macro path or that the static scan cannot settle (2026-10-21, KB 06 §7.349)

The first round's static scan could not read objects that inherit through a macro path (a `#define ROOM STD_DIR "room/room"` whose body starts with another macro) or an inherit it could not resolve, and skipped them as `UNSURE`; the second round fixed the resolver, rescanned, and asked `function_exists()` of those objects in a running driver. An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 3 registrations in 2 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/secure/obj/machine.lpc` (`check_it`), `/secure/obj/memo.lpc` (`clean_memo`, `erase_memo`). Most frequent: `check_it` x1, `clean_memo` x1, `erase_memo` x1. 

## Combat probe with the seeded administrator (2026-10-22): clean

`scripts/play_combat_probe.py dshakkard --account ... --clone ...`: the administrator cloned `/domains/campus/npc/monty`, `/domains/Praxis/cemetery/mon/ghost4`, `/domains/Praxis/obj/mon/guard`, `/domains/default/npc/dummy`, `/domains/town/npc/orc`, `/shadows/drone` into its room and attacked each for 20 s (6 fights read): no driver line and no error text on the screen. (KB 08 §10.16)

## `new(MISSING)->move()` / `carry_object(MACRO(..))->wear()` chains guarded (2026-10-22, KB 06 §7.73 addendum)

A statement `new(PATH)->move(...);` / `carry_object(ARMOR_D("x"))->wear();` whose path names no file of this archive: `new()` answers 0 and `->move()` on it raises `Bad argument 1 to EFUN call_other()`. In `create()` the object never loads, in `reset()` every spawn below the first missing one is skipped on every reset. 2 statement(s) in 2 file(s) (`new`) are now `{ object new_ob = new(PATH); if (new_ob) new_ob->move(...); }` (`scripts/lpc_guard_carry_object.py --new`: the path is resolved with the macros the file itself sees, an ambiguous macro or a virtual-object path is left). Load check of the 2 changed files, HEAD vs tree: 2 load at HEAD, 2 load now (0 newly loading, 0 regress).

## Pointers `(: name :)` to functions the object never defines (2026-10-22, KB 06 §7.355)

A `(: name :)` in an `item_desc` / `inquiry` / `chat_msg_combat` names a function that neither the object, its headers nor its parents have a body for: it compiles, and the use raises `*Undefined lfun pointer called: name` (`look THING` / `ask NPC about TOPIC` fail on the spot, a combat or idle chat pointer fails inside the NPC's `chat()` and the rest of that heart beat is skipped). `scripts/lpc_scan_callout_targets.py --kinds=lfun`. 2 more function(s) stay missing (other 2): the prototype is there and the body is lost, or it was never written, and no sibling lib's copy of the file can be copied as it is (it lacks the function, needs helpers this lib does not have, or has another signature); nothing invented: `/secure/lib/net/ftp.lpc`:`eventCmdPass`, `/secure/lib/net/h_ftpd.lpc`:`eventCmdPass`.

## `log/` subdirectories nobody created: the logging `write_file()` / `log_file()` raises (2026-10-22, KB 06 §7.358)

The code of this lib writes logs into 2 subdirectories of `log/`: `log/harass` (`lib/interface.lpc`), `log/secure/log` (`secure/lib/connect.lpc`). Neither the archive, a `git clone` nor the site pack has them (no local boot wrote into them, so `gen_keep_dirs.py` never recorded them), and `write_file()` raises `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"` for a missing directory: the function that logs stops on that line and what came after it (the reward, the flag, the next step) never runs. This lib's `log_file()` is `write_file(LOG_DIR + file, text)` and raises the same error for a missing directory (measured). `log/harass`, `log/secure/log` are now in `scripts/wasm_keep_dirs.txt` (`scripts/lpc_keep_log_dirs.py`; the site and the pristine tree create the empty directories from it). Proof (`scripts/lpcc_eval.py`, an eval object under `/adm/daemons` or similar writes `/log/zzdirprobe/...`, fresh processes): the measured table in KB 06 §7.358.

## Bare wizard command with a 0 argument (2026-10-27, KB 06 §7.336 Also)

After the permission gate, the command still handed 0 to `sscanf` / `read_file` / `find_living`. `lpc_fix_bare_arg.py` adds `if (!arg)` (or `help(me)` / `GetHelp()`) before the first use. See this commit for the files touched in this lib.

## 深度功能测试（2026-11-03，trace 与 __TRACE__ 预定义）

FluffOS 编译器无条件预定义空的 `__TRACE__`（`lexer_utils.cc`），但没有 `trace()` efun。`#ifdef __TRACE__` 仍编译进 `trace(x)`，alone-scan 报 `Undefined function trace`。改为 `#if efun_defined(trace)`（命令体与 GetHelp）。同系 ds386 / dshakkard / brassring / riftsds。证明：HEAD FAIL；树 PASS。


## KB 06 §7.379 — 空信箱 save_letter（2026-11-10）

IIPS `save_letter` 空箱索引（KB 06 §7.379，2026-11-10）。

## `log/open keep（注册 currency 日志）`（2026-11-10，KB 06 §7.358）

与 dsIII 同型：`log_file("currency")` 被 sefun 改写到 `/log/open/currency`；缺目录会在 `eventCompleteChar` 中断注册。本轮为家族补 keep：`log/open`、`secure/log/intermud`、`tmp`。实测与 NOTES 见 dsIII。

## handbook `stat()` 四元组（2026-11-10，KB 06 §7.382）

与 ds386 同型：`BOOKS_D` `sizeof(statinfo) != 3` 跳过全部章节；handbook 先 `SetTitle` 后 `SetSource`。本轮已改 `books.lpc` + handbook 顺序。实测见 ds386。

## 深度功能测试（§10.7，2026-11-10，start room → town）

pristine + build-debug，port 40230（submodule-patch）。

- **流程**：名确认 → 年满 13 → 非读屏 → 密码×2 → 性别 → email → `pick human`（无技能槽，`SKILL_SELECTION` 未开）→ news → start room；`look`/`score`/`i`；`read index in handbook` 真章节；`enter town`；`quit`。
- 控制台无 `*Error` / Wrong permissions。本轮无新编程缺陷。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40230。`scripts/play_login.py`（port 49230）注册/连线并验证入世界与 `look`/`score`/`i`/`quit`，驱动 stdout 与 `log/` 均 0 错误/警告。本轮无新编程缺陷。

## 运行时缺目录修复（KB 06 §7.384，2026-11-15）

pristine + build-debug 实测发现，`config.h` 启用 `#define LOG_LOCAL_CHANS 1`，玩家发送频道消息（如 `newbie hello`）时 `/secure/daemon/chat.lpc` 的 `LogIt()` 写入 `/log/chan/newbie`，因 `scripts/wasm_keep_dirs.txt` 缺少 `log/chan` 与 `log/errors` 等目录，触发 `*Wrong permissions for opening file /log/chan/newbie for append. "No such file or directory"`（`master.lpc` 捕获后向终端双次输出 `A runtime error occurred.` 且驱动 stdout 无报错）。

已在 `scripts/wasm_keep_dirs.txt` 为本馆补齐 `log/archive`、`log/chan`、`log/chan/archive`、`log/errors`、`log/errors/archive`、`log/law/*`、`log/secure` 与 `secure/log/*`。修后 pristine + build-debug 重测 `newbie hello`：正常回显 `Testchan <newbie> hello`，`/log/chan/newbie` 正常落盘，`log/runtime` 与 `log/player_errors` 均为 0 字节。

## 2026-12-15 五轮深度联调与全量编译扫描（Wave 5，33/47）

- **实机联调**：`play_survey.py --relogin` 稳定入世界（`11` 步、`saved=2`、`in:0`）；`sweep` `201` 动词 `23` 项 `needed-escape`（含 `1` 处 `stuck-reconnect`，`0` console/`screen`/`closed`）；`combat` `0` 候选 `0` 异常；`walk` `1` 室 `2` 步 `0` 异常。
- **编译修复（`2` 份 `.lpc`）**：
  - `/secure/cmds/creators/trace.lpc`：将 `int x;` 移入 `#if efun_defined(trace)` 分支内，消除未使用局部变量警告。
  - `/domains/town/room/magic_guild.lpc`：去除第 `13` 行 `"\n";` 多余分号并补回第 `29` 行字符串末尾缺失的分号。
- **复核**：`lpc_warnings.py --list 3 dshakkard` 显示 `2,451` 份可编 / `6` 份报错（`5` 错误文件），有效警告 **`0`**（上述两文件均已无诊断）；`replace_program` `0` 处。
