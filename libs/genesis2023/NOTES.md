# Genesis (2023) — FluffOS Port Notes

Ported from CD-driver LPC (`zizuph/genesis_mud` commit `14be2a8fb`) to FluffOS:

- **Engine baseline**: Reused 215 byte-identical ported engine files and 22 clean 3-way merges from `libs/genesis` (`secure/simul_efun.lpc`, `std/`, `cmd/`, `lib/`, `sys/`), plus FluffOS master hooks (`epilog()`, `valid_override()`, `valid_read()` `"include"` bypass, `author_file()`, `domain_file()`).
- **Mechanical CD-driver → FluffOS sweeps across all 17 domains**:
  - `.c` → `.lpc` source extension rename and `#include "*.c"` → `"*.lpc"` rewrite (skipped 3 Windows case-collision wizard help duplicates: `doc/help/wizard/{Ed,Goto,Tail}`).
  - `static` → `protected`/`nosave` (single-line and multiline), removing redundant `private/public protected`.
  - `foreach (T v : expr)` → `foreach (T v in expr)`.
  - Open-start slices `[..N]` → `[0..N]` and negative-index fixes in `secure/master.lpc` and `cmd/live/social.lpc`.
  - `add_action(ident, ...)` → `add_action("ident", ...)`.
  - CD-driver default parameter syntax (`type x = val`) → FluffOS `varargs` + `type x : (: val :)` (3,482 headers across 2,173 files).
  - CD-driver `&->method(...)` closures (2,889 across 1,516 files), `set_alarm(..., &func(...))` closures (15,652 across 5,393 files), and `&operator(...)` / `@` compositions (`scripts/lpc_cd_closures.py`).
  - `try { ... } catch (mixed ex) { ... }` → FluffOS `catch { ... }` in `std/player.lpc`, `d/Genesis/race/generic.lpc`, and `d/Genesis/specials/lib/item_recovery_lib.lpc`.
- **CD-driver compatibility simul_efuns** (`secure/simul_efun.lpc`):
  - Added `write_socket()`, `function_object()`, `function_name()`, `applyv()`, `not()`, `identity()`, `ftoa()`, `object_clones()`, 3-arg `crypt(key, method, salt_len)` delegating to `gensalt()`, `.c` → `.lpc` fallback in `file_size()`, and null-safe `map()`/`filter()`/`cat()`.
  - Fixed `export_uid()` to set the target object's `uid` (preserving `euid == 0`), matching CD-driver/MudOS semantics so `SECURITY->load_player()` and `save_player()` work for domain-owned player bodies.
- **World & gameplay fixes**:
  - Registered all 17 domains in `DEFAULT_DOMAINS` (`config/sys/local.h`) so domain objects can read/write their own `/d/<Domain>/` files on a fresh boot without a pre-existing `KEEPERS.o`.
  - Populated missing `/d/Genesis/login/attributes/{build,eyes,face,general,hair}` category files required by `d/Genesis/login/creation_menu.lpc` Phase 4/5.
  - Fixed `FILTER_CAN_SEE(x, l)` local capture (`$(l)`) in `sys/filter_funs.h`, `adj_desc` type (`mixed`) in `std/player/savevars_sec.lpc`, `wfail` type (`mixed`) in `std/weapon.lpc`, `sort_similar()` `mixed b` in `sys/global/composite.lpc`, null-coin guard in `sys/global/money.lpc`, and null-environment guard in `std/living/move.lpc` for auto-cloned NPCs.
