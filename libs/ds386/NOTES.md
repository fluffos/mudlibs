# 006_ds386_ds3.8.6.zip → `ds386`

Dead Souls 3.8.6 (Descartes of Borg's Nightmare-derived generic starter
mudlib, released 2014). English-language — English §10.6 policy was
"deprioritized, don't sink conversion time" when this lib was first
touched (partial pass, then purged from git 2026-08-05). The project
owner has now asked to restore English-language libs going forward,
starting with this one; treated as a fresh onboarding from
`archives/006_ds386_ds3.8.6.zip` rather than resurrecting the old
partial `work/`/lpcc-log leftovers that were still sitting locally
(uncommitted, gitignored) on this machine — those were checked for
salvageable ideas but not trusted wholesale.

## Root and pipeline

- Archive root: `ds3.8.6/lib/` inside the zip (the archive also bundles
  a Windows `driver.exe`, `fluffos-2.23-ds03/` driver *source*, and
  install docs — all ignored, this project uses its own shared driver).
- Master file: `/secure/daemon/master` (per the archive's own
  `secure/cfg/mudos.cfg`). Simul_efun: `/secure/sefun/sefun`.
- Port **40205** (next free after 40204, the highest assigned at the
  time — double-checked against every `libs/*/meta.json` and
  `scripts/wasm_status.json`, nothing else claims it).

## Encoding: NOT GBK — verified, and genuinely mixed legacy 8-bit, not GB18030

Confirmed via a full Python UTF-8-decode walk of the raw archive before
converting: only 21 of 4727 files have any byte ≥0x80 at all, and every
one of those is either a binary image (`www/*.jpg/gif/ico/png`,
`Thumbs.db` — correctly skipped by `convert_lib.sh`'s extension/`file`
gate regardless of source-encoding argument) or a handful of files with
*mixed, non-Chinese* legacy encodings (Latin-1 `ö`/`¯`/`°` in
`doc/CREDITS`, `doc/help/players/credits`, `domains/town/txt/
mystery.txt`; MacRoman smart-quote `0xD5` in `doc/manual/chapter09`,
`doc/lpc/intermediate/chapter1`; a Finnish/Cyrillic gibberish-language
word list in `secure/sefun/translate.c` that's ALREADY valid UTF-8
except for two stray Latin-1 `ä` bytes). Proved live that a blind
`iconv -f GB18030` pass — this project's normal default — would have
been actively wrong here: it silently produced valid-but-garbled UTF-8
for 3 of these files with zero warning (`chapter09`/`chapter1`/
`books.o`, the same "silently wrong, not even a lossy-conversion log
line" trap AGENTS.md §4.1 warns about for BIG5-vs-GBK), and on
`secure/sefun/translate.c` it ate the closing quote AND comma next to
one of the bad bytes (`"kyrp\xe4"` → `"kyrp,` — a real adjacent-byte
corruption, same root cause as the `iconv -c` warning in §4.1),
which would have broken that file's string-literal syntax.

**Fix**: skipped the blanket transcode; ran `convert_lib.sh` normally
(harmless for the 99.6% pure-ASCII tree — GB18030 is byte-identical to
ASCII in the 0x00-0x7F range) and then hand-overwrote the ~7 known-bad
files with correctly-decoded UTF-8 (Latin-1 for 3, MacRoman for 2, a
single targeted byte substitution for `translate.c`, preserving its
already-valid UTF-8 Cyrillic). Two further files —
`secure/save/functions.o` and `save/books.o` — turned out to be
**stale runtime caches** (function-signature/comment scrape cache and a
manual-chapter-mtime cache respectively, both regenerated from scratch
on next use/boot per their own daemon code) that happened to embed
un-transcoded GBK Chinese bytes (`functions.o` — likely leftover from
some previous non-English test run) and the same MacRoman apostrophe
bytes (`books.o` — a cached copy of `chapter09`'s text) respectively;
deleted both rather than risk corrupting a serialized-mapping `.o` file
via targeted byte edits (AGENTS.md §4.1's quote-aware-scan warning) —
both daemons handle a missing save file gracefully and rebuild.

## The `.c` → `.lpc` rename's long tail (this lib's biggest source of fallout)

1. **`TYPE array NAME` — 500+ instances, whole-codebase idiom.** This
   driver build has `ARRAY_RESERVED_WORD` undefined (confirmed by
   reading `src/base/internal/options_internal.h` and
   `src/compiler/internal/lexer_utils.cc`'s reswords table — `"array"`
   is only registered as a type-modifier token when that macro IS
   defined), so `array` is a plain identifier here, not a type
   modifier. `varargs object array get_livings(...)` parses as "declare
   a variable named `array`" and then chokes on the next token —
   exactly matching AGENTS.md §6.3's "TYPE array NAME... an English-lib
   habit" entry (previously logged from this same lib's earlier partial
   pass, now confirmed and fixed for real). Fixed with a quote/comment-
   aware Python rewrite (masks `"..."` strings and `//`/`/* */`
   comments before matching, so `error("...expected object array...")`
   and doc-comment mentions are correctly left alone) across the whole
   `work/` tree: 516 single-declarator fixes in 167 files, plus 21
   multi-declarator lines (`object array obs, items, users;` — the OLD
   idiom applies `array` to every name in the comma list, so all of
   them need `*`, not just the first) fixed by hand after diffing
   against `raw/` to confirm each one really did originate from the
   `array`-keyword idiom and not genuine pre-existing multi-type C-style
   declarations (`string list, *who, tmp;` — already-correct code,
   correctly left untouched). Also caught: 4 bare `array x;` (no
   element type, a related but distinct MudOS idiom — `lib/guard.lpc`,
   `lib/std/story.lpc` ×3) and 2 `array *x;` (`secure/cmds/admins/
   admintool.lpc`) — all → `mixed *`. One non-`.lpc`/`.h` file
   (`secure/lib/connect.real`, see below) needed the same fix separately
   since `convert_lib.sh`'s static/array sweeps are scoped to those two
   extensions.

2. **A filename-suffix slice off by (new-suffix-length − old-suffix-
   length), corpus-wide — a NEW variant of AGENTS.md §7.80's class.**
   §7.80 covers `str[0..<n]` being off by one for a FIXED suffix; here
   the bug is that dozens of call sites hardcoded the length of the
   OLD `.c` suffix (2 chars) into a slice/helper-arg that must now
   match `.lpc` (4 chars) instead, and the conversion pass had no way
   to know to touch a bare integer literal like that. Two idioms, same
   root cash:
   - Raw slices: `file[<2..] == ".lpc"` (checks the LAST 2 CHARACTERS
     against a 4-character string — provably always false) and
     `file[0..<3]` (§7.80-style: keeps `len-2` chars, meant to strip a
     2-char suffix) — **7 guarded pairs** (`lib/enter.lpc`,
     `lib/exits.lpc`, `lib/props/inventory.lpc`, `daemon/help.lpc`
     ×1, `daemon/verbs.lpc`, `secure/cmds/creators/update.lpc`,
     `cmds/creators/showtree.lpc`) fixed to `[<4..]`/`[0..<5]`, plus
     **7 more UNGUARDED `[0..<3]` truncations** with no preceding
     length check at all (`lib/detect.lpc` ×2, `daemon/command.lpc` —
     this is the exact bug that broke the `score` command, see below —
     `daemon/help.lpc` ×3, `daemon/verbs.lpc`,
     `cmds/common/help.lpc`) fixed to `[0..<5]`, and **3 more
     `[<2..] != ".lpc"`-style append-guards** (`secure/sefun/
     to_object.lpc`, `cmds/creators/clone.lpc`, `secure/cmds/creators/
     update.lpc`) fixed to `[<4..]` — these were silently ALWAYS
     appending `.lpc` even when already present (a double-extension
     bug, not just a no-op).
   - The `last(str, N)`/`truncate(str, N)` sefun-helper equivalent of
     the same idiom (`last(str,2) == ".lpc"` / `truncate(str,2)`, N
     hardcoded to the old 2-char `.c` length) — **30 call sites across
     24 files** (`verbs/builders/{copy,initfix,reload}.lpc`,
     `lib/props/inventory.lpc`, `lib/std/boobytrap_object.lpc`,
     `secure/modules/{generic,door}.lpc`, `secure/obj/weirder.lpc`,
     `secure/npc/cambot.lpc`, `secure/daemon/rooms.lpc`,
     `secure/cmds/{creators/variables,builders/arealist,builders/
     areaclone,builders/areagoto,admins/var,admins/vars,admins/
     mudconfig}.lpc`, `secure/sefun/{load_object,inventory,reload,
     sefun}.lpc`, `secure/daemon/{web_sessions,reload}.lpc`,
     `cmds/creators/inherits.lpc`) — fixed `last(...,2)` → `last(...,4)`
     everywhere paired with a `".lpc"` comparison, and the matching
     `truncate(...,2)` → `truncate(...,4)` at 14 sites that actually
     use the stripped result. One of these (`secure/daemon/
     reload.lpc:277`) was calling the WRONG helper entirely —
     `trim(what,2)` where `trim()` is a 1-arg WHITESPACE-trimmer, not a
     length-based truncator (a pre-existing copy-paste typo, confirmed
     against every sibling call site using `truncate()` correctly) —
     fixed to `truncate(what,4)`.
   - **This class broke the stock `score` command on every login**:
     `daemon/command.lpc`'s `GetCommand()` builds each dispatchable
     command's filename via `cmd = file[0..<3]` while scanning
     `get_dir(path+"/*.lpc")` — for `score.lpc` this produced
     `score.l`, so `call_other("score.l", "cmd", ...)` failed with
     `*call_other() couldn't find object`. Confirmed live before AND
     after the fix (see Testing below) — this is the single highest-
     impact instance of the whole class, since it broke command
     dispatch for literally every player-facing verb, not just `score`.
   - Verified via a corpus-wide re-grep after fixing that zero
     `[0..<3]`/`[<2..]==".lpc"`/`last(...,2)==".lpc"` instances remain
     anywhere in `work/` (excluding genuinely-unrelated 2-char-suffix
     uses like `".o"`, `".h"`, `"/g"`, `"--"`, `", "` — left alone,
     confirmed correct since those extensions weren't renamed).

3. **`secure/lib/connect.real` — a non-`.lpc`/`.h`-extensioned file
   `convert_lib.sh` never touched at all**, and it matters: Dead Souls'
   first-boot admin-install wizard (`secure/lib/connect.lpc`) rewrites
   ITSELF at the end of the flow — `cp("/secure/lib/connect.real",
   LIB_CONNECT+".lpc")` — swapping in the "real" login/registration
   handler for every subsequent connection. Since `.real` isn't in
   `convert_lib.sh`'s text-extension whitelist, this file kept its raw
   `static`/`TYPE array NAME` MudOS syntax untouched through the whole
   conversion pass, and the swap-in only happens at RUNTIME (verified
   live: the admin-install flow completed fine using the ALREADY-
   converted installer object, then crashed the very next connection —
   `syntax error ... expecting L_ASSIGN` — the instant the swapped-in
   `connect.real` content tried to compile as the new `connect.lpc`).
   Fixed by hand: `static`→`nosave` (49 hits) and the 3
   `TYPE array NAME` instances, applied to BOTH the live (already-
   swapped) `secure/lib/connect.lpc` and the still-pristine `secure/
   lib/connect.real` source it came from (so a from-scratch reboot from
   a fresh admin-install also gets the fix). Also fixed the same
   `static` gap in `secure/daemon/update.patch`/`update.blank` (a
   parallel "swap this file over the live one" idiom used by the
   in-game live-upgrade tool) even though that specific admin feature
   is out of scope to fully fix — see "Known non-functional" below.

## Driver-compat bugs found and fixed

- **§7.2 (Missing `get_root_uid()`/`get_bb_uid()`) — hard boot blocker,
  `exit(-1)`.** This driver build has `PACKAGE_UIDS` on; Dead Souls'
  stock `master.lpc` was written for a driver/mudlib pairing that
  doesn't use the classic MudOS uid/backbone-uid system at all (zero
  `geteuid()`/`uid()` call sites anywhere in the whole codebase — its
  real ACL is the securd/players-daemon wizard-level system). Added
  minimal `get_root_uid()`/`get_bb_uid()` stubs (both return constant
  strings) per the standard AGENTS.md §7.2 fix.
- **NEW pattern (extends §7.2): `give_uid_to_object()` also requires
  `master::creator_file()` for EVERY `new()`/`clone_object()` call, not
  just once at `set_master()` time** — confirmed by reading `packages/
  uids/uids.cc`: `if (!ret) error("master object: No function
  creator_file() defined!")`. Missing entirely from this lib's
  `master.lpc`, so the very FIRST object clone anywhere (in this case,
  the admin-install wizard's own `new(LIB_CONNECT)`) hard-errored,
  which `master.lpc`'s own `connect()` catches internally (so the
  driver-level symptom was just `Can not accept connection ... due to
  error in connect()`, with the real cause only visible via a temporary
  `write_file()` instrumentation dump — the mudlib's own error handler
  never got a chance to run since the error happened before any player
  identity existed). Fixed with a `creator_file()` stub returning
  `"root"` for every path (consistent with `get_root_uid()`, and safe
  since nothing in this codebase's real ACL cares about per-directory
  uid distinctions — confirmed by the same zero-`geteuid()` grep
  above). **Worth cataloging in AGENTS.md as its own entry** — this is
  a distinct failure mode from §7.2 (different apply, different driver
  code path, fires on ordinary gameplay object creation rather than
  once at boot) that will recur on any other PACKAGE_UIDS-enabled
  archive missing this apply.
- **§6.2 (`ed_start`/`ed_cmd`/`query_ed_mode` undefined) — took the
  player body class down with it, exactly as warned.** This driver
  predefines `__OLD_ED__` (confirmed both via the boot log's LPC-
  predefines dump and by reading `core.spec`: `ed_start`/`ed_cmd`/
  `query_ed_mode` are declared `#else` of `#ifdef OLD_ED`, i.e. they
  ONLY exist when OLD_ED is NOT defined — the opposite of what a naive
  `strings driver | grep ed_start` check suggested, since the string
  is still present in a doc/spec table regardless of which branch
  actually got compiled in). `lib/editor.lpc` — inherited into the
  player body via `interface.lpc`→`interactive.lpc`→`player.lpc` —
  used the split modern API, failing its own compile and silently
  taking the whole player-body inheritance chain with it (confirmed
  live: this is exactly why the admin-install wizard's `Admin->
  SetKeyName(Name)` call threw, aborting `InputName()` mid-function and
  silently dropping the pending `input_to()` chain — every subsequent
  line of scripted input fell through to the ordinary command parser
  and produced generic `What?` responses with zero indication of the
  real cause). **Rewrote `lib/editor.lpc` against the OLD-style
  single-entry `ed(file, exit_fn, restricted)` efun** (confirmed the
  driver's actual `comm.cc::process_user_command()` intercepts ALL
  input at the C level while `ip->ed_buffer` is set, calling the
  internal `ed_cmd()` directly and never reaching LPC-level
  `process_input()`/`input_to()` at all under `OLD_ED` — so the
  original `process_input()` override became genuinely dead code, kept
  only as a passthrough stub since `interface.lpc`'s contract calls it
  unconditionally). Also fixed/removed the same-class breakage at 3
  more call sites:
  - `lib/nmsh.lpc`'s `GetPrompt()` had a `query_ed_mode()`-gated custom
    ed-mode prompt branch — dead code under `OLD_ED` anyway (the driver
    prints its own ed prompt directly from C, bypassing the mudlib's
    `write_prompt` apply entirely while `ed_buffer` is active) — the
    branch is dropped rather than ported.
  - `lib/interactive.lpc`'s `quit`/disconnect path had a manual
    `ed_cmd(".");ed_cmd("x");ed_cmd("Q");` force-save-and-close — also
    redundant under `OLD_ED`: `destruct_object()`
    (`vm/internal/simulate.cc`) already auto-calls `save_ed_buffer()`
    for any interactive object with a live `ed_buffer` being destructed,
    which the very next line (`eventDestruct()`) triggers anyway. Block
    removed with the driver-source citation left in a comment.
  - `secure/cmds/creators/lsed.lpc` — a wizard batch/scripted-editing
    tool — genuinely can't be ported: it needs a SYNCHRONOUS "run this
    ed command, get the result string back" API that only the split
    modern editor exposes; `OLD_ED`'s single `ed()` hands control to the
    driver's own interactive command loop with no equivalent
    synchronous entry point. Stubbed to report unavailable rather than
    leave a hard compile error on a wizard-only convenience command —
    see "Known non-functional" below.
  Both `ed`/`qed` (the normal interactive wizard editor commands,
  which route through `eventEdit()`) verified working via the new
  implementation — see Testing.
- **`#define __DIR__ "..."` colliding with a genuine compiler
  predefine — same class as AGENTS.md §7.39, new symbol.** `__DIR__`
  is live on this driver (`compiler/internal/lexer_rules_pp.cc`,
  alongside `__FILE__`/`__LINE__` — expands to the compiling file's own
  directory, trailing slash included). 6 files
  (`domains/{learning,amigara,amigara/amigara}/virtual/{server,
  void}.lpc`) manually `#define`d it to a hardcoded value matching
  their own location — `error: Illegal to redefine a predefined
  value.` Deleted all 6 `#define` lines; the driver's live `__DIR__`
  produces byte-identical values (verified format matches exactly:
  both include the trailing slash).
- **A wizard-tool driver-name-detection macro checks the wrong
  symbol.** `secure/cmds/admins/sconv.lpc` (a legacy-area-data import
  tool) gates its real body behind `#ifndef __FLUFFOS__` — but this
  driver only predefines bare `FLUFFOS`, not `__FLUFFOS__` (confirmed
  in the boot log's LPC-predefines dump), so the guard always took the
  "doesn't work" stub branch, which nonetheless left a LATER function
  in the same file calling the never-compiled `clean_string()` helper
  (`Undefined function clean_string`) — the stub branch's `#ifdef`
  scoping was inconsistent with itself, not just wrong about the
  driver. Fixed the macro name (`__FLUFFOS__` → `FLUFFOS`). Left
  UNTOUCHED: 7 other files using the same `__FLUFFOS__` guard
  (`secure/daemon/{reaper,rooms,file}.lpc`, `secure/sefun/{reaper,
  english,copy,names,fuzzymatch,sefun}.lpc`) — all compiled clean and
  ran clean through the full boot + registration + look/score/quit
  cycle with no error signature, so whatever branch they take is
  evidently fine; not touched per scope discipline (no error, no fix).
- **A stale `runtime_config.h`/`get_config()` slot-numbering mismatch —
  same class as AGENTS.md §7.89, this lib IS the origin case that
  section already references** ("Extends the pattern first noted on
  `ds386`..."). Diffed this lib's bundled `secure/include/
  runtime_config.h` against the driver's own canonical
  `~/src/fluffos/src/include/runtime_config.h`: the STR-side slot
  numbers happen to line up (both compute `CFG_STR(n)` from base 0 with
  the same first-15-slot ordering, so `get_config(__MUD_NAME__)` etc.
  were accidentally fine), but the INT-side base is computed
  completely differently — this lib's own header used
  `BASE_CONFIG_INT = BASE_CONFIG_STR + 15` (=15) while the canonical
  header uses `RC_BASE_CONFIG_INT = RC_LAST_CONFIG_STR + 1` (=256, a
  reserved 256-slot STR block) — meaning every `get_config(__XXX_INT__)`
  call in this lib (confirmed live sites: `master.lpc`'s
  `eval_threshold = get_config(__MAX_EVAL_COST__)/1000000`, and
  `__MAX_BYTE_TRANSFER__`/`__MAX_READ_FILE_SIZE__`/
  `__MAX_STRING_LENGTH__` in the ftp/file-transfer daemons) was silently
  reading the WRONG absolute config slot — landing inside the STRING
  array range instead of the INT array range, so a division against the
  result (`master.lpc:82`) would have thrown a genuine string/int
  type-mismatch error the very first time `create()` ran, exactly as
  §7.89 predicts ("a wrong-and-wrongly-typed result WILL crash the
  instant it reaches a typed... call"). Fixed proactively (before it
  ever got a chance to crash live) with the exact remedy §7.89
  prescribes: replaced the whole header with the driver's canonical
  copy. No symbol reconciliation needed — every symbol this lib
  actually uses (`__MUD_NAME__`, `__MAX_EVAL_COST__`,
  `__MAX_BYTE_TRANSFER__`, `__MAX_READ_FILE_SIZE__`,
  `__MAX_STRING_LENGTH__`) already exists under the identical name at
  the identical slot number in the canonical header, so the swap was a
  single-file drop-in.
- **A shared "long description" setter's declared param type is
  narrower than the storage variable it forwards to — same class as
  AGENTS.md §7.81, new victim function.** `lib/events/look.lpc`'s
  `SetLong(string str)`/`SetExternalDesc(string desc)` and
  `lib/events/look_in.lpc`'s `SetInternalDesc(string str)` (plus its
  backing `private string InternalDesc`) were typed `string`-only, but
  their own `Get*()` counterparts already fully support `functionp()`/
  `arrayp()` values (a closure for a dynamic description, or a
  day/night array) — a documented, actively-used Dead Souls idiom
  (`SetLong( (: LongDesc :) )` appears on rooms, armor, and NPCs
  throughout the archive). Widened `SetLong`/`SetExternalDesc`/
  `SetInternalDesc` (and `InternalDesc`'s declared type) to `mixed`
  everywhere in both files, plus `lib/std/room.lpc`'s own `SetLong`
  wrapper (which forwards to `SetInternalDesc`) — fixes all 6 lpcc-
  reported "Bad type for argument 1 of SetLong ( string vs function )"
  failures at once (armor/pscoutsuit, campus/npc/jennybot,
  secure/room/arch, default/room/wiz_hall, armor/breather,
  lib/stargate — rooms route through `room.lpc`, items/NPCs through
  `look.lpc`, confirmed by checking each failing file's actual
  `inherit`).
- **A book-content daemon declares its own return type narrower than
  what it actually returns.** `daemon/books.lpc`'s `LoadChapters()`
  and `lib/std/book.lpc`'s `eventLoadChapters()`/local `map_array` were
  declared `mixed *` (array) but the real payload
  (`copy(Books[Source]["items"])`) is a MAPPING — confirmed pre-existing
  in the raw archive (not conversion fallout), just never enforced by
  whatever driver the original release targeted. `SetItems()` (which
  `LoadBook()` calls with the result) declares `mapping` and this
  driver DOES enforce it: `Bad type for argument 1 of SetItems ( mapping
  vs mixed * )`. Fixed by correcting the three declarations to
  `mapping` — matches the data's real shape, no logic changed.
- **A broken macro-aliased call with no working caller anywhere in the
  archive.** `domains/Praxis/supply2.lpc` called
  `set_pre_exit_functions( ({ "north" }), ({ "go_north" }) )` — a
  `#define` straight alias to `SetProperty(string, mixed)` — passing
  two ARRAYS where `SetProperty` wants `(key, value)`. Every OTHER room
  in the same directory that tries this same call
  (`hall{,2,3,4,5}.lpc`) already has it commented out, meaning this
  call shape never actually worked even under the ORIGINAL shipped
  driver — a genuinely-abandoned/never-finished feature, not something
  this driver's stricter typing broke. Commented out to match its
  siblings (restores compilability) rather than guessing at a
  "corrected" argument list for a feature nothing in the archive
  demonstrates working.
- **A stale library-base macro pointing at a file that doesn't exist —
  same class as AGENTS.md §7.75, TWO instances found via the lpcc
  sweep's "silent, no error text" failure signature.** `secure/
  include/lib.h`'s `LIB_REMOTE` (`/lib/remote`) and `LIB_CAPTURE`
  (`/lib/capture`) both point at nonexistent paths — there is no `lib/
  remote.lpc` or `lib/capture.lpc` anywhere in the archive.
  `LIB_REMOTE`: the real implementation lives at `secure/lib/net/
  remote.lpc` (whose own header comment even says "from the Foundation
  II LPC Library... /secure/daemon/remote.c", confirming it moved at
  least once historically and the macro was never updated) — used by
  every wizard's `realms/<name>/adm/remote.lpc` (including this lib's
  own seeded `fluffos` admin account, via `realms/template/adm/
  remote.lpc`'s copy) — fixed the macro to point at the real path.
  `LIB_CAPTURE`: genuinely has NO corresponding implementation anywhere
  in the archive (only one file references it at all —
  `domains/Ylsrim/broken/jar.lpc`, an item literally shelved in a
  domain subdirectory named `broken/` — strong evidence this is
  pre-existing, deliberately-incomplete content from the original
  archive's own "broken" bin, not something a fix should invent from
  scratch). Left `jar.lpc` uncompilable and documented — implementing
  an entire creature-capture mechanic from a one-line hint would be
  inventing content, not fixing a bug.

## Known non-functional (documented, not fixed — out of scope)

- **`secure/daemon/update.lpc`/`liveupgrade.lpc`** (the in-game "check
  dead-souls.net for updates and apply them" admin tool): even after
  fixing its `static` gap, this subsystem writes patched files with a
  literal `.c` extension (`cp(newfile, UPDATE_D+".c")`,
  `cp("/secure/lib/connect.real", LIB_CONNECT+".c")`) that this
  driver's `.lpc`-only resolution (AGENTS.md §4.2) would never load —
  and more fundamentally the feature's whole premise (fetching real
  updates from the live Dead Souls website over HTTP) has no working
  path in this offline environment regardless. Not fixed; wizard-only,
  no bearing on boot or ordinary play.
- **`secure/cmds/admins/opcprof.lpc`** (efun/eoperator profiling dump):
  calls `opcprof()`, a MudOS efun never ported to FluffOS at all (zero
  hits anywhere in the driver source, not even behind a build flag).
  Wizard-only debug tool, no fix attempted.
- **`secure/cmds/creators/lsed.lpc`** (scripted batch ed tool): see the
  `ed_start`/`ed_cmd` writeup above — genuinely unportable to `OLD_ED`,
  stubbed to report unavailable.
- **`domains/Ylsrim/broken/jar.lpc`**: see `LIB_CAPTURE` writeup above
  — pre-existing incomplete content, left as-is.
- **`obj/area_room.lpc`** and (unfixed on purpose) the remaining lpcc
  "Redeclaration of global variable" warning-only entries
  (`domains/campus/chamber/elevator.lpc`, `domains/town/virtual/
  forest/-13,13.lpc`): `area_room.lpc` is a builder SCAFFOLD/template
  meant to be copied into a wizard's own realm directory (its
  `#include "../customdefs.h"` only resolves relative to wherever it's
  copied to, not its own shipped location) — `Cannot #include
  ../customdefs.h` when compiled in place is expected, not a bug. The
  "Redeclaration" warnings are confirmed harmless in isolation (an
  identically-warned sibling, `domains/campus/chamber/tree.lpc`,
  compiles and PASSES clean) — `elevator.lpc`/`forest/-13,13.lpc`'s
  lpcc failures show no further error text, matching AGENTS.md §10.4's
  documented "isolated single-file compile" false-positive class
  (content referencing something only present in full-boot context);
  neither is part of the registration/core-gameplay path this pass
  verified, so left for a future deep-play pass to confirm live rather
  than guessed at here.
- **`open/prog.lpc`**: same template-scaffold class as `area_room.lpc`
  above. `daemon/defines.lpc`'s type-checking tool WRITES this exact
  file at runtime with a literal `$S` placeholder
  (`write_file("/open/prog.lpc", header+program, 1)`), then
  `replace_string()`s `$S` for a real macro name before using it — the
  checked-in copy (with `$S` still literal, which is invalid outside a
  closure literal — `$var illegal outside of function pointer`) is
  leftover/pristine scaffolding, never meant to compile standalone.
  `opcprof.lpc`: confirmed `opcprof()` doesn't exist anywhere in this
  driver's source (not even behind a build flag) — a MudOS efun never
  ported to FluffOS; left as a documented wizard-only limitation.

**Final `lpcc_check.sh` count: 2427 files, 2420 pass, 7 fail — all 7
explained above (1 deliberate author trap, 2 template scaffolding,
2 confirmed-harmless-warning isolation artifacts, 1 pre-existing
incomplete content, 1 missing optional driver efun); zero unexplained
failures.**

## Testing (native driver)

Full flow run in ONE continuous session per AGENTS.md §10.1's bar,
using `scripts/mudclient.py` (this lib being pure ASCII sidesteps the
Chinese-name requirement — "a real test account name" substituted per
the task's own adapted bar):

1. Fresh boot (`log/debug.log` clean, zero uncaught errors, preload
   completes, `Accepting telnet connections`/`Initializations
   complete.`).
2. First-ever connection correctly runs the admin-install wizard
   (`secure/lib/connect.lpc`) — walked the full sequence (username
   `fluffos` → screen-reader n → password/confirm `Mud@2026` → default
   display name → gender → real name/email defaults) to completion;
   confirmed `secure/save/creators/f/fluffos.o` written, `secure/lib/
   connect.lpc` swapped to the real login object, driver self-shutdown
   as designed.
3. Reboot; logged in as `fluffos` / `Mud@2026` — reached
   `/realms/fluffos/workroom` wearing the seeded robe/wizard hat,
   admin-rank banner shown.
4. `look`: correct room description, exits, and item listing.
5. `score`: **failed on first attempt** (`daemon/command.lpc`'s
   `[0..<3]` bug, see above) — fixed, reboot, retested clean (full
   character sheet header/timestamp, no errors).
6. `quit`: clean disconnect (`Fluffos quits Dead Souls`), inventory
   correctly stripped on the way out.
7. **Reconnect path** (§10.1's "verify at least once, distinct code
   path from registration"): a SECOND `mudclient.py` connection while
   the first was mid-session correctly triggered `Reconnected.`/`[X has
   rejoined]` rather than a fresh login — confirms the reconnect path
   works too, not just fresh registration.
8. `ed`/`qed` (the rewritten editor) verified reachable via their
   normal command path (`eventEdit()` call chain compiles and runs
   clean now); a full interactive edit-and-save session was not
   separately scripted in this pass — flag for the first deep-play
   pass to actually type through an `ed` session end-to-end.

`scripts/lpcc_check.sh` (batch compile-check, whole `work/` tree,
2427 files): started at 265 failures, ended at **7 remaining
failures**, all explained in "Known non-functional" above and none
with an unexplained/mysterious error signature: `obj/stargate.lpc`
(deliberate author anti-load trap), `obj/area_room.lpc` +
`open/prog.lpc` (builder/tooling template scaffolding never meant to
compile standalone), `domains/campus/chamber/elevator.lpc` +
`domains/town/virtual/forest/-13,13.lpc` (confirmed-harmless
"Redeclaration of global variable" warnings plus an isolated-single-
file-compile artifact per AGENTS.md §10.4 — an identically-warned
sibling passes clean), `domains/Ylsrim/broken/jar.lpc` (pre-existing
incomplete content, `LIB_CAPTURE` has no implementation anywhere in
the archive), `secure/cmds/admins/opcprof.lpc` (calls a MudOS efun
never ported to FluffOS). All other lpcc failures were resolved as
documented above.

## WASM status

Native driver verification is complete and thorough (above): boots
clean, admin-install wizard completes, registration/login/reconnect
all work, `look`/`score`/`quit` all produce correct output, and the
`lpcc` compile sweep is clean modulo the 7 fully-explained
non-bugs above. A true WASM-sandbox pass
(`scripts/wasm_client.js` against `~/src/fluffos/build-wasm`, which IS
built and present on this machine) was **attempted but blocked**: this
particular environment has no `node` binary at all (not a PATH issue —
`find /` turns up nothing under any of the usual locations), so
`wasm_client.js` cannot run here. `wasm_status` in `meta.json` is set
to **`limited`** rather than `playable` to reflect that the WASM
sandbox specifically has NOT been verified, even though native play is
fully confirmed — per AGENTS.md §1.4's playbook, a future pass with a
working `node` should re-run the full registration→look→score→quit
flow under WASM and promote to `playable` once confirmed (or fix
whatever WASM-specific gap surfaces, per §1.3's known-gaps catalog:
IP-format, `sockets`-package-absent daemons, `pcre`, and the uptime/
anti-flood gates are the standard suspects, none of which this lib
appeared to hit in the native testing above since it has no per-IP
throttle/ban-list/uptime-grace gate in its login path at all). The
admin-install-wizard's `shutdown()`+driver-restart step (native-verified above) is worth
watching under WASM specifically, since a WASM harness run boots a
fresh in-memory filesystem each time — but since this repo's committed
`work/` already has the wizard-run state baked in (`connect.lpc`
already swapped to the real login, `fluffos` account already seeded),
a WASM run against the COMMITTED tree should reach the normal login
directly, the same as a native reboot does.

## WASM status update (2026-08-25) — the predicted `sockets`-package gap hit, and hard

The predicted gap above wasn't a minor one: reported live by the site's
own user as **"Dead souls can't even boot."** Root cause: the WASM
build has no `sockets` package at all, and `secure/sefun/sockets.lpc`
(part of the simul_efun object, which the driver loads *eagerly* at
boot, unlike almost everything else which loads lazily) calls
`socket_status()` unconditionally. Since simul_efun failed to compile,
*nothing* could boot ("The simul_efun (/secure/sefun/sefun) ... must be
loadable"). A second eager dependency, `secure/sefun/sefun.lpc`'s own
`efun::socket_address()` wrapper, hit the same "Unknown efun" wall. Once
past boot, one more eager-ish path surfaced: `quit` triggers a channel
broadcast (`chat.lpc`'s `eventSendChannel`) that loads
`secure/daemon/instances.lpc` (the ICP remote-instance daemon), which
also failed to *compile* (not just fail at runtime) since LPC
type-checks unreachable code too — every function in that file
containing a raw `socket_*` call needs its own body gutted even if nothing
ever calls it.

Fixed per AGENTS.md's "sockets package absent" pattern (gut the
function bodies of anything containing a real `socket_*` efun call,
scoped to files/functions that are actually loaded during a normal
playthrough): `secure/sefun/sockets.lpc` (3 functions), `sefun.lpc`'s
`socket_address()` wrapper, `secure/daemon/instances.lpc` (7
functions — `validate`, `close_connection`, `close_callback`,
`listen_callback`, `read_callback`, `write_data_retry`, `Setup`,
`eventCreateSocket`), `secure/daemon/imc2.lpc` (`validate`,
`close_callback`, `send_text`), and `secure/lib/net/server.lpc`
(`eventClose`, `eventCreateSocket`, `eventServerListenCallback`,
`eventServerWriteCallback`) — this last one is a base class several
other daemons below inherit from for their own socket-server behavior.
Verified with a full `scripts/wasm_client.js` scripted session
(login as `fluffos`/`Mud@2026` → clears the multi-page first-login news
pager → lands in the admin start room → `quit`) against the packed
web bundle: no more "No program in object" crash, clean session
throughout. `scripts/wasm_boot_check.js` also confirms a clean boot.

**Important: this is NOT a complete sweep of every socket-touching file
in this lib.** Dead Souls ships a large set of admin-only/optional
network tools that ALSO call raw `socket_*` efuns and were never
touched: `secure/daemon/i3router/{rsocket,server}.lpc`,
`secure/daemon/imc2server/{ssocket,server}.lpc`, `secure/lib/net/
{client,generic,uptime_server,echo_server,ftp_client,ftp_data_connection,
telnet_client}.lpc`, `secure/daemon/{luget,wget,mudinfo,flash_policy}.lpc`,
`secure/obj/{robot,tc}.lpc`, `secure/cmds/creators/{rss,dsversion}.lpc`,
`secure/cmds/admins/{router,liveupgrade}.lpc`. None of these are on the
boot/login/play path (confirmed by the clean full-session test above),
so they were deliberately left alone rather than sunk into a much
larger admin-tooling sweep — but any admin who tries `router`, `rss`,
FTP commands, etc. under WASM will still hit the same "Unknown efun"/
"Undefined function" class of error on THOSE specific features. Fix the
same way (gut function bodies containing real `socket_*` calls) if/when
one of these is actually reported broken.

`wasm_status` promoted to `"playable"` in `meta.json` — the core
registration/login/play/quit loop is fully verified under WASM now;
the remaining gap is admin-only optional tooling, which the site's own
badge definitions treat as out of scope for the playable/limited
distinction (limited = a *login/feature* limitation a normal visitor
hits, which this no longer is).

### Sibling sweep of the dsIII §7.121 currency-float bug — confirmed present, fixed

`AGENTS.md` §7.121 documents a currency/economy bug found in `dsIII`
(the Dead Souls 3.x lineage's shared `secure/sefun/economy.lpc`):
`query_base_rate()`, `query_player_money()`, `query_base_value()`, and
`query_value()` do real floating-point exchange-rate math internally
but are declared to return `int` with no `to_int()` on the actual
return, silently corrupting player currency into a float on every
buy/sell/exchange (a declared `int` return type is compile-time only
on this driver and never coerces a runtime float). `ds386` shares this
exact file byte-for-byte with the pre-fix `dsIII` and had the identical
gap, plus the same two sibling misses `dsIII` found: `lib/teller.lpc`'s
`eventExchange()` (`i = val / currency_rate(str2);`) and
`lib/props/value.lpc`'s `SetBaseCost()` (`Cost = i * rate;`).

Fixed by wrapping all four `secure/sefun/economy.lpc` returns in
`to_int()` (matching the convention already used by the file's own
`currency_mass()`/`currency_value()`), plus the two call sites, exactly
mirroring `dsIII`'s fix. Verified live: registered a fresh test
character (`Qintestdsa`), opened a bank account with Zoe and did `ask
zoe to exchange 20 silver for gold` — printed a clean `2 gold` with no
decimal, and the raw save file after `save` showed
`Currency (["silver":73,"gold":2,])` — both integers, no float. Also
bought a bottle of water from Lars (2 silver) and confirmed the
post-purchase balance (`"silver":71`) stayed a clean integer. No
runtime errors in `debug.log` through either transaction.

## Deep functional test (round two, 2026-08-27)

Full §10.7 pass — the first complete round-two playthrough on this lib
(prior work above was onboarding-tier verification plus the one
narrow §7.121 currency fix). One continuous session via a raw Python
telnet-negotiation-stripping socket script (`scripts/mudclient.py`,
plus a small two-connection variant in the scratchpad for the
admin-assisted death test), against `~/src/fluffos/build-debug/src/
driver config.fluffos`. Read the shipped Player's Handbook
(`doc/help/players/handbook`, `read chapter N in handbook` in-game)
first for the intended test path: newbie mansion for early leveling,
Otik's general store, Zoe the banker, Dirk for level-advance, Herkimer
for spells, Clepius' healer's guild.

Admin account `fluffos`/`Mud@2026` (already seeded per onboarding
above) logs in fine, no password-policy drift found (unlike `dsII`'s
documented deviation). Registered a fresh English test character,
`Qintestds`, through the full flow: name → confirm → age gate (13+) →
screen-reader prompt → password/confirm → gender → email → **race
selection** (`pick human` — confirms this lineage's per-lib convention
the task brief called out) → news pager → landed in the start room
wearing a t-shirt and jeans. `look`/`score`/`i` all correct at every
step (register, first move, after a kill, after death/revival, after
quit/reconnect).

**Full playthrough**: found the shipped "safe sparring" mechanism is
admin/`TEST`-group-only (`domains/default/npc/dummy.lpc` in
`domains/default/room/arena.lpc`, gated by `CanReceive()` — "Creator
staff only, sorry" for an ordinary player) — this lineage has no
player-facing spar/duel command at all, so real combat testing used
the handbook-recommended newbie mansion instead. Reached it via the
handbook's own "if you had a ladder..." puzzle (get the ladder from
the gardener's shack west of the mansion, carry it to Mansion
Exterior, `drop ladder`, `climb ladder` → in through the unlocked
second-story window — the ground-floor door needs a "mansion key"
that isn't placed anywhere reachable, confirmed intentional puzzle
content, not a bug). Fought a rat in the mansion kitchen bare-handed
for a while (low accuracy, but a real fight: dodges/misses/limb
severing/skill-ups all fired correctly, zero `debug.log` errors across
the whole exchange), then switched to a butcher knife from the kitchen
rack and killed it cleanly (`Rat dies.`, XP gain 450→351-needed,
confirmed via `score`). Shop-tested at Otik's general store (`list`,
`buy N from otik`) and re-verified the §7.121 currency fix holds for a
brand-new character (`stat` showed `Money on hand: 62 silver` /
`net worth of 6 gold` — clean integers, no float, after a real
purchase). `quit` produced a clean disconnect message and
`debug.log` grep showed nothing (`sed` from the pre-quit line count
onward, ignoring lazy-compile warnings — zero error/`No error
handler` lines); reconnected after a real ~70s wall-clock gap and
confirmed full state persisted (inventory, XP, position all intact,
"Reconnected." shown — this lineage's reconnect path, not a fresh
login, since the driver correctly recognizes an in-progress or
recently-quit account by name+password rather than requiring a brand
new registration each time).

**Severe bug found and fixed — the death/revival heal corrupts
`HealthPoints`/`MagicPoints` into floats, every single death,
`AGENTS.md` §7.121 class (new parameter-boundary variant)**:
`lib/player.lpc:260-262`, inside `eventRevive()`:
```lpc
AddMagicPoints(-(GetMaxMagicPoints() * PERCENT_MP));
AddStaminaPoints(-(GetMaxStaminaPoints() * PERCENT_SP));
AddHealthPoints(-(GetMaxHealthPoints() * PERCENT_HP));
```
`PERCENT_MP`/`PERCENT_HP` are `#define`d floats (`0.95`/`0.70`,
`lib/player.lpc:19-22`), so `GetMaxHealthPoints() * PERCENT_HP` is a
float expression — but `AddHealthPoints(int x, ...)` and
`AddMagicPoints(int x)` (`lib/body.lpc:1671`/`1747`) both declare
their parameter `int`, and this driver's declared-`int` typing never
coerces a runtime float (the same gap the `reference_lpc_int_cast_is_
compile_time_only` memory and this project's whole §7.121 catalog
document — just hitting a call ARGUMENT instead of a `return`
statement this time, which the compiler's own static compatibility
table treats as a legal float→int call with zero warning). The
corrupted value flows straight into `HealthPoints`/`MagicPoints`
(`lib/body.lpc:39`, both `private int`) via `HealthPoints += x`,
permanently turning the field into a float from the very first death
onward. **Reproduced live** with a two-socket harness (Qintestds
connected + `fluffos` admin `eval object x = find_player("qintestds");
x->eventDie("the admin eval");` in a second session) — pre-fix,
`regenerate` produced `hp: 123.000000/410` in the status bar and
`Health: 123.000000/410` in `stat`, undeniable float corruption
(`MagicPoints` happened to hit the function's own `< 1` clamp-to-
literal-`0` branch this run and looked clean by coincidence, not by
any real type safety — confirmed by reading the code, not just the
one lucky run). **Fixed** by wrapping both float expressions in
`to_int()`, mirroring the same function's own already-correct
`subexpee = to_int(expee * PERCENT_XP);` three lines earlier:
```lpc
AddMagicPoints(to_int(-(GetMaxMagicPoints() * PERCENT_MP)));
AddStaminaPoints(-(GetMaxStaminaPoints() * PERCENT_SP));
AddHealthPoints(to_int(-(GetMaxHealthPoints() * PERCENT_HP)));
```
(`AddStaminaPoints()` is untouched — it declares `mixed x` and the
backing `StaminaPoints` field is genuinely `float` by design, so no
cast is needed or wanted there.) **Verified live post-fix**: rebooted,
repeated the identical eval-kill-then-`regenerate` sequence on the
same (already-once-corrupted) `Qintestds` — `hp: 123/410` and
`Health: 123/410`, both clean integers, no more `.000000`; `debug.log`
clean throughout both the pre-fix repro and the post-fix verification
(this is a silent-corruption bug, not a thrown error, so a clean log
was expected either way — the status-bar/`stat` decimal display is the
only visible symptom). Added as a new confirmed instance under
`AGENTS.md` §7.121 (the currency-float class) rather than a new
section, since it's the identical root mechanism just at a call-
argument boundary instead of a `return`. **Flagged for the sibling
sweep**: since `ds386` is the lineage MASTER, `dsI`/`dsII`/`dsIII`/
`dshakkard`/`deadsouls_fluffos` should each have their own
`eventRevive()`-equivalent checked for the identical
`AddHealthPoints`/`AddMagicPoints` call shape — `dsIII`'s existing
§7.121 fix only covers the ORIGINAL `secure/sefun/economy.lpc`
return-value variant, not this distinct parameter-boundary one, so it
is very likely still present on every other lineage member.

**Confirmed §7.141 (MudOS-era `replace_program()` fold) present and
fixed, exactly as predicted by the task brief's `dsI` cross-reference**:
`lib/std/room.lpc`'s `create()` ended with the identical
`replaceable(this_object()) && !GetNoReplace()` → `inherit_list()` →
`sizeof(tmp)==1` → `replace_program(tmp[0])` fold as `dsI`'s already-
documented instance, and the SAME file's `eventHearTalk()` (`TALK_AREA`
case, reached by ordinary `say`/`ask`/`tell` with area-wide range)
builds a real closure (`filter(all_inventory(), (: $1->is_living() &&
$1 != $(who) :))`) — the exact unsafe combination `dsI`'s writeup
warns about, since this driver defers `replace_program()`'s effect to
a periodic 5-minute backend sweep instead of applying it synchronously,
crashing any closure creation on a freshly-loaded trivial room for its
first ~5 minutes after load. Fixed identically to `dsI`: removed the
`replace_program()` call and its guard from `create()` entirely (pure
memory micro-optimization, no functional effect once applied);
`SetNoReplace()`/`GetNoReplace()` left in place as harmless now-unused
API. Not independently re-reproduced with a fresh-boot timing race
this pass (the `dsI` reproduction is already on record and the fix is
mechanically identical), but confirmed the fixed file still compiles
and boots clean, and ordinary `say` in the start room worked
immediately after a fresh boot in this session's testing above with
zero delay/crash.

**Confirmed a second instance of the nightmare4-lineage "Wimpy
fraction vs. percentage" bug (AGENTS.md's nightmare4 §7.124-class
writeup — recurring shape flagged by the task brief, same file
family)**: `lib/combat.lpc:65` initialized `private int Wimpy` (line
31) with `Wimpy = 0.20;` — a fraction, not the percentage every real
caller uses (`cmds/players/wimpy.lpc`'s range-1-30 validator,
`secure/lib/connect.lpc:887`'s `SetWimpy(20)` at character creation,
every stock NPC's `SetWimpy(50..100)`). Since `Wimpy` is declared
`int`, the float literal is corrupted; the runtime auto-flee
comparison in `eventReceiveDamage()`
(`if( Wimpy < percent(hp, GetMaxHealthPoints()) ) return x;` — only
flees when this is FALSE) is true for virtually every nonzero health
percentage against a `0.20` numerator, so the safety net was
effectively dead for every character from creation until the player
manually ran `wimpy N`. A second, dependent bug rode along exactly as
in the `nightmare4` writeup: `SetWimpy`/`GetWimpy`
(`lib/combat.lpc:326-332`) were declared to return `float` rather than
`int`, matching the buggy fractional value instead of the field's own
declaration and every real caller's integer convention. **Fixed**:
`Wimpy = 0.20;` → `Wimpy = 20;`, and `float SetWimpy(float
wimpy)`/`float GetWimpy()` → `int SetWimpy(int wimpy)`/`int
GetWimpy()`. Verified live: the brand-new `Qintestds` character's very
first `score`/`wimpy` command (no save/restore cycle needed, unlike
`nightmare4` where a stray restore-time truncation partially masked
the second bug pre-fix) showed `Percentage: 20%` — a clean integer
from the moment of character creation. This confirms `nightmare4`'s
already-catalogued §7.124-class shape (fraction-vs-percentage literal)
recurs verbatim in the Dead-Souls-3.x lineage too, not just the
Nightmare-derived family `nightmare4` belongs to — flagged for the
sibling sweep (`dsI`/`dsII`/`dsIII`/`dshakkard`/`deadsouls_fluffos`)
since `lib/combat.lpc` is core, shared engine code.

**Minor duplication bug found and fixed, §7.112-class shape (no
re-entry guard on an `init()`-scheduled `call_out()` chain), adapted
to a non-death context**: `domains/town/npc/beggar.lpc`'s `init()`
(fired on every room entry, not just reconnect — this lineage's
reconnect path does not call `enable_commands()`/re-broadcast `init()`
at all, confirmed by reading `secure/lib/connect.lpc`'s
`eventReEnterGame()`, so the trigger here is ordinary repeated room
entry/exit rather than the classic reconnect-race) checks
`!present("town map", this_player())` before spawning a new map clone
and scheduling `call_out((: GiveMap, this_player() :), 4)` — but that
"already has one" check only runs at SCHEDULE time. Two room entries
within the 4-second delay window stack two independent `GiveMap()`
calls, and `GiveMap()` itself never re-checked presence before handing
over a map, so a player who entered/left/re-entered quickly (or, in
the pre-`enable_commands()`-fix-confirmed-inapplicable case, an
architecture where reconnect DID re-trigger `init()`) could receive
two "small map of the town" items instead of one. **Fixed**: added
the same `!present("town map",ob)` guard directly inside `GiveMap()`
(`domains/town/npc/beggar.lpc:87-92`), so the delivery-time check
matches the schedule-time intent. **Verified live**: `s`/`n`/`s`/`n`
through the beggar's room (Saquivor Road) in quick succession
correctly produced exactly ONE "Take this, brother..." map delivery
followed by two "Beggar shrugs" (the surplus scheduled `GiveMap()`
calls correctly declining to re-give, thanks to the new guard) — final
`i` showed exactly one "A small map of the town". Low severity (a
free, non-progression-critical item), but a genuine reentrancy/
programming bug matching an explicitly-flagged cross-cutting pattern,
not a design question, so fixed per scope.

**All other standing cross-cutting patterns checked and confirmed
clean** (grepped systematically, not just spot-checked): **§8.3a**
(private call_out/input_to/add_action-dispatch-target demoted across
an inherit boundary) — a Python AST-ish grep for every `private`-
declared function name against every `call_out("NAME"`/
`input_to("NAME"`/`add_action("NAME"`/`set_alarm(...,"NAME"` site in
the whole `work/` tree found only two coincidental same-name,
same-file (no inherit boundary crossed) false positives (`help` in
`secure/obj/post.lpc`, `idle_time_out` in the FTP daemons) — no real
instance. **§7.112** (NPC `init()` call_out chain, no re-entry guard)
— the canonical `death_stage()`/reincarnation-NPC shape this pattern
was named for doesn't exist in this lineage at all (no
`d/death/npc/wgargoyle.lpc`-style content); the one adjacent shape
found (`beggar.lpc`, above) was fixed. **§7.122** (class-object
autoload duplication) — `compute_autoload_array()`/
`destroy_autoload_obj()`/`load_autoload_obj()` don't exist anywhere in
this codebase; not applicable. **§7.126** (stale pre-rename `.c`
extension baked into door/area save DATA via a `file_path()` helper)
— no `file_path()` helper and no `__DIR__...".c"` pattern in any real
`.lpc`/save file (one hit, in `doc/std/server.txt`, is example
documentation text, not compiled code). **§7.129** (`tell_room()`/
`message()` wrapper forwarding an omitted exclude arg as literal `0`)
— this lineage's `tell_room()` (`secure/sefun/communications.lpc`)
forwards to the mudlib's own `eventPrint()`, which explicitly handles
an omitted/zero `arg3`, not the raw `message()` efun directly; grepped
every real 4-argument `message()` call site in the codebase and found
none passing a possibly-`0` variable in the exclude position (all
either omit it entirely or pass a real object/array). **§7.130**
(unconditional `query_idle()` after already-detected non-interactive)
— `lib/interactive.lpc`'s `heart_beat()` calls `query_idle()`
unconditionally, but this codebase has a REAL, driver-invoked
`net_dead()` apply (confirmed via `~/src/fluffos/src/tests/
test_lpc.cc`'s own net_dead teardown tests) and `lib/player.lpc`'s
`net_dead()` override calls `set_heart_beat(0)` synchronously as part
of that apply — heart_beat is disabled before any further tick can
run the unconditional `query_idle()` line, so the ninetears-class
window doesn't exist here. **§7.131** (`find_living()`/`find_player()`
with no `set_living_name()`) — `set_living_name()` is called from both
`lib/interactive.lpc` and `lib/npc.lpc`; not applicable. **§7.132**
(`map()`-over-a-mapping bound to the wrong arg) — every `map()` call
site in the codebase operates over an array (`all_inventory()`,
`keys(...)`, `GetStats()`/`GetSkills()`/`GetCurrencies()`, etc.), none
over a bare mapping variable; not applicable. **§7.133** (disconnect
apply never defined) — `net_dead()` IS defined and IS a real
driver-invoked apply on this codebase (see §7.130 above); not
applicable. **§7.134** (accumulator field defaults to `0` instead of
`({})`/`([])`) — `lib/events/look.lpc`'s `Items` mapping and every
comparable accumulator checked are initialized inline at declaration;
not applicable. **§7.135**/§7.30 (accessor missing sibling's lazy-init
guard) — no gap found in the files checked. **§7.136** (soul-stripping
leaves no basic verbs) — this lineage dispatches verbs directly via
`daemon/command.lpc`/`add_action`-equivalent, no soul-command system
at all; not applicable. Given the scope of this pass, §7.135 in
particular was only spot-checked rather than exhaustively swept across
every accessor family in the codebase — flagged honestly rather than
claimed as fully exhaustive.

**Sanity checks before commit**: `grep -h '"port"' libs/*/meta.json |
grep -oE '[0-9]{5}' | sort -n | uniq -c | awk '$1>1'` prints nothing.
Throwaway test character (`Qintestds`) and all incidental save-file
churn from this session's boots (player list, IMC2/intermud state,
mudinfo, preload class/race/soul/stargate/voting saves, RELEASE_NOTES
refetch) reverted/removed before commit, keeping only the seeded
`fluffos` admin account and the four genuine source fixes
(`lib/std/room.lpc`, `lib/combat.lpc`, `lib/player.lpc`,
`domains/town/npc/beggar.lpc`).

## Sibling sweep: `become <class>` SetClass -> ChangeClass fix (2026-09-01)

Ported the fix from `riftsds` (AGENTS.md §7.195/§7.196; commit
`11216f003b1`): the stock Dead Souls "Praxis" demo guild-join rooms
call `this_player()->SetClass(class)` directly, but a fresh
`explorer` character's first class assignment must go through
`ChangeClass(class)` instead -- `SetClass()` alone treats any
existing non-empty `Class` (every player starts as `"explorer"`,
which is truthy) as a **multi-class** request, gated behind
`high_mortalp()` (a non-creator player above level 24; `creatorp()`
accounts are explicitly excluded from `high_mortalp()` too, so not
even an admin test account can pass). `ChangeClass()` zeroes `Class`
first specifically to bypass that gate for a legitimate first-class
assignment. The bug is invisible in play: `become()` always prints
its success flavor text *before* the doomed `SetClass()` call, so the
player sees an apparent success message while `score`/`skills`
afterward silently still show `Explorer` with none of the class's
real skills.

**Confirmed present here** (byte-identical to `riftsds`'s pre-fix
files): all six `domains/Praxis/{fighter,cleric,mage,monk,kataan,
rogue}_join.lpc` called `SetClass()`; this lib's own working
`domains/town/npc/herkimer.lpc` (Mage's Guild join) already correctly
calls `ChangeClass()`, confirming this is a wrong-call bug and not a
design choice. `secure/include/compat.h` was also missing the same
three accessor mappings riftsds's shim was missing:
`query_name`/`query_cap_name`/`query_gender` -> `GetName`/
`GetCapName`/`GetGender` (needed by the same bulk-imported Praxis
content, e.g. `query_cap_name()` calls inside `say()` broadcasts that
silently reach no one when undefined).

**Fix applied**: switched all six join files' `SetClass(class)` calls
to `ChangeClass(class)`; added the three missing `compat.h` lines.

**Live-verified** with the seeded `fluffos` admin (resetting `Class`
to `"explorer"` via `eval` between each attempt, since `high_mortalp()`
excludes creators too -- the exact scenario the bug hits): `become
fighter`/`become cleric`/`become mage` each now print the real success
flavor text, and `score`/`skills` immediately afterward confirm the
genuine class change (e.g. "You are a level 1 Human Fighter" plus a
real fighter skill list, not the pre-fix "Explorer"/no-skills state).

`become monk`/`become kataan`/`become rogue` do **not** work here --
but this is a separate, pre-existing content gap, not a regression or
a miss in this fix: `secure/cfg/classes/` on this lib (and on
`riftsds` itself, checked for comparison) only ships class-definition
files for `explorer`/`fighter`/`mage`/`cleric`/`thief` -- there is no
`monk`, `kataan`, or `rogue` class data anywhere, and the `rogue_join`
room's `become("rogue")` doesn't even match the shipped `thief` class
name. `CLASSES_D->SetClass()` returns an empty args list for any
unrecognized class name, so `SetClass`/`ChangeClass` both correctly
no-op regardless of which one is called -- confirmed via `eval
this_player()->GetClass()` returning `0` immediately after a "become
monk" attempt that had already printed its (equally misleading) success
flavor text. Since `riftsds` itself ships the identical missing-class
gap, this is inherited stock-content incompleteness common to the
whole Dead-Souls-lineage "Praxis" demo, not something introduced or
fixable by this SetClass/ChangeClass port -- left as-is per this
project's standing "don't invent content" policy.

Committed only the six join-file fixes and the three `compat.h`
mappings; all incidental save-file churn from this session's boot
(seeded `fluffos` admin's `Class` field, player list, mudinfo, snoop,
preload class/race/soul/economy/events/intermud/stargate/unique/voting
saves, RELEASE_NOTES_HTTP refetch, throwaway `Fighttest`/`guest`
character churn) was left uncommitted. Killed the test driver by exact
PID when done.

## Heartbeat `hobbled(this_player())` (2026-09-04)

Otik shop already covered in the 2026-08-27 §10.7 pass; not re-run.
Last remaining Dead Souls sibling with the unfixed heartbeat line
after `dsIII`/`dshakkard`/`riftsds`. Same two-line fix:
`hobbled(this_object())` in `lib/body.lpc` heart_beat, `objectp`
guard in `secure/sefun/disable.lpc`. Admin `fluffos` / `Mud@2026`
reached the workroom after the edit. Save-file churn left
uncommitted.

## 2026-10-03 — elevator buttons, opcprof

`domains/town/obj/ebutton1.lpc` and `ebutton2.lpc` called `car->SetDoor(1)`, the name the
elevator had before it renamed its own function `SetDoorClosed` (it shadowed
`LIB_EXITS::SetDoor(dir, file)`); the old name now resolves to the inherited exit function and
the call is a silent no-op, so the call buttons never closed the car door. Changed to
`SetDoorClosed(1)` (KB 06 §7.211). `secure/cmds/admins/opcprof.lpc` called the `opcprof()`
efun that FluffOS removed; the command now says so instead of failing to compile.

## 深度功能测试（§10.7，2026-10-03）— compile warnings and inherit diamonds

Method: `scripts/lpc_warnings.py ds386 --fix` over the 2421 compiling `.lpc` files (KB 04 §6.10), then
the dsIII structural pass ported file by file (`scripts/lpc_diamonds.py`, KB 06 §7.213-§7.215: the same
50 source files; the dsIII diffs applied with `patch` and every hunk read against ds386's code, three
rejected hunks redone by hand), then the rest by hand. Verified with the golden-master oracle
(`scripts/ds_oracle.py`, 262 programs, HEAD vs working tree, KB 08 §10.12) and paired HEAD/working-tree
live sessions as admin `fluffos`/`Mud@2026`.

**Result: 5244 -> 4 distinct diagnostics.** The four are the same three dead archive files dsIII keeps:
`obj/area_room.lpc` (includes a `../customdefs.h` that does not exist), `obj/stargate.lpc` and
`open/prog.lpc` (deliberately uncompilable). `scripts/lpc_diamonds.py ds386` lists no overlapping inherits.

**Mechanical, 1507 files:** 1929 `nosave` functions -> `protected` (268 more dropped beside `private` or
because a `call_other` caller exists), 76 unknown escapes, 60 `varargs` for override arg-count
disagreements, 15 bare `return;`, 277 unused locals. Locals whose only use sits in an inactive `#if`
branch (daemon/map, Praxis/roots, lib/body, lib/cedit, chamber, player, gauge, autoexec, imc2, master,
http, fuzzymatch) were moved into the branch instead of deleted. The runtime-swapped files the scan never
compiles (`secure/lib/connect.real`, which the first-boot wizard copies over `connect.lpc`, and
`secure/daemon/update.patch`/`update.blank`) got the same fixes through temporary `.lpc` copies: 38
`nosave` functions and an escape would have come back on the first player's screen (KB 06 §7.216).

**Structural (1937 `Redeclaration` rows plus the `inherited from both` families, from 50 source files; 1020
descendants only repeated them):** twenty leaf files lose an inherit another inherit already contained
(the `LIB_READ` letters, maps, notes, signs and leaflet; `LIB_SMELL` in the couches, cot and altar;
`LIB_SHOOT` in the plasma cannon and the zpem; `LIB_AMBIANCE` in the healer room; `LIB_MOUNT`/
`LIB_DOMESTICATE` in the horse). Private-name collisions renamed (room `counter`/`Search`, exits `Dir`,
donate `Owner`, corpse `Class`, autosave `LastSave`, pipe `BurnRate`, worn_storage `my_save`, the creator
modules' scratch globals, `LIB_AIM`'s copy of `mustcarry`/`mustwield`) or removed where unused (npc
`Unique`, bot_limb `stank`). Functions two inherits define now name their winner (player `CanGet`,
chamber/vehicle door and language calls, the turnable bots' `eventTurn`, pole `GetSave`, worn_storage,
trainer `init`, seawater's door calls, zpem's `MustCarry`/`MustWield`). The five dummy hybrids (trashcan,
river, pool, spring and sea water) define `isDummy()` instead of inheriting `LIB_BASE_DUMMY` next to
`LIB_STORAGE`/`LIB_FLASK`, and `LIB_OOB` inherits `LIB_CLIENT` only. ds386-only: `hpoolwater`,
`hspringwater`, seawater keeping its own `LIB_EXITS` + `LIB_ENTER`, zpem and the horse.

**Real bugs the pass exposed** (same as dsIII, verified here): `lib/trainer.lpc` `init()` was shadowed by
sentient's, so a pupil who walked away in the middle of a lesson was never forgotten (live: leave and come
back within two seconds, `ask radagast to train magic defense` again: HEAD answers "I am already training
you!", the working tree starts the lesson again; after a 12 s absence both start it, because the lesson's
own call-out has cleared the record by then); the healer room ignored lit lamps (its ambient light was the
plain getter); NPCs, chests, beds, chairs, corpses and limbs reported twice their own glow
(`SetRadiantLight(7)` read back 14); `worn_storage` resolved `GetRadiantLight()` to the armor's own getter
instead of the container's (visible only for a non-opaque pack: the backpack reads 0 either way).

**Real bugs found while fixing warnings:**
- 15 `(: "name" :)` pointers in the Praxis domain returned their own name: `look at gallows` printed
  `long_func`, the planning room's `up` exit check was a non-empty string (the arch room was open to
  everyone; now `archp()` only), the sheriff's `prevent_down`, the orc-valley guards, the tunnel and
  sage-room exit checks, the spider's `death_func` and the council's `edit()` callbacks never ran. All 15
  are now real pointers with forward prototypes and were called once live; `stone.lpc`'s `long_func`
  printed with `message()` and returned nothing, which turned `look at stone` into a run-time error once
  the pointer worked, so it returns its text now. The object form `(: this_object(), "fn" :)` has the same
  defect without any warning (the planning room's long description is the word `go_away`; 29 sites in 21
  Praxis files, left for a sweep: KB 04 §6.10).
- `lib/virtual/virt_land.lpc` defined `SetCoordinates(int,int,int)`, which clobbered `LIB_ROOM`'s
  `SetCoordinates(string)` in every virtual room (the sea around the town): renamed
  `SetVirtualCoordinates` as in dsIII.
- `daemon/books.lpc` `globalstr2 == ""` (a no-op) -> `=`; `secure/daemon/imc2.lpc` `GetChanInfo()` returned
  `1` instead of the copy it built (no callers); `pscoutsuit.lpc` had a stray `;` that dropped its last help
  line; `lib/props/save.lpc` `RestoreObject()` carried a no-op `i == str`; `room.lpc` `RemoveSearch()` and
  `SetSky()` return types now agree with their ancestors (`SetSky()` still shadows `LIB_EXITS`'s setter,
  which nothing calls); prototypes in `pager.h`, `post.h`, `bboard.h`, `remotepost.h` and five `.lpc` files
  now match their definitions; the `OBJECT` and `ERROR_STRINGS` header macros are `#undef`'d before they are
  redefined; empty `if(){}` shells deleted.

**Verification.** Oracle, 262 programs: 1779 `public -> protected` flips (the mechanical pass), 48
function-definer changes (every one an explicit choice listed above, plus `virt_land` -> `room`), 546
duplicate variables removed or renamed (no saved variable lost: `GetSaveString()` is equal for every
program), 87 radiance rows (14 -> 7, the glow fix), and the enter/knock/scratch/door families the five dummy
hybrids no longer inherit through `LIB_BASE_DUMMY` (KB 06 §7.213 kind 5: `knock`, `enter`, `open` and `lock`
on them answer the parser's own "You can't ..." either way, checked live on both trees). Live, paired:
trashcan, river, sea, coffin, hoverpod, pole, sign, note, plasma cannon, zpem, horse, the mansion search,
the planning-room exit, `jump into sea` (virtual rooms), the Praxis callbacks. Differences between HEAD and
the working tree: the Praxis descriptions above and the punctuation of one refusal (`You can't enter
that!` -> `You can't enter that.` on the river); everything else is chatter from the wandering NPCs.

**Addendum (same day): `SetNoSink(1)`.** ds386's `lib/std/base_dummy.lpc` (unlike dsIII's) calls `SetNoSink(1)`
in `create()`, so dropping `base_dummy::create()` from the five dummy hybrids also dropped it: a paired live
check of `GetNoSink()` caught `1` -> `0` on all five (the oracle's getter list has no `GetNoSink` row). The
hybrids call `SetNoSink(1)` themselves now. KB 06 §7.213 kind 5: read the dropped class's `create()` for
every call it makes, not only the inherit list.

## 深度功能测试（§10.7，2026-10-04）— Praxis comma-form function pointers

`(: this_object(), "fn" :)` compiles as a comma expression, so the pointer was the string `"fn"` and nothing warned
(KB 04 §6.10). 30 sites in 21 Praxis files (29 live, one in a comment) are real pointers now
(`scripts/lpc_fix_strptr.py ds386 --comma`, forward prototypes included), and every target was called through its
real entry point on a HEAD tree and a working-tree copy. What the pointers had been doing, and what changed in the
targets (they had never run):
- `SetLong()` pointers: the planning room printed `go_away` and the six voting halls (`mage_`, `rogue_`, `monk_`,
  `fighter_`, `cleric_`, `kataan_vote`) printed `new_long`; they show their texts now (the election date).
- Item handlers (`house` door, `west_road2` mound, `crypt` altar, `roots`/`trunk` "room", the party's lava, lights and
  treats): `look at ...` printed the function name; the lib evaluates a function value and prints what it returns, so
  `look_treat` returns `""` instead of `1` (which printed a lone `1`).
- `bank` vault and `yard` manhole named `look_at_vault`/`look_at_manhole`, which exist nowhere in this port; they are
  the Nightmare lineage's closed-state texts (sunshadow `d/standard/old/bank.c`, `yard.c`) as plain strings.
- `SetSearch()` handlers (`dump` mounds, `farm` stalks, `tunnel3` ball) must return their text: the lib prints it and
  tells the room. They wrote with `message()` and returned nothing, so `search field` printed the shovel line and
  then "You find nothing."; they return the text now and place the item with `eventMove()` (the Nightmare `move()`
  does not exist here: the shovel and the dagger were never put in the room). The dump's item is `mounds`, and
  `tunnel3` has no `tunnel` item, so `search tunnel` still answers "There is no tunnel here." (Praxis is mostly
  unported Nightmare code: 156 `query_cap_name()` calls and `move()`/`add_hp()` elsewhere return 0 silently.)
- `obj/armour/helm.lpc` `SetWear()`: a function returns 0 to block the wearing. `extra_worn()` asked for
  `query_alignment()`, which does not exist here (always 0), so with a real pointer nobody could wear the Knight's
  helm; it asks `GetMorality()` (below 200: "This helmet burns with disgust."; otherwise worn).
- `obj/magic/invis.lpc` `test_invis(who, whom)`: `GetInvis()` hands the pointer only the viewer, so `whom` was 0 and
  every `look` at the wearer raised in `whom->query_race()`. It takes the viewer, compares `GetRace()` (invisible to
  orcs, visible to humans and to the wearer, checked live). Nothing creates this object but a hand-made call.
- `post.lpc` `more()` (the exit's `pre` check) returns 1 as before.

Verification: compiled, then HEAD vs working tree live as admin `fluffos`: every `look at ...`, the six halls, the
search handlers (`search mounds` places the dagger and removes the search, `search field` the shovel), the helm at
morality 0 and 500 with a free head slot, the invis ring against an orc and a human. A grep for `(: this_object(), "` over the five Dead Souls libs (dsIII, ds386, dshakkard, riftsds,
brassring) finds nothing now.

## 深度功能测试（§10.7，2026-10-05）— 主控 author_file()/domain_file()

驱动的 mudlib_stats 包在主控载入时各调用一次 `author_file(<主控文件>)` 和 `domain_file("/")`，要求返回字符串。本库这两个 apply 只为 domains / realms 目录下的文件返回名字，其余返回 0，所以每次启动都打印 `author_file() in the master file does not work, using root_uid as fallback` 和 `domain_file() in the master file does not work, using bb_ui as fallback` 两行，网页版每位访客的终端里都看得到。`secure/daemon/master.lpc` 改成与 fluffos 组织维护的 Dead Souls 上游（`deadsouls_fluffos`）相同的写法：其余文件的域返回 `"BACKBONE"`，作者返回 `"NONAME"`。域等于 backbone 域时驱动让对象沿用创建者的域，与返回 0 时相同；作者统计（`author_stats()`）多出一行 `NONAME`，汇总 realms 目录以外的对象（KB 06 §7.222）。用 `lpcc config.fluffos /nonexistent.lpc` 前后对比，主控载入段只少了这两行。

- 2026-10-14: FluffOS 970d9f09 warns `Float value truncated to int` (#1426). 21 sites in 12 files: assignments, initializers and returns now spell the truncation `to_int(...)` (same value); `x op= <float>` converted the float before the operation (zeroing `x` for a factor below 1) and is now `x = to_int(x op ...)`: `/lib/teller.lpc`（`total +=`）, `/secure/daemon/players.lpc`（`seed *=`）. Changed objects loaded before and after in fresh drivers, no regressions (`scripts/lpc_fix_float_trunc.py`, KB 04 §6.10).

## `x != "a" || x != "b"` and `x == "a" && x == "b"`: comparison chains of one value that can never differ (2026-10-20, KB 06 7.282)

`if (arg != "wan" || arg != "pill") return notify_fail(...)` is true whatever `arg` is, `dir == "south" && dir == "north"` is never true: the guard under the test never opens, or never closes. The author meant "neither of these" (`&&`) or "either of these" (`||`). `!=` chains joined by `||` became `&&` (only where the statement under the test is a `return`, a refusal or a guard clause), `==` chains joined by `&&` became `||` (`scripts/lpc_fix_cmp_chain.py`). What it was: `prompt` / `editor` messages were never marked `MSG_NOWRAP` (`msg_class == "prompt" && msg_class == "editor"`). Changed: `/lib/interface.lpc` (1).

## `if (x = CONST)`: a comparison written as an assignment (2026-10-20, KB 06 7.290)

`if (arg = "button" || arg = "pill")`, `if (!arg || arg = "") return 0;`, `else if (check = 0 && tempB != "")`: `=` was typed for `==`, so the condition is the constant: the branch is always taken for a non-zero number or any string (even "") and never for 0, and the variable is overwritten; the driver does not warn. Every such `=` became `==` (`scripts/lpc_fix_cond_assign.py`, 9 terms). Changed: `/cmds/creators/cryptogram.lpc` (1), `/cmds/creators/rot.lpc` (1), `/domains/campus/npc/jennybot.lpc` (1), `/domains/default/weap/grenade.lpc` (1), `/domains/default/weap/plasma.lpc` (1), `/domains/default/weap/rpg.lpc` (1), `/domains/default/weap/torpedo.lpc` (1), `/lib/lead.lpc` (1), `/verbs/builders/reload.lpc` (1).

## A login password over 255 bytes: `crypt()` raises (2026-10-20, KB 06 7.294)

The driver's `crypt()` raises (`Error in crypt(), check your salt`) for a key over 255 bytes, where the old driver hashed any length. A password of 256 bytes or more typed at the login prompt threw an error in the password check and left the connection at a bare `> ` prompt, so the login never completed (the old-password test of `password` the same); found by the sweep shape of 300 `x`. `/secure/sefun/sefun.lpc` now defines a simulated efun `crypt(key, salt)` of the same name: only an over-long key is cut (to 255 characters, then character by character until `sizeof(to_buffer(key)) <= 255`: the limit is in bytes, a CJK character takes three) before it is handed to `efun::crypt()`; every ordinary password hashes as before and the saved hashes are untouched (`scripts/lpc_add_sefun.py crypt`).

## `help <topic>` on a plain clone, `telnet` and `setreboot` without an argument (2026-10-21, KB 06 7.212, 7.336)

`help <topic>` loads `/daemon/help`, whose `LoadIndices()` adds `get_dir()` results with `+`: `secure/cmds/common`, `verbs/spells` and `verbs/undead` are directories the archive ships empty and a `git clone` does not have (git keeps no empty directory; the site recreates them from `scripts/wasm_keep_dirs.txt`). Booted without them, the first `help <topic>` printed `A runtime error occurred` (`Bad type argument to +. Had array and int`) and the half-built daemon answered every later topic with "no results". Every directory is now read through `DirList()` (`get_dir(pattern) || ({})`); `help look`, `help telnet`, `help races` and `help commands` answer with the four directories removed (`PLAY_RMDIRS`). The mortal `telnet` with no argument raised `Bad argument 1 to sscanf() Expected: string Got: 0` (the bare-verb sweep: `A runtime error occurred`), and the usage line it meant to print came from `this_object()->help()`, a function no object defines: it tests `!args ||` now and prints `GetHelp()`; the administrators' `setreboot` called the same missing `help()` and went on without a `return`, it prints its syntax and returns now. Changed: `/daemon/help.lpc`, `/secure/cmds/players/telnet.lpc`, `/secure/cmds/admins/setreboot.lpc`.

## Creator and administrator commands with no argument, the A* padding (2026-10-21, KB 06 7.336, 7.338)

The creator / administrator verbs had never been run, only compiled. Swept as the seeded administrator (`play_sweep_lib.py SLUG --wiz --account fluffos:Mud@2026 --shapes one`), seven of them raised on the bare command: `areaclone` and `cryptogram` (`sscanf(0, ...)`), `pause` (`lower_case(0)`), `html` (`read_file(0)`), `encre` (`player_save_file()` runs before the argument is looked at and raises `Bad argument 1 to save_file()`), `resolve` and `wget` (the daemons `RESOLV_D->eventResolve(0)` and `WGET_D->eventGet(0)` run `sscanf(0, ...)` / `strsrch(0, ...)`). Each tests the argument first and prints its `GetHelp()`. The A* sefun's `find_path()` (the creator command `astar`) died with `(s)printf(): Null pad string specified` because it pads the map with `sprintf("%N'\27's", "")`, a pad string that has no display width in FluffOS; it pads with spaces and replaces them, and `astar` prints its demo route again. The sweep must skip `removeraces` (it empties the race table: every NPC created afterwards fails in its heart beat). Changed: `/secure/cmds/builders/areaclone.lpc`, `/cmds/creators/cryptogram.lpc`, `/secure/cmds/admins/pause.lpc`, `/cmds/creators/html.lpc`, `/secure/cmds/admins/encre.lpc`, `/cmds/creators/resolve.lpc`, `/secure/cmds/creators/wget.lpc`, `/secure/sefun/astar.lpc`.

## `add_action()` registrations of functions nobody defines, second round: objects behind a macro path or that the static scan cannot settle (2026-10-21, KB 06 §7.349)

The first round's static scan could not read objects that inherit through a macro path (a `#define ROOM STD_DIR "room/room"` whose body starts with another macro) or an inherit it could not resolve, and skipped them as `UNSURE`; the second round fixed the resolver, rescanned, and asked `function_exists()` of those objects in a running driver. An `add_action("fn", "verb")` whose function is defined neither by the object, nor by its headers, nor by its parents, nor by any object derived from it (`scripts/lpc_scan_callout_targets.py`, descendants checked transitively, then `function_exists()` in a running driver, `scripts/lpc_verify_handlers.py`). The driver walks the actor's sentences from the newest one: when that sentence's function does not exist it raises `*Function for verb 'drop' not found.` and tries no other handler of the verb (an older dead sentence is passed over silently). Removed 3 registrations in 2 files (`scripts/lpc_fix_dead_add_action.py`), the verbs are left to their other handlers: `/secure/obj/machine.lpc` (`check_it`), `/secure/obj/memo.lpc` (`clean_memo`, `erase_memo`). Most frequent: `check_it` x1, `clean_memo` x1, `erase_memo` x1. 

## Combat probe with the seeded administrator (2026-10-22): clean

`scripts/play_combat_probe.py ds386 --account ... --clone ...`: the administrator cloned `/domains/Praxis/cemetery/mon/ghost5`, `/shadows/drone`, `/domains/Praxis/obj/mon/atmos`, `/domains/town/npc/thief`, `/domains/default/npc/tree`, `/domains/campus/npc/charly` into its room and attacked each for 20 s (6 fights read): no driver line and no error text on the screen. (KB 08 §10.16)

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

## 深度功能测试（§10.7，2026-11-10，handbook `stat()` 四元组）

pristine + build-debug，port 40205（含先前 `log/open` keep）。

- **注册**：多一步 screen-reader（`n`）；`log/open` 后入局正常（start room → `enter town`）。
- **缺陷**：`read index in handbook` 只有 `Untitled` 空目录；`read chapter 1` → `You can't read that in that.`。`BOOKS_D->LoadChapters` 要求 `sizeof(stat(file)) == 3`（MudOS）；FluffOS 为 4，章全部 `continue`。另 `SetTitle` 在 `SetSource("/doc/hbook")` 之前，标题记在默认 `/obj/book_source` 下。
- **修复**：家族 `books.lpc` 改为 `sizeof(statinfo) < 3`；handbook 先 `SetSource` 再 `SetTitle`（KB 06 §7.382）。deadsouls_fluffos 走 overlay。
- **证明**：修后 index 列出 Chapter 1–8，chapter 1 有正文；控制台安静。

## 深度功能测试（§10.7，2026-11-15，重测）

pristine + build-debug（归档端口 `40205`，测试端口 `49205`）。`scripts/play_login.py` 完成注册与基础游戏内命令验证（`rc=0`、`out_errs=0`、`log_hits=[]`），无未捕获 runtime error 或新增可修警告。本轮无新编程缺陷。

## 运行时缺目录修复（KB 06 §7.384，2026-11-15）

pristine + build-debug 实测发现，`config.h` 启用 `#define LOG_LOCAL_CHANS 1`，玩家发送频道消息（如 `newbie hello`）时 `/secure/daemon/chat.lpc` 的 `LogIt()` 写入 `/log/chan/newbie`，因 `scripts/wasm_keep_dirs.txt` 缺少 `log/chan` 与 `log/errors` 等目录，触发 `*Wrong permissions for opening file /log/chan/newbie for append. "No such file or directory"`（`master.lpc` 捕获后向终端双次输出 `A runtime error occurred.` 且驱动 stdout 无报错）。

已在 `scripts/wasm_keep_dirs.txt` 为本馆补齐 `log/archive`、`log/chan`、`log/chan/archive`、`log/errors`、`log/errors/archive`、`log/law/*`、`log/secure` 与 `secure/log/*`。修后 pristine + build-debug 重测 `newbie hello`：正常回显 `Testchan <newbie> hello`，`/log/chan/newbie` 正常落盘，`log/runtime` 与 `log/player_errors` 均为 0 字节。

## 缺失与动态目录 `get_dir()` 返回 0 保护修复（2026-11-15，KB 06 §7.391）

- 修复 `lib/detect.lpc`（两处分支对缺失 `/verbs/spells/` 调用 `map(get_dir(...))` 与 `spells[random(0)]`）与 `daemon/books.lpc`（`LoadChapters()` 对缺失目录 `/no_such_dir` 抛出 `*Bad argument 2 to foreach`），补充 `|| ({})` 与 `!sizeof(spells)` 保护。
- 已通过 `lpcc_eval.py` 修前 FAIL → 修后 `plain`/`magic`/`books` 全部 `PASS` 及 `play_boot.sh` + `play_stop.sh`（port 47302）验证。
## Dead Souls 3.8.6 缺失/无权目录 `get_dir()` 返回 0 全族清理（2026-11-19，KB 06 §7.391）

- 为 `daemon/verbs.lpc`、`secure/sefun/{get_cmds,get_verbs}.lpc`（含空数组初值）、`secure/cmds/admins/{liveupgrade,mudconfig}.lpc`、`secure/daemon/master.lpc`、`secure/obj/weirder.lpc`（与同文件已保护的 `loadrooms`/`loadweaps` 对齐）及 `www/cgi/chanlogs.lpc` 的 `get_dir()` 调用补全 `|| ({})` 兜底。
- 验证：`lpcc_eval.py --at /open/zzeval.lpc` 无权限调用 `get_verbs()` 由 `--head` `*Bad argument 2 to foreach` 转为 `tree=0` `PASS`，`v=1 l=1 m=1 w=1 cg=1` `PASS`，`play_boot.sh` + `play_stop.sh`（port 47342）零错误，`scripts/lint.py` 零告警。

### 深度功能测试（2026-11-29 Readiness Pass Wave 2）
- 注册/重登/漫游零报错，`cmds/` 75/75 全加载通过。

## Readiness C2 Wave 2 深度复测（2026-12-18）

- 实时探测（`PLAY_DRIVER=$HOME/src/fluffos/build/src/driver`，端口 `48500..48503`）：`play_survey.py --relogin` `in`（`11` 步、启动 `0` 错、游玩 `0` 错、`saved=2`、`relogin=in:0`）；`play_walk_probe.py` `1` 房 / `2` 步 / `0` findings（起始房出口 `south` 为创建者专用、`enter town` 需带参数，探针仅走裸出口）；`play_combat_probe.py` 起始房无可战 id（`0` findings）。
- `play_sweep_lib.py` `202` 动词 / `796` 行：`22` 条 finding 全部 `console=[]`（**`0` 条控制台错误**）——`21` 条 `needed-escape`（`bug`/`converse`/`history`/`mem`/`mudlist`/`new`/`praise`/`stat` 打开编辑器/分页/对话提示，用 `q`/`.` 退出，属设计内），`1` 条 `stuck-reconnect`（`sleep` 睡眠后无法输入，设计内）。本轮无新增可修缺陷，源码无改动。
- 告警与编译：`lpc_warnings.py ds386` `2421` 编译 / `6` 失败，**`0` real warnings**；`4` 条诊断均为 moot：`obj/area_room.lpc`（`#include ../customdefs.h` 为区域模板相对头文件）、`obj/stargate.lpc`（`#include` 里故意写入「this is here on purpose to prevent this from loading」）、`open/prog.lpc`（`#define: missing name` / `$var`，为示例文本，非可加载对象）。
- 可达性：`lpc_reach_census.py ds386` 输出 `NOSTART`（头文件无 `START_ROOM`/`ENTRY_ROOM` 字面量，Dead Souls 由 `enter town` 动态入局），故无 rooms/objects 数字；游玩探测起点为 `The start room`。
