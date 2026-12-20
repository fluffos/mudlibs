# rzrmud — 大唐西游 YWX人造人 (Great Tang Journey to the West)

Archive: `rzrmud.20130220.tar.gz`. Port: 40020. Status: **done** (boots
clean, connects, plays through the age-verification gate, MOTD, username
validation, and into new-player registration with zero crashes).

## What this is

A different lineage from the "NT/nitan/Lonely" family (archives #21/#22)
— generic-looking MudOS 0.9.20-era mudlib, 9096 `.c` files, bundled with
prebuilt 32-bit Linux driver binaries (`driver`, `driver_2s_64bit_int`,
ignored — we use our own fluffos build). Archive nests the actual mudlib
root one level down at `rzrmud/world/`.

Notably, this lib's `adm/obj/simul_efun.lpc` does **not** define a global
`set`/`query`/`delete` at all (unlike the nitan family) — every object
that uses bare `query(...)`/`set(...)` relies entirely on its own
`inherit NPC;`-style base class providing them locally. This is the
architecturally *correct* pattern (see AGENTS.md §15's writeup of why the
nitan family's simul_efun-based version is broken on this driver) — no
`this_object()`-during-simul_efun-call trap here since the fallback path
essentially isn't used.

## Fixes applied

None beyond the standard mechanical pipeline (`convert_lib.sh`'s
encoding/rename/ref-fix/static→nosave passes). Booted clean and reached
deep into the login flow (age gate → MOTD → username validation → "new
player" registration sub-flow asking for an English name) on the **first
attempt**, zero runtime or compile errors in `debug.log`.

## Known content gap (not fixed — see AGENTS.md §13)

`scripts/lpcc_check.sh` sweep: 9096 files, 8865 pass / 231 fail (97.5%).
The largest failure clusters are a genuine but narrow content gap, not an
engine bug:

- **~55 files** under `d/kaifeng/npc/quest_*.lpc` (e.g. `quest_wr.lpc`,
  `quest_wp.lpc`) `#include` a shared `quest.lpc` fragment that calls bare
  `query("id")` and `::setup()`, but — unlike their sibling NPC files in
  the same directory (e.g. `chen.lpc`, which correctly has `inherit NPC;`
  before its own `#include "quest_ak.lpc"`) — these ~55 files have **no
  `inherit` statement of their own at all**, so there's no base class to
  provide `query`/`setup` and no simul_efun fallback either (this lib
  doesn't have one, see above). Nothing else in the mudlib references
  these files by path, so this can't be diagnosed as "meant to be
  `#include`d elsewhere instead" — it looks like a genuine omission in
  the original archive (a missing `inherit NPC;` line), scoped to one
  city's quest-giver NPCs. **Not fixed** — 55 near-identical one-line
  fixes for content in a single zone is out of proportion to this pass's
  goal (verify the engine boots/connects/plays); note here in case a
  future pass wants to batch-fix it (`sed` in `inherit NPC;` as the first
  line after any leading `#include <ansi.h>` for each affected file,
  verify each doesn't already get a base class some other way first).
- The remaining ~176 failures are a typical long tail (missing
  `#include` headers for specific quest content, a handful of genuine
  one-off syntax typos in individual room/npc files, a few raw non-UTF8
  bytes that survived the lossy encoding pass) — not investigated
  individually, consistent with AGENTS.md §6b/§13's guidance on sweep
  noise at this scale.

## Interactive test result

Connects, full ASCII-art banner renders, no crashes through: age-
verification prompt → MOTD/rules screen → username prompt (validates
length/alphabetic correctly) → "new" registration path → English-name
sub-prompt (also validates correctly). Did not create a full character
or play further into the game world (out of scope for this pass).

## Post-hoc fix: UTF8-native is_chinese/registration (AGENTS.md §15h)

Applied in a later batch pass across the whole project: `is_chinese`/`is_chinese2`
in the shared `chinese.lpc` simul_efun fragment used GBK byte-range checks that
silently never match real Chinese text once strings are UTF-8 (this driver's
`str[i]` returns a Unicode codepoint, not a GBK byte). This broke character
registration specifically -- any real Chinese name was rejected. Fixed the
range check to test the CJK Unicode block instead, and halved the
GBK-byte-calibrated length bounds in `check_legal_name` to match. See
AGENTS.md §15h for the full writeup; confirmed via a real interactive
registration test (Chinese surname + given name reaching the next prompt).

## Re-verification pass: driver rebuild + formatter + WASM (2026-07-23)

- **LPC formatter**: ran `format-corpus.mjs` across all 9096 `.lpc` files
  under `work/` — 8959 reformatted, 135 unchanged, 2 refused
  (token-mismatch safety gate, negligible on this lib).
- **Native retest against the freshly-rebuilt driver**: booted clean
  (`Initializations complete.`, zero fatal errors). This pass went
  further than the original conversion pass's test (which stopped at the
  English-name sub-prompt): ran the **complete** registration flow —
  encoding → age-gate → `new` → English id → Chinese name (`秦风九`) →
  admin/"super" password ×2 → login password ×2 → email (needs an
  `x@y.z`-shaped address) → gender → an in-game gift-allocation wizard
  (`9`/`y` to accept defaults) — and reached the actual starting room
  (南城客栈) with working NPCs/exits, `score` rendering a complete
  correct character sheet, and `quit` (with the standard "played <2
  minutes, still want to keep this account?" new-account prompt)
  working correctly. Zero fatal errors in `debug.log` across the whole
  session. No regression from the reformat or driver rebuild.
- **WASM build test** (`scripts/wasm_client.js`): **fully playable**,
  including a full real-name registration (`秦风十一` / id `qflibrv`)
  reaching 南城客栈 with correct room/NPC text, a correct `score` sheet,
  and a working `quit`. As with `mohuanshiji`, `debug.log` shows one
  non-fatal `*Array index out of bounds` trace from `adm/daemons/
  ipd.lpc`'s `seek_ip_address()` — the shared-lineage
  `query_ip_number()`-under-WASM limitation (an empty IP string breaks
  `explode(ip, ".")[1]` indexing) — but it fires from `enter_world()`'s
  cosmetic "connecting from…" welcome text, *after* the character
  already exists and is in the world, so it doesn't block anything.
  **Note for future passes**: this lib's `SECURITY_D->match_wiz_site()` /
  `"/adm/daemons/band"->is_banned()`/`create_char_banned()` calls (both
  IP-based) also depend on `query_ip_number()`, but neither fired during
  this test — `match_wiz_site` only gates *wizard*-level logins (not
  exercised here), and `is_banned`/`create_char_banned` evidently
  tolerate the WASM-mode IP string without throwing. Status: **fully
  playable under WASM** (same cosmetic, non-blocking IP-lookup error as
  `mohuanshiji`, not the login-blocking shape seen in `mhxy`/
  `moniHuafu`).

## WASM-enablement pass (2026-07-24): loopback-allow + admin seeding

Gates patched (same 西游记-lineage shapes as `mhxy`/`mohuanshiji`;
loopback = `127.0.0.1`, any `127.*`, or an empty/malformed
non-dotted-quad string, which is what current WASM builds return):

- `adm/daemons/band.lpc` — `is_banned()`, `create_char_banned()`,
  `is_strict_banned()` short-circuit return 0 for loopback;
  `allow_multi_login()` returns 1000 for loopback.
- `adm/daemons/logind.lpc` `encoding()` — new `local_conn` flag; the
  `!ip_name` destruct and the "Non_number" IP-character-scan destruct are
  skipped for loopback/malformed IPs.
- `adm/daemons/ipd.lpc` `seek_ip_address()` — returns "本地连接" for
  loopback/short IPs instead of the `explode(ip,".")[1]` out-of-bounds
  throw (previously cosmetic-only under WASM here, now gone entirely).
- `adm/daemons/securityd.lpc` `match_wiz_site()` — loopback always passes
  wizard site restrictions.
- No `uptime()` startup gate or reconnect throttle in this lib (checked);
  the `kickout_time` 10-minute punishment timer kept (game design).

Admin account: `fluffos`, 登陆密码 `Mud@2026`, 管理密码 `Mud@2026admin`
(this lineage sets the admin/recovery password FIRST and requires the two
to differ), Chinese name 浮浮, granted `(admin)` via `/adm/etc/wizlist`
(normalized CRLF→LF). Verified: real-flow registration reaching 南城客栈,
re-login ("您使用了登陆密码成功登陆！"), `update /adm/daemons/band.lpc`
succeeds. Saves at `data/login/f/fluffos.o` + `data/user/f/fluffos.o`
(untracked, not gitignored — orchestrator must add; note this lib also
ships a large pre-existing tracked player base under `data/user/`, which
was left untouched). Fresh normal registration (秦风/testqa) re-verified
end-to-end and its saves removed. debug.log: only transient cold-cache
"Eval interrupted / Too long evaluation" lines during the first world
entry (lazy compiles of big content files; a warm-cache login+look+score
session afterwards added zero new error lines) — same known mega-content
shape as `mhxy`, not introduced by this pass.

## 深度功能测试 / Deep functional test (2026-07-24, round two)

First real *playthrough* pass on this lib (all prior passes verified only
registration + `look`/`score`/`quit` + admin login, or watched boot
output/WASM). Read `doc/help/newbie` in full first — it correctly named
the `fight`-vs-`kill` safety distinction, `apprentice`/`learn` syntax,
the general command set, and pointed at `help combat`/`help menpai`.
Played as an ordinary new player through registration, exploration, a
real (non-lethal) `fight`, organic skill-learning and sect-joining, a
shop `list`/`buy` attempt, a real `quit` (including mid-combat), a real
wall-clock-gap reconnect via the restore/login path, native driver
(`build-debug`). Found and fixed **three** distinct bugs, one of which
is a genuinely new class for this project's catalog.

**Test characters** (both kept, not cleaned up, as representative
playthrough evidence):
- id `linqx`, Chinese name 林晓月, login password `Login5678` (admin/
  recovery password `Adm12345`), female — the main playthrough
  character. State: apprenticed to 秦富 (Qin Fu, 将军府/General's-
  Mansion sect, "将军府第四代弟子"), learned `force` (内功心法) to
  level 1 via the organic teacher-NPC path, survived a `fight` against
  a wandering `jieding xiaoseng` NPC, quit mid-combat cleanly, and
  relogged in (via the restore/full-login path, a real wall-clock gap
  later) with sect/skill/inventory state all intact. Saves:
  `work/data/user/l/linqx.o`, `work/data/login/l/linqx.o`.
- id `linsuz`, Chinese name 林素姿, login password `Login5678`, female —
  a second, independent character used specifically to re-verify the
  reconnect/gift-wizard fix (below) end-to-end from a clean registration
  with no prior state. Saves: `work/data/user/l/linsuz.o`,
  `work/data/login/l/linsuz.o`.

Several other ids (`linshuang`, `linxue`, `linxue2`, `linxueqi`,
`linxueb`) were created and abandoned during trial-and-error discovery
of this lib's exact registration-prompt sequence (id must be 3–8 plain
English letters, no digits — several attempts failed that check) and
their save files were deleted before finishing; not left behind.

### Bug 1 (NEW bug class): reconnecting mid gift-allocation permanently strands a new character with every command silently blocked

**File:line of the fix: `obj/user.lpc`'s `reconnect()` (~line 252);
structural root is `adm/daemons/logind.lpc`'s `enter_world()` (the
`no_gift` → `move("/d/wiz/init")` routing) and `d/wiz/init.lpc`'s
`init()` (schedules the auto `"start"` trigger only on the room's
original entry).**

- **Symptom**: a brand-new character's very first interactive step
  after registration is a mandatory gift-point-allocation wizard, run
  by `/d/wiz/init.lpc` — a special "limbo" room every new character is
  moved into, whose `init()` (fired once, on that original `move()`)
  registers a catch-all `add_action("do_block", "", 1)` blocking every
  verb except `look`/`help`/`story`/`say`, and schedules a `call_out`
  that auto-runs the `"start"` command to show the point-allocation
  table via `input_to()`. If the player's connection drops (network
  hiccup, client crash — exactly the kind of thing that happens at
  registration time in the real world) before finishing that wizard,
  and they reconnect to the still-live (netdead) session, **every
  single command they type produces zero visible output** except
  `look` (which just shows the bare room short-description, no further
  content) — `score`, `i`, movement, everything is silently swallowed.
  Root cause: `input_to()` registrations do not survive a
  net_dead/reconnect cycle on this driver, so the pending gift-table
  prompt is lost; `reconnect()` (`obj/user.lpc`) is a much simpler code
  path than a fresh login and never calls `enter_world()`'s
  `no_gift`-routing again, so nothing re-triggers the auto `"start"`;
  and the room's own `init()` — which is what scheduled that auto-
  trigger in the first place — only fires on the room's *original*
  `move()`, not on a reconnect to an already-resident object. The
  account is **permanently stuck** — `do_block`'s catch-all (which
  *does* survive reconnect, since `add_action` bindings are unaffected)
  silently blocks everything else — unless the player happens to
  already know the undocumented internal `"start"` command (verified
  live: typing `start` manually resumes the wizard correctly, which is
  how this was first isolated as an `input_to`/reconnect-timing issue
  rather than a dead command_hook).
- **Why every earlier verification layer missed this**: registration
  smoke tests always complete the gift wizard in one continuous send
  batch (no realistic disconnect); boot-log watching never touches a
  second connection to the same character; and even this project's own
  round-two methodology's first instinct — "test `look` after
  reconnect" — reports success (a room short name renders!) unless you
  specifically ALSO test `score`/movement and notice they produce
  nothing.
- **Fix**: `obj/user.lpc`'s `reconnect()` now checks
  `query("no_gift") && base_name(environment(this_object())) ==
  "/d/wiz/init"` and, if so, calls `d/wiz/init.lpc`'s (already public,
  no visibility modifier) `get_start0(this_object())` — the exact same
  entry point the room's own `init()` would have scheduled, i.e.
  functionally identical to the player typing `start` manually.
  ```lpc
  // BEFORE:
  void reconnect() {
    set_heart_beat(1);
    set_temp("netdead", 0);
    remove_netdead_enemy();
    remove_call_out("user_dump");
    remove_call_out("do_net_dead");
    tell_object(this_object(), "重新连线完毕。\n");
  }
  // AFTER: (see obj/user.lpc for the full comment) — appends:
    if (query("no_gift") && objectp(env = environment(this_object()))
      && base_name(env) == "/d/wiz/init") {
      env->get_start0(this_object());
    }
  ```
- **Verified live, twice**: (1) reproduced the exact broken-reconnect
  symptom pre-fix with `linqx` (registered through gender selection,
  let the connection idle-close before the gift wizard, reconnected —
  `look` showed only the bare room name + the other stuck test
  characters' `<断线中>` player-list entries, `score`/`9`/`y` all
  silently produced nothing; manually typing `start` DID resume it,
  confirming the diagnosis). (2) Post-fix, reproduced the identical
  scenario twice more — once continuing `linqx` (reconnect now
  auto-shows the full gift table exactly as a fresh entry would) and
  once end-to-end from a brand-new registration (`linsuz`: register →
  let it idle-disconnect mid-wizard → reconnect → gift wizard
  auto-resumes correctly with no manual `start` needed → accepted
  defaults → reached 南城客栈 → clean `quit`). `debug.log` stayed at
  its pre-session line count throughout all of this (no crash, this bug
  is a pure silent-dead-end, not a crash).
- **Sibling check (per AGENTS.md's own instruction to check documented
  siblings before moving on)**: `libs/mohuanshiji/work/d/wiz/init.lpc`
  is a **byte-identical copy** of this exact file (confirmed via
  `diff`), and `libs/mohuanshiji/work/obj/user.lpc`'s `reconnect()` has
  the identical simple shape with no gift-wizard-aware guard — **this
  lib is very likely equally vulnerable and unfixed**; flagged for a
  future pass or the orchestrator to port this same fix (not fixed here
  — out of scope for this lib's own pass, and multiple agents may be
  working on `mohuanshiji` concurrently).

### Bug 2 (existing AGENTS.md §7.17 class, applied proactively): unbounded `init()`/`reset()` reentrancy — this lib has the identical vulnerable shape in 15 files

`std/room.lpc`'s `setup()` calls `this_object()->reset();` synchronously
as the last step of every room's `create()` — the exact structural
precondition for AGENTS.md §7.17 (found live on `xiyouji`). Grepped for
the vulnerable `create_identity()`/force-load-by-path shape
(`call_other(where, "???")`) and found it copy-pasted, byte-identical,
into **15** of this lib's ~16 sect/zone "senior disciple" entrance NPCs
(the 16th, `d/npc/zhangmen.lpc`, has the same `create_identity()`
function defined but its own `init()` never calls it, so it's inert —
checked, not fixed):

```
d/jjf/npc/zhangmen.lpc          d/qujing/kusong/npc/zhangmen.lpc
d/nanhai/npc/zhangmen.lpc       d/qujing/wudidong/npc/zhangmen.lpc
d/sea/npc/zhangmen.lpc          d/qujing/wuzhuang/npc/zhangmen.lpc
d/xueshan/npc/zhangmen.lpc      d/kunlun/npc/zhangmen.lpc
d/death/npc/zhangmen.lpc        d/shushan/npc/zhangmen.lpc
d/sanxian/npc/zhangmen.lpc      d/moon/npc/zhangmen.lpc
d/lingtai/npc/zhangmen.lpc      d/pansi/npc/zhangmen.lpc
d/death/npc/guiwang.lpc (calls the same "/d/death/new-walk2" room)
```

Applied the exact §7.17 fix, mechanically, to all 15 files plus
`std/room.lpc`:
1. `std/room.lpc`: `nosave int resetting_now;` guard at the top/every
   return path of `reset()`.
2. Each of the 15 files: `nosave int in_init_now;` guard around the
   whole body of `init()`.
3. Each of the 15 files' `create_identity()`: prefer
   `environment(this_object())` over the `call_other(where,
   "???")`/`find_object(where)` force-load when it already matches
   `where` by `base_name()`.

One mechanical mistake caught by compile-checking every edited file
with `lpcc` before restarting the driver (not just eyeballing the diff):
my first pass inserted the new `nosave int in_init_now;` declaration
between the two existing `inherit NPC;`/`inherit F_SAVE;` lines —
`Illegal to inherit after defining global variables.` — moved it after
both inherits. All 15 files plus `std/room.lpc`, `obj/user.lpc`,
`d/wiz/init.lpc` compile clean (`lpcc config.fluffos <file>`, checked
individually, zero `error:`/`Fail to load object` lines).

**Live verification**: walked a fresh `linqx` all the way to
`/d/jjf/front_yard2` (练武场, the room directly analogous to xiyouji's
`front_yard2` — houses this lib's `d/jjf/npc/zhangmen.lpc`, title "大唐
天下兵马大元帅") — first visit of this boot for that room, post-fix:
no crash, `debug.log` line count unchanged, exactly one `zhangmen` NPC
present (not a duplicated pair, which is what the unfixed bug produces).
Only `/d/jjf/front_yard2` was live-verified this way; the other 13
sect/zone rooms were fixed by code-shape match only, per this project's
own established practice for this exact bug class (§7.17's own writeup
did the same for 8 of xiyouji's 9 sects) — **honestly unverified live**.
**Suggestive supporting evidence found by accident**: during this same
session, `work/data/zhangmen/zhangmen_ao_guang.o` (the *East Sea Dragon
Palace* sect's persisted zhangmen-NPC save — `d/sea/npc/zhangmen.lpc`,
a room I never navigated to) got silently rewritten mid-session with
drastically degraded stats (`combat_exp` 1,200,000 → 100,000, all
skills 200 → a flat 60, `daoxing` 1,500,000 → 100,000) — consistent
with a duplicate, freshly-initialized clone's `create_identity()`/
`init_identity()` overwriting the good save via a background
heartbeat/wandering-bot visit, i.e. exactly this bug's signature,
happening on a sect I never touched. Reverted that file (pre-existing
tracked shipped data, not part of my intended fix, restored via `git
restore`) rather than "fix" it by hand — but it's worth citing as
independent evidence this bug class is real here, beyond the one room
directly reproduced.

### Bug 3 (NEW bug class): uncatchable eval-cost abort during the START_ROOM's cold first compile can permanently strand a logging-in player with no environment

**File:line: `adm/daemons/logind.lpc`'s `enter_world()` (~line 916,
the `!catch(load_object(startroom))` block) and its structural fallout
in `cmds/usr/quit.lpc` (~line 75).**

- **Symptom**: on a fresh driver boot, the very first real player to
  connect can hit a **caught-by-the-driver, shown-on-screen, uncatchable**
  runtime error during login:
  ```
  执行时段错误：*Can't catch eval cost too big error.
  程式：/adm/daemons/logind.lpc 第 916 行
  ```
  preceded by an ordinary `*Too long evaluation` trace rooted in
  `/feature/save.lpc`'s `restore()`, called (via `feature/vendor_sale.lpc`
  → `std/char/npcsave.lpc`) from `/d/city/npc/xiaoer.lpc`'s `create()`,
  called (via `make_inventory()`) from `/d/city/kezhan.lpc` (南城客栈,
  this lib's `START_ROOM`) — i.e. the START_ROOM's own **first-ever
  compile of this boot** cascades into populating it with the shopkeeper
  NPC, whose `restore()` (small save file, ~1.5KB — the *cost* here is
  the cumulative eval budget of the whole synchronous first-time compile
  chain, not one expensive operation) tips the eval-cost counter over
  the limit. Unlike an ordinary `*Too long evaluation`, this second,
  immediately-following error is explicitly marked **uncatchable** by
  the driver — it aborts `enter_world()` entirely at that exact point,
  skipping every line after it, **including the existing
  `if (!environment(user)) user->move(START_ROOM);` safety net a few
  lines further down** (a comment there, "by canoe 修改多物品时突然quit
  不能进mud Bug", shows the original authors already anticipated and
  patched a *similar*-shaped bug once — but that fallback is itself
  inside the same synchronous call and is just as exposed to this
  uncatchable-abort class). The player is left fully connected but with
  **`environment(me) == 0`** — `look` degrades gracefully ("你的四周
  灰蒙蒙地一片，什么也没有" — this lib's std look already handles a null
  environment), but **`quit` does not**: `message("system", ...,
  environment(me), me)` passes the literal integer `0` where `message()`
  requires a string/array/object, throwing `*Bad argument 3 to EFUN
  message()` and aborting `quit()` itself before it reaches `me->save()`
  — so the character is stuck with no room and can't even cleanly log
  out (though the character's on-disk save is unaffected, since the
  abort happens before `save()` runs).
- **Why every earlier verification layer missed this**: it is
  **specifically timing/cold-cache-dependent** — reproduces only when a
  real login happens to be the trigger that first forces `kezhan.lpc` to
  compile after a fresh boot (every one of this pass's dozens of earlier
  successful logins into `南城客栈` during this same session had already
  warmed that room from an earlier connection in the same driver
  process — this is the *first-visit-only* pattern this project's own
  §7.17 already established as a general risk shape, but manifesting
  here in the driver's *login* path rather than a room's `reset()`).
  Confirmed reproducing on a genuinely fresh boot, first connection.
- **Fix** (two parts — the second is defense-in-depth, not a substitute
  for the first):
  1. `adm/daemons/logind.lpc`: schedule a `call_out("verify_environment",
     0, user, START_ROOM)` **before** the risky `load_object(startroom)`/
     `move()` calls (not after — scheduling it after would be just as
     exposed to the same abort skipping past it). A `call_out` fires in
     its own fresh top-level context with its own eval-cost budget,
     independent of whether the call that scheduled it later aborts —
     this is the one part of the recovery that's actually guaranteed to
     run. The new `verify_environment()` function re-checks
     `environment(user)` and `move()`s to `START_ROOM` if still null (by
     the time it fires, the room that blew the budget the first time is
     normally already compiled — the abort hit expensive create()-time
     NPC population, not compilation itself — so the retry is cheap).
  2. `cmds/usr/quit.lpc`: guard the `message("system", ...,
     environment(me), me)` call with `&& environment(me)` so a null
     environment (from this bug, or any other future cause) skips the
     room-broadcast instead of crashing `quit()` outright.
- **Verified**: both files compile clean (`lpcc`, zero errors). Live
  reproduction of the *original* crash happened once, by chance, during
  a routine post-fix-for-Bug-2 verification boot (not deliberately
  forced) — confirming this is a real, reachable defect, not a
  hypothetical. **Could not deterministically re-force the exact race a
  second time** to directly observe the recovery path firing (it is
  inherently timing/system-load dependent — see the memory-growth note
  below for why this shared host's load may make the race easier to hit
  than on a dedicated machine); re-verified only that the fix introduces
  **no regression** — a normal fresh-boot `linqx` login → `look` →
  mid-session `quit` all worked correctly and cleanly after the fix,
  `debug.log` unchanged. The fix is architecturally sound by inspection
  (the `call_out` is provably scheduled before any of the risky calls,
  and `verify_environment()`'s logic is a direct, minimal generalization
  of the archive's own pre-existing "!environment(user)" defensive
  idiom used two lines below it) but this specific live-recovery path is
  **honestly not directly observed firing** — flagging per this
  project's own honesty standard rather than silently claiming full
  verification.

### Memory-growth investigation (informational — not fixed, not conclusively a bug)

Mid-session, the orchestrator force-killed a driver instance of this lib
that had grown to 8.2GB RSS and climbing, out of shared-host safety
concerns. Investigated afterward with tight self-imposed RSS caps
(killed my own test instances well before any risk threshold):
- A **completely fresh, idle boot with zero client connections**
  climbs steadily on its own — 44MB → ~140MB in about 2 minutes,
  ~400+ distinct files compiled purely from idle background activity,
  still climbing when I stopped it (self-capped at <1GB, well short of
  the earlier 8.2GB).
- Traced the cause: `jjhome/daemon/jj_manmade_npcd.lpc` runs a capped
  autonomous-bot population (`max_npcs = 14`, one new "人造人"/manmade-
  person bot spawned every 30s via `call_out("generate_npc", 30, ...)`
  until the cap is reached — **confirmed capped in code, not an
  unbounded spawn loop**), and each bot independently wanders the
  entire map via its own `heart_beat()`/`random_move()`, lazily
  compiling every room/NPC file it happens to walk into for the first
  time. With a 9096-file, heavy-content archive (matching this
  project's own established "mega-content lib" precedent, AGENTS.md
  §10.4), a small population of bots genuinely touring a very large map
  could organically account for several GB of steady-state compiled
  code + static data before plateauing, with no single unbounded loop
  responsible.
- **Honest conclusion**: population growth (the "generate_npc" cadence)
  is verifiably capped in code, ruling out the most obvious "unbounded
  spawn" bug shape. I did **not** have safe budget, under the
  orchestrator's explicit memory-safety directive, to run a boot long
  enough (my own observation window was capped at a few minutes/<1GB)
  to see the file-compile-driven growth actually **plateau** — so I
  cannot rule out this eventually stabilizing at a large-but-bounded
  footprint (my working hypothesis, consistent with precedent
  elsewhere in this project) versus some other, subtler unbounded
  growth I didn't isolate. Recommend a future pass do a dedicated,
  strictly RSS-capped (auto-kill past e.g. 2GB, unattended-safe) long-
  sit test specifically to settle this, rather than treating my
  partial observation as either a clean bill of health or a confirmed
  bug.

### What was tested and confirmed working

- **Registration**: real Chinese name (林晓月/林素姿), full flow (age
  gate → rules → `new` → English id, 3–8 plain letters only → Chinese
  name → admin password ×2 → login password ×2, must differ from admin
  password → email → gender → gift-allocation wizard `9`/`y`) — reaches
  南城客栈 correctly.
- **Movement/exploration**: walked from 南城客栈 through 朱雀大街 → 十字
  街头 → 青龙大街 (×2, different rooms sharing a short name) → 将军府
  (jjf gate, gated by an `answer 拜师` challenge from 秦安) → 练武场
  (front_yard, 秦富's teaching ground) → 练武场 (front_yard2, the
  zhangmen NPC's room) and back — all room descriptions, exits, and NPC
  lists rendered correctly; read room `.lpc` source (`d/city/kezhan.lpc`
  etc.) and used a small BFS script over every room's `set("exits", ...)`
  mapping to compute exact shortest paths rather than guessing blind.
- **Character info**: `score`/`i`/`hp` all correct at every stage
  (fresh, post-gift, post-sect-join, post-skill-learn, post-relogin).
- **Combat**: `fight` correctly rejected in the no-fight 南城客栈 zone
  ("这里禁止战斗"), correctly reports "你想攻击谁？" for a missing
  target, correctly lets a `"friendly"`-attitude shopkeeper NPC decline
  ("看起来董朴升并不想跟你较量"), and produced a full turn-by-turn
  combat exchange against a `"peaceful"`-attitude (but not
  `accept_fight`-excluded) wandering NPC — matches `doc/help/concepts/
  combat`'s documented `fight`-is-non-lethal model. **No dedicated
  training-dummy object found reachable in-game**: `d/city/obj/muren.lpc`
  (and two further copies) implements exactly the bxsj/xiyouji-style
  "mirror the attacker's stats" safe-sparring `accept_fight()`, but
  grepping the whole lib found **no room that actually places/clones
  it** — it looks like shipped-but-orphaned content (or a wizard-only
  manual `clone_object`), not a naturally-reachable newbie mechanic in
  this lib; used an ordinary weak wandering NPC for the live combat
  test instead, per `help newbie`'s own fallback advice ("你大体上可以
  根据他们的姓名称呼来判断他们的强弱").
- **Skills**: organic teacher-NPC path — `d/jjf/npc/qinfu.lpc` (秦富,
  reached via the jjf sect gate) unconditionally teaches `skills qin
  fu` / `learn <skill> from qin fu`; learned `force` (内功心法) to
  level 1, confirmed via `skills`.
- **Sect/faction join**: `apprentice qin fu` (organic path) succeeded
  unconditionally (`qinfu.lpc`'s `attempt_apprentice()` has no gating
  beyond "not already jjf"), correctly updated `score`'s 门派/师承
  fields and title to "将军府第四代弟子" — matches the analogous
  `xiyouji` sibling's own worked example almost exactly (same sect
  family, same auto-recruiting steward-NPC pattern, same generation
  title format).
- **Shop**: `list`/`buy <item> from <npc>` at 董记当铺 both dispatch
  and render correctly (price list, correct-format prices); the actual
  purchase (`buy huasheng from xiao er`) correctly failed with "你的钱
  不够" (insufficient funds) — **not completed live**, since new
  characters start with zero money by design (`help newbie` explicitly
  tells new players to beg established players for starting cash, not
  to expect any) — this is deliberate game design, not a bug; the shop
  mechanism itself (listing, price parsing, funds check) is confirmed
  working.
- **Quit/relogin persistence**: `quit` mid-combat handled cleanly
  (dropped two low-value unflagged items — the archive's own
  established ES-II-lineage anti-hoarding design, matching the `bxsj`
  sibling's documented behavior exactly, masked on full relogin by
  `logind.lpc`'s unconditional starting-clothes re-grant); real
  wall-clock gap (~2 minutes, via short interleaved `sleep`s plus other
  work, not a blocked long sleep) then reconnected via the full
  restore/login path (distinct from netdead-reconnect, per AGENTS.md
  §10.1) — sect membership, learned skill, and inventory all correctly
  persisted.
- **`debug.log` discipline**: grepped for new lines after every single
  `quit` throughout this session, not just after login, exactly per
  the §10.7 lesson — genuinely caught nothing new from ordinary play
  (both new bugs found here were caught by *other* means: direct
  reconnect-state inspection for Bug 1, an on-screen — not
  debug.log-only — crash trace for Bug 3).

### Not verified live (explicit, not silently skipped)

- **Death/respawn**: not reached. `jieding xiaoseng`'s far higher
  skills (79 dodge/parry vs. `linqx`'s single level-1 `force`) made a
  loss plausible with more turns, but the session was cut short by the
  memory-growth investigation and the Bug 3 discovery/fix, which
  consumed the remaining time budget. Code review only:
  `cmds/usr/quit.lpc`/`std/char.lpc`'s death-handling paths were not
  read in this pass.
- **8 of the 9 remaining §7.17-shaped sect-entrance rooms** (`d/nanhai`,
  `d/sea`, `d/xueshan`, `d/death`, `d/sanxian`, `d/lingtai`, `d/pansi`,
  `d/kunlun`, `d/shushan`, `d/qujing/{kusong,wudidong,wuzhuang}` — 12
  total beyond `d/jjf`, fixed by code-shape match only, not walked to).
- **Bug 3's recovery path** (the new `verify_environment()` call_out
  actually firing and repairing a null environment) — the *original
  crash* was directly observed once, but the fix's own recovery branch
  was not directly observed firing a second time, for the reasons
  detailed above.
- **`mohuanshiji`'s equivalent of Bug 1** — flagged as very likely
  present (byte-identical shared file confirmed) but not fixed there,
  out of scope for this lib's pass.

### Process-hygiene note (self-reported)

Early in this session, before fully internalizing AGENTS.md §10.5's
"kill by exact PID, verify cwd first" rule, I ran `ps aux | grep driver`
after a background driver of mine appeared to have died (a stray
SIGTERM — see below), saw two `driver config.fluffos` processes, and
killed both by PID **without checking their `cwd` first**. Both turned
out to belong to other libs (`xuanjianlu`, `shzs`) — i.e. two
other agents' sessions, not mine. New processes for those same two libs
appeared moments later (either those agents' own retry logic, or purely
coincidental relaunches by their sessions — I have no way to tell which
after the fact). Flagging this prominently rather than burying it: if
either of those sessions lost work because of this, that's on this
session's account. From that point on I verified `readlink -f
/proc/<pid>/cwd` before every kill. Separately (and unrelated to that
mistake): this lib's own driver was killed by a genuine external SIGTERM
at least twice during this session even when launched via the tool's
`run_in_background` option — matches AGENTS.md §10.5's already-documented
"stray SIGTERM between tool calls" environment quirk; not a mudlib bug.

### Fail-closed retrofit (2026-07-24)

Same correction as the sibling `mhxy`/`mohuanshiji`: the loopback
carve-out originally ALSO treated any empty/non-string/unparseable IP as
trusted-local (fail-open, defensive against an older WASM
`query_ip_number()` bug now fixed upstream). Tightened to strict loopback
only across `band.lpc` (×4), `securityd.lpc`'s `match_wiz_site`,
`ipd.lpc` (falls back to "未知地区" for unparseable input instead of
"本地连接"), and `logind.lpc`'s `local_conn` flag. Re-verified loopback
login, `look`, `update`, and quit all still work after tightening.

### `logind.lpc`'s `do_counter()`: the AGENTS.md §7.9 fresh-checkout bomb, live on the published site (2026-07-29)

Reported live: the WASM page at mudlibs.fluffos.info/rzrmud/ was
permanently stuck at "connecting…" — `fluffos_connect()` genuinely
returning -1, traced via the Logs tab to
`new_conn_handler: logon() on object obj/login#0 has failed` with the
underlying error `*Bad argument 1 to sscanf, Expected: string Got: 0`
inside `do_counter()` (`adm/daemons/logind.lpc:1152`, called from
`logon()` via `encoding()`):

```lpc
int do_counter() {
  int number;
  string file;
  file = read_file(FileName);   // FileName = "/adm/daemons/UserNumber"
  sscanf(file, "%d", number);   // crashes when read_file() returns 0
  ...
```

`UserNumber` (the visitor counter) is gitignored runtime data
(`libs/*/work/adm/daemons/UserNumber` in the repo `.gitignore`), so it
never exists in a fresh checkout — including the CI runner that packs
the WASM site. It happened to exist on this session's own local disk
(leftover from earlier local testing), which is exactly why every prior
local verification pass here missed it: `read_file()` only returns 0
(triggering the crash) when the file is genuinely absent, and locally it
never was. Textbook instance of the exact class AGENTS.md §7.9 already
catalogs, just not one that had been found in this lib specifically
before. Fixed with the standard `stringp()` guard; re-verified against a
freshly packed local site with the file deliberately moved aside
(reproducing the real fresh-checkout condition) — connects and reaches
the registration prompt cleanly. Three more copies of the identical
`do_counter()` exist (`u/canoe/logind.lpc`, `u/canoe/lbak.lpc`,
`adm/daemons/log_bak.lpc`) but none are inherited/loaded by anything —
wizard-workspace backups, left alone per the standing "don't fix dead
code" policy.

## §7.86 跨库扫描修复（留言板 `post` 崩溃）

- **`BBS_BOARD`、`BULLETIN_BOARD` `inherit` + 多余 `replace_program()` 致命形状（AGENTS.md §7.86，`post` 命令崩溃）**：全档案 36 处命中，已删除多余的 `replace_program(...)` 调用（保留 `inherit`），逐文件保留原有行尾格式（CRLF/LF 按文件原样）。本次为跨库 §7.86 扫描修复（触发原因：该 bug 已在 6+ 个互不相关的血统家族独立确认，属于近乎普遍的拷贝粘贴模式），仅做编译检查（驱动干净启动、端口正常监听），未做完整 §10.7 深度游玩测试。

## 深度功能测试第二轮 / Deep functional test round two (2026-08-15, post driver-upgrade re-test)

驱动于 2026-08-12 升级（引入 PR #1343/#1344、`quest_times` 语料修复）
后的重测。独立复核第一轮（2026-07-24）的三处修复均仍在代码中：`obj/
user.lpc::reconnect()` 的礼物精灵恢复补丁、`do_counter()` 的
`stringp()` 防护、`log_error()` 的大小写无关 `"arning:"` 警告过滤门
（这处已经是正确写法，未触发本 session 在 `nt1` 上踩过的小写坑）。

### 标准检查清单发现并修复的问题

- **`config.fluffos`**：`maximum evaluation cost` 从 `400000`（已知风
  险区间）提升到 `5000000`。
- **`adm/simul_efun/file.lpc`**：`log_file()` 原本直接
  `write_file(LOG_DIR + file, ...)`，没有 `assure_file()` 目录预建保
  护；补上调用及前向声明（`log_file()` 定义在 `assure_file()` 之前，
  本驱动不容忍未声明的前向调用）。`cat()` 补上 `read_file() || ""`
  空值防护。
- **`cmds/wiz/update.lpc`**：已有 `environment(me) &&` 防护（§7.106），
  无需修复。
- **确认无 `adm/daemons/closed.lpc`**：本档案属于 ES II wade 血统
  （非 NT/nitan 血统），不受 §7.107（`nt1` 本轮发现的闭关精灵未捕获
  异常类）影响。

### 现场验证

驱动干净启动（`build-debug`），以管理员账号 `fluffos`/`Mud@2026` 登
录，确认 `目前权限：(admin)`，落地既有存档房间"南城客栈"（确认账号
存档正确持久化，无 `nt1` 那种"注册未满 30 分钟强行 kill 驱动导致密
码从未落盘"陷阱——本档案的账号是早前 pass 正常 `quit` 播种的，本轮
只是复用）。`update /adm/daemons/logind` 成功，确认
`file.lpc`/`config.fluffos` 两处修复编译干净、不影响正常巫师指令。
两次快速重连（各自独立 `fluffos`/`Mud@2026` 登录）均正确显示
`目前权限：(admin)`，`quit` 均产生正常告别提示与断线。`debug.log` 全
程检查（1283 行）：仅 4 处无害的宏定义/未使用变量相关误配匹配，无真
实错误。

### 本轮修改的文件

- `config.fluffos`
- `work/adm/simul_efun/file.lpc`

## §7.100 sweep (2026-08-19)

Fixed the corpus-wide `inherit ROOM; ... replace_program(ROOM);` redundant-replace bug (AGENTS.md §7.100). 262 live occurrences deleted: 261 via scripted sweep (`fix_710_room.py`), plus 1 hand-fixed roommaker-tool template (`obj/roommaker.lpc`, simple string-builder variant). 7 already-commented-out instances left untouched. No real `.lpc` source found under `work/data/`. Verified via `build-debug` driver boot: clean compile, port 40020 listening, zero new "cannot replace"/"cannot bind" debug.log lines.

## §7.30 uninitialized-mapping accessor sweep (2026-08-20)

Corpus-wide mechanical sweep of the `feature/skill.lpc` shared-lineage
bug (confirmed independently on `xiakexing2017`/`jqxz2015`/`haiyang2`
via round-four testing): 3 accessor(s) in this file returned a raw
never-initialized `mapping` instance variable (defaults to `int 0`,
not `([])`, until first assigned), crashing any unguarded
`keys()`/`sizeof()`/indexing caller for a fresh/untrained character.
Fixed at the accessor level (`mapp(x) ? x : ([])`) per the documented
remedy. Verified via `lpcc --batch` static compile check only (not a
live boot) as part of a large mechanical sweep; not individually
functionally re-tested live on this lib.


## AGENTS.md §7.19 fix: enable_player() reentrancy from init()

`feature/command.lpc`'s `enable_player()` (wrapper around
`enable_commands()`) was reachable from an NPC's `init()` (via the
shared `std/char.lpc` `setup()` chain), and `enable_commands()` is only
safe to call from `create()` -- calling it again on an object already
`living()` makes the driver re-invoke that same object's `init()` as a
side effect, which recursed back into `enable_player()` on the same call
stack until "Too deep recursion" aborted the boot on a room's first-ever
visit. Fixed with a true reentrancy flag (`in_enable_player_now`, set at
entry, cleared before every return), NOT a `living()`-gated guard --
`disable_player()` in the same file legitimately re-calls
`enable_commands()` while already `living()` (sleep/wakeup via
`cmds/std/sleep.lpc`, revive via `feature/damage.lpc`), which a
`living()` guard would silently break. Verified via `lpcc --batch`
single-file compile check (PASS). Part of the corpus-wide §7.19 sweep
(Batch C).

## 深度功能测试（§10.7，2026-10-04）— negative range ends

`scripts/lpc_fix_negative_ranges.py`: 5 line(s) in 2 file(s) count a range from the end with `<` (`x[a..-1]` -> `x[a..<1]`, `x[-2..]` -> `x[<2..]`; KB 06 §7.209). In this driver a negative constant end gave `""` / `({ })` and a negative start the whole value, so each of these returned the wrong slice; the compile warning `A negative constant as the second element of arr[x..y]` is gone from the files that compile. Range lvalues (`s[0..-1] = text`, the prepend idiom) are left alone. A paired compile of the changed files at HEAD and in the working tree showed no new error.

## 深度功能测试（§10.7，2026-10-05）— here-document terminators

`scripts/lpc_fix_heredoc_terminator.py --all --apply`: 1 here-document block(s) repaired (1 with the terminator glued to the last text line, 0 with it indented), so `End of file in text block` no longer hides the room or object behind them: `d/moon/bedroom.lpc`. The terminator must start its line (the lexer's own test, KB 04 §6.10); a glued one lost its newline in the GBK -> UTF-8 conversion together with a half character, which stays out.

## 深度功能测试（§10.7，2026-10-05）— tail() simul_efun

`scripts/lpc_add_tail.py --apply`: `cmds/wiz/tail.lpc` calls `tail(file)`, an efun of the MudOS this archive ran on that FluffOS does not have (`Undefined function tail`: the command did not compile). `adm/simul_efun/file.lpc` now defines `void tail(string file)`: the last 10 lines of the file, written to the player. Load check (HEAD against the working tree): 1 of the 1 tail command file(s) failed to load at HEAD, all load now, and the simul_efun file loads. KB 04 §6.2.

## 深度功能测试（§10.7，2026-10-05）— 任务表里的 `.c` 路径与任务守护进程的防护

`scripts/lpc_dynamic_rows.py`：`d/obj/quest/dynamic_location`、`d/obj/quest/dynamic_quest` 里 263 行写的是原档案的 `.c` 路径。转档时文件已改名 `.lpc`，而显式后缀按原样解析，`load_object("/d/x.c")`、`new("/d/obj/quest/x.c")` 返回 0 且不报错（KB 03 §4.2，KB 06 §7.220），所以 `adm/daemons/questd.lpc` 读到的每一行都加载不出来：随机任务和任务物品从未生成，在 `create()` 里直接对结果调用 `tar->set()` 的版本还会崩溃，连带加载它的 cron 守护进程和 `give` 的任务钩子。这些行已改为 `.lpc`；另有 4 行指向的文件两种后缀都不存在（档案缺内容），保持原样。
`scripts/lpc_dynamic_quest_guard.py`：1 处 `spread_quest()` 调用（`init_dynamic_quest()` 的循环里）包进 `catch()`，缺失的任务物品或编译不过的房间只跳过那一个任务，守护进程照常加载、其余任务照常生成。
验证：`adm/daemons/questd.lpc`和 cron 守护进程在新进程里加载（HEAD 一次，工作树三次，选房是随机的）：HEAD 通过 1 个，工作树三次分别通过 2、2、2 个（共 2 个），无回退；`adm/daemons/questd.lpc` 原先加载失败，现在加载成功。

## 深度功能测试（§10.7，2026-10-05）— 房间列出的物件缺档时房间照常加载

房间基类 `std/room.lpc`：`make_inventory()` 用 `catch()` 包住 `new(file)`，做不出来就返回 0；`reset()` 的 `case 1:` 拿到 0 就跳过这一项（`if (!objectp(ob[list[i]])) break;`）。档案里没有的 NPC 或物品（或 `create()` 出错的物件）原先会让列出它的房间整个加载失败（`Bad argument 1 to environment()`，或对 0 的 `call_other()`），连带这个房间后面的区域；现在房间照常加载，只是少了那个物件，下次 `reset()` 再试（KB 05 §7.25；`scripts/lpc_resilient_room.py`、`scripts/lpc_room_reset_guard.py`）。
验证：探针（`scripts/lpc_room_reset_probe.py`：房间基类列出一个不存在的物件，再调用 `reset()`）HEAD 单件 崩溃、多件 崩溃，工作树 单件 OK、多件 OK。

## 深度功能测试（§10.7，2026-10-07）— 编译警告整理

`scripts/lpc_warnings.py rzrmud --fix` 加 `scripts/lpc_fix_no_effect.py --apply`：无用局部变量、`varargs`、转义等，共改动 932 个 `.lpc` 和若干 `.h`；`d/dntg/doushuai/bgl1.lpc`、`u/canoe/yaoguai.lpc` 的 `for (n == 0; ...)` 改成 `=`，两份 `xuanyuan-archery.lpc` 删去什么也不做的 `(: throw_weapon :);`，`dns_master.lpc` 把 `#if PREF_* & SVC_TCP` 移到 `if` 外面。
HEAD 与工作树分别加载（新进程）：910 -> 910 通过，无回退；改过的头文件的 372 个包含者 358 -> 358 通过。`d/city/npc/vikee.canoe.lpc` 把 `case` 写成 `cast`，是没人引用的旧副本，未动。

启动时警告 98 -> 0；新进程登录正常。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 1 处比较、0 处去后缀（如 `cmds/usr/cskill.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 17 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 31 个，只在 #if 分支用的声明移进分支 0 个文件；改动 38 个文件，HEAD 与工作树各载入一次无回退（38 objects; HEAD PASS 37, tree PASS 37; regress 0; newly loading 0），这些文件的警告 141 -> 93。

## 深度功能测试（§10.7，2026-10-12）：vikee.canoe.lpc

- `d/city/npc/vikee.canoe.lpc`（及 `npc/npc/` 副本）：`cast "mace" :` 是 `case` 的笔误，整份文件从不编译；改正后可载入（这是 `vikee.lpc` 的旧副本，无人引用）。

## 深度功能测试（§10.7，2026-10-12）：编译警告收尾

可编译文件中的编译警告 95 → 0（剩下 2 条在 `u/vikee/10.10/score.lpc` 及其 `d/penglai/_._/` 副本里，这两个文件后半截每行末字符丢失，本身编译不过，不在范围内）。不加 pragma，逐条在源头修；与 shenmo 同日第二轮的同名文件用 `lpc_twin_port.py` 搬过来（7 个文件逐 token 相同），其余手改。

**发现的真 bug：**
- `d/obj/cloth/jiasha.lpc` 锦镧袈裟同时继承 `CLOTH` 与 `F_UNIQUE`，两边都有 `init()`，驱动只用 unique 的那份，袈裟不能 `tear`；补一个两份都调的 `init()`（shenmo 同法）。

**其余：**
- 8 处冗余 `inherit F_CLEAN_UP;`（`NPC`/`sserver`/`blade` 基类已带）删去。
- `d/kaifeng/ground.h` 与 `u/yesi/leitai1-4/ground.h` 的三张表被 `ground0.lpc` 与继承它的 `ground1/2/3.lpc`、`ground.lpc` 各 include 一遍（60 条重复声明）：沿用 xiyouji 的 `GROUND_TABLES_INHERITED` 做法；五份 `npc/colors.h` 经 `quest.lpc` 被 `quest_*` 各带进一次：加 include 保护。
- `feature/alias.lpc` 统计命令频率的 `nosave int last_time` 与存档 NPC `d/city/npc/sanhua-counter.lpc` 自己要存盘的 `last_time` 同名：改基类这份为 `last_cmd_time`，存档键不变。
- `d/city/npc/yg/yaoguai.lpc` 重复声明基类 `d/dntg/yunlou/npc/yaoguai.lpc` 的 `yaoguai_type` 却从不读写：删去叶子这份（11 条警告）。
- `jjhome/npc/manmade_npc.lpc` 自己的 `heart_beat()` 用的 `tick` 与 `std/char.lpc` 的 `nosave tick` 本来就是两个变量：叶子改名 `hb_tick`（仍 `nosave`），行为不变。
- `d/dntg/lijing/lijing.lpc` 的 `int die()`/`int unconcious()`（不死不晕）在 `void` 基类上：改 `void`，没有调用者读返回值。
- `d/obj/newitem/newarmor/cloth.lpc` 注释写明要让 `NEWITEM` 的 `init()` 盖过 `CLOTH` 的：照驱动原来的选择写出 `init() { newitem::init(); }`。
- 五份 `npc/reporting.lpc` 的未用局部 `str` 注释掉。

改动的文件、引用改动头文件的文件与 include `quest_*` 的 NPC 共 153 个对象，HEAD 与工作树各载入一次：HEAD PASS 82，tree PASS 82，regress 0；FAIL 两边相同，都是 include 片段（`quest*.lpc`）或 `npc/old/` 旧稿。`lpc_audit_removed_locals.py` 0 处待看。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。9 个文件 9 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。

- 2026-10-14：`obj/npc/smartnpc.lpc` 的 `error("…" + family) break;` 少了分号；补上。之后还缺 `WEAPON_SKILL` 宏（内容缺失，未补）。

- 2026-10-14：2 个文件用了颜色宏（`HIW`、`NOR`）却没有 `#include <ansi.h>`（首个错误 `syntax error, unexpected L_STRING`）；开头补上（KB 04 §6.1、§6.3）。新进程比对 HEAD 与工作树：2 个对象，新增载入 2，回退 0。

## 转码吃掉的引号（2026-10-15，KB 03）

原档在右引号前有一个孤立的 GBK 前导字节，转 UTF-8 时连引号一起丢了（如 `return name + HIM "发作身亡了;`），字符串一直延续到后面，文件编译失败：`/d/obj/books-nonskill/hmeng014`。补回引号（`scripts/lpc_fix_eaten_quote.py`）。

## 空手使用兵器绝招（2026-10-15，KB 06 §7.246）

`perform` 指令允许直接点名招式（如 `perform stick.ban`），这些绝招读了 `me->query_temp("weapon")` 却从不检查，空手时 `weapon->name()` 报错（有的已先扣了内力）。在赋值后补 `if (!objectp(weapon)) return notify_fail("你必须手持兵器才能使用这一招。\n");`（`scripts/lpc_fix_perform_weapon.py`）：`yange-blade/dmyg`、`yueya-chan/feicha`。

## 技能名拼错（2026-10-15，KB 06 §7.249）

`query_skill()` 里的技能名拼错了，或用的是本库改名前的旧名；本库没有这个技能，调用永远得 0：门槛（`< N` 就拒绝）永远过不去，相关功夫或绝招学不了、用不了；内功互斥（`> N` 就拒绝）从不生效；公式里这一项一直是 0。经汉字名（提示文字或中文名词典）或纯拼写差异（`_`/`-`、少一个连字符、相邻字母颠倒）核对后，改为本库的技能名（`scripts/lpc_fix_skill_typo.py`）：`sanqin-jiang`→`sanqing-jian`（`/daemon/class/zhenyuan/sanqing-jian/sanqing`）。

## 用兵器的绝招空手施展时报错（内联写法）（2026-10-15，KB 06 §7.246）

绝招不存兵器变量，直接写 `(me->query_temp("weapon"))->query("name")`（或在拒绝判断里写 `(weapon = me->query_temp("weapon"))->query("skill_type")`），之前又没检查兵器：空手 `perform` 时报 `Bad argument 1 to EFUN call_other()`，内力等往往已经扣掉。在第一次用到它的那条语句前补上“你必须手持兵器才能使用这一招”的拒绝（`scripts/lpc_fix_perform_weapon.py`）：`liangyi-sword/yin`。

## NPC 带着本库没有的物品，载入失败（2026-10-15，KB 06 §7.73）

10 个文件、12 处在 `create()` 里 `carry_object("<本库没有的文件>")->wear()`（或 `wield()`、`set_amount()`），多是从别的系统搬来的 NPC 用了原系统的物品路径（最常见：`/d/obj/cloth/cloth`、`/d/obj/weapon/staff/tc_staff`、`/d/city/npc/obj/changqiang`）。本库 NPC 基类 `std/char/npc.lpc` 的 `carry_object()` 第一句是 `if (file->query_unique())`，对不存在的文件直接 call_other，驱动在这里报 `call_other() couldn't find object`，`new()` 来不及返回 0，所以只要 NPC 带着一件本库没有的物品就载入不了（调用处加判断对它无效）。在它前面补 `if (!objectp(load_object(file))) return 0;`（`--base`），缺的物品就跳过，NPC 照常载入；上面那些调用处同样改成带判断的块（基类以后改回去也不怕）。载入检查：改动的文件改前能载入 1 个，改后 9 个（8 个原来载入不了），没有退步；其余 2 个另有原因（多为 `set_skill()` 了本库没有的武功）。

## 去掉的预定义宏 `SAVE_EXTENSION`（2026-10-18，KB 04 §6.11）

老版 MudOS 给每个 LPC 对象预先定义了 `SAVE_EXTENSION`（`".o"`）；FluffOS 的 ChangeLog（COMPAT_BUSTER 一条）把它删了，改用 `__SAVE_EXTENSION__`。本库没有自己 `#define` 这个宏，用到它的文件一律 `Undefined variable 'SAVE_EXTENSION'`，整个对象载入不了。改成 `__SAVE_EXTENSION__`（`scripts/lpc_fix_predefined_macro.py`）：`adm/daemons/network/netmail.lpc`。`netmail` 是网络邮件守护进程（本库缺 `mailer.h` 等头文件，改后仍载入不了）。改后用 `lpcc` 逐个载入这些对象：0 个通过，1 个还有别的错误（`adm/daemons/network/netmail`：/adm/daemons/network/netmail.lpc:17: error: Cannot #include mailer.h）。

## 蓬莱三星的 `ref()` 是保留字（2026-10-18，KB 04 §6.14）

福星、禄星、寿星（`d/penglai/npc/`）里有一个函数叫 `int ref ()`，`call_out("ref", 20)` 去调它；`ref` 在 FluffOS 里是关键字（引用），`unexpected L_REF`，三个 NPC 都载入不了。函数和 `call_out` 都改叫 `reff`（本系里 dtxyzjb、zitengzhan 早就这么改，`call_out` 却没跟着改）：`d/penglai/npc/luxing.lpc`、`d/penglai/npc/shouxing.lpc`。改后载入：2/2 通过。

## `d/moon/obj/poem` 两句诗丢了收尾的引号（2026-10-18，KB 03 §4.6）

`string *poem` 数组里 `"不放玉花飞堕地，留在广寒宫阙。,` 和 `"把酒送春春不语，黄昏却下潇潇雨。,` 的收尾引号没了（转码时跟半个汉字一起丢了），下一行的开引号把字符串合上，后面的诗句成了代码：`Illegal character 0xe6`，整个物件载入不了。补回 `",`。载入：通过。

## `d/shendian/obj/niepan` 的收尾引号变成了私用字符（2026-10-18，KB 03 §4.6）

`set("long", HIR"……五种符号<U+E4D4>NOR);` 里本该是 `"` 的位置是一个私用区字符（转码时半个汉字加引号被换成了它），`Illegal character 0xee`，整个物件载入不了。换回 `"`。载入：通过。

## `set_skill()` 遇到本库没有文件的武功不再抛错（2026-10-18，KB 06 §7.256）

`feature/skill.lpc` 里的 `set_skill()`、`map_skill()`、`prepare_skill()` 碰到没有武功文件的名字就 `error("F_SKILL: No such skill (…)")`，调用它们的 NPC `create()` 整个中断：NPC 载入不了，刷出它的房间也少一个人。本库有 6 个对象设了本库没有文件的武功（8 个名字，最多的是 `jinlong-strike`、`jinwu-blade`、`chanting`）。三处都改成 `return`：这一门武功不给、不映射，对象照常载入，只是少了它（缺的武功本身仍是内容缺口）。抽样载入这些对象：6 个里 5 个通过，其余 1 个停在别的错误上（`d/menggu/npc/long1`：*Inherited file '/d/newguai/snowtu/npc/super_npc' does not exist!）。（`scripts/lpc_guard_set_skill.py`）

## 补回本库没有的基类文件（2026-10-18，KB 04 §6.15）

下面这些基类本库没有，继承它们的对象（房间、NPC、物品）整批载入不了（`inherit XXX;` 的宏没定义，或者 `inherit "/std/…";` 的文件不在）。同系的库里有同名文件，两库有大量逐字节相同的文件（亲缘关系），所以从那边原样拷来，缺的宏补进全局头文件 `include/globals.h`：`/std/weapon/unarmed`（宏 `UNARMED`）←sjsh，2 个对象继承它，抽样 2/2 载入。每个基类补回后单独载入、再抽样载入使用它的对象，基类载不进来或者一个用户也载不进来的就撤掉（本库撤掉了它们，不再补）。（`scripts/lpc_restore_bases.py`）

## 武功名拼错的 NPC（2026-10-19，KB 06 §7.258）

`set_skill("kunlun-shnfa", …)`、`map_skill("dodge", "shaolin-shnfa")` 这样的调用把武功名拼错了：本库没有这个武功文件，有的是拼对的那个。以前这种 NPC 在 `create()` 里报 `No such skill` 载入不了；武功缺失时跳过之后它们能载入，可是少了那门武功（`set_skill` 被跳过，`map_skill` 映射不到，门派弟子用普通轻功/拳脚）。按核对过的对照表改正，共 14 处、14 个文件：`dagonforce`→`dragonforce`（4 处）、`lahua-shou`→`lanhua-shou`（3 处）、`hellfire_whip`→`hellfire-whip`（2 处）、`dragon-step`→`dragonstep`（2 处）、`yange_blade`→`yange-blade`（1 处）、`changqaun`→`changquan`（1 处）、`cuixi-zhang`→`cuixin-zhang`（1 处）。（`scripts/lpc_fix_skill_names.py`）

## 调用了父类没有的函数的对象（2026-10-19，KB 06 §7.259）

`::create();`、`::init();`、`return ::buy_object(who, item);` 这类调用写的是父类里有这个函数的版本；本库的父类没有，旧驱动把它当空操作（返回 0），现在的驱动在编译时就报 `Unable to find the inherited function`，整个对象载入不了。单独成句的调用删掉，`return ::f(...)` 改成 `return 0;`（void 函数里是 `return;`），与旧驱动的行为一致。共 1 处、1 个文件：`::buy_object()`（1 处）。只改了出错原因全是这一类的文件；还带着别的错误（多半是父类本身没了）的文件没动，等父类补回后再看。（`scripts/lpc_fix_dangling_super.py`）

## 武功基类缺少 NewRandom()（2026-10-19，KB 06 §7.261）

基本武功（`boxing`、`houquan`、`westsword`、`taiji-quan` 等）用 `action[NewRandom(i, 20, level/5)]` 挑招式；`NewRandom()` 和它调用的 `sum()` 在别的库的武功基类里有，本库的 `/std/skill.lpc` 是更精简的版本，没有，于是这些武功全都报 `Undefined function NewRandom` 编译不过，有这门武功的人物只能空手。把这一对函数（115 个库共用的同一份文字）补进武功基类，受益武功 6 个：`/daemon/skill/boxing.lpc`、`/daemon/skill/houquan.lpc`、`/daemon/skill/taiji-quan.lpc`、`/daemon/skill/westsword.lpc`。（`scripts/lpc_restore_skill_helpers.py`）

## 全局头文件丢了 1 个宏（2026-10-19，KB 04 §6.16）

`/include/globals.h` 里没有定义 `NPC_D`，用到它们的物件（名单里 1 个）编译时报 `Undefined variable`/`Undefined function`，整个物件载入不了（编译器在第一个未定义的名字上停下，后面的错误和警告都看不到）。同系的库在各自的头文件里都有这几行：照其中和本库共有文件最多的那个库，原样补到 `/include/globals.h` 最后一个 `#define` 之后，宏体里出现的路径在本库里都存在。名单里的物件除了这几个宏之外还有别的错误，暂时仍载入不了。（`scripts/lpc_restore_defines.py`）

## 出口指向不存在的房间（2026-10-19，KB 06 §7.257）

下列房间的出口写的文件不存在，而对面恰好只有一个房间的出口指回本房间，所以按对面的房间改正（笔误、大小写、路径少了一级）：

- `/d/qujing/wuji2/shandao3.lpc` 的 `west` 出口：`guankou` → `goukano`
- `/d/qujing/wuji2/shandao4.lpc` 的 `east` 出口：`guankou` → `goukano`

改后房间照常载入（与 HEAD 逐个对比，没有退步），出口现在指向存在的房间。

## RANK_D 对 0 的称呼（2026-10-19，KB 06 §7.273）

`adm/daemons/rankd.lpc` 的 `query_respect()`、`query_rude()`、`query_self()`、`query_self_rude()` 里 4 个函数开头补上 `if (!objectp(ob)) ob = this_object();`。NPC 在 `create()` 里写 `"…" + RANK_D->query_respect(this_player()) + "…"`（`inquiry` 对话、`chat_msg`），驱动自己跑 `reset()` 时没有人在场，`this_player()` 是 0。旧驱动里 `0->query("age")` 返回 0，称呼走默认分支；新驱动直接报 `Bad argument 1 to EFUN call_other()`，房间的 `make_inventory()` 吞掉错误，被打死的 NPC 再也刷新不回来。用 `scripts/lpc_reach_census.py --walk` 找到（xkx100 的武当弟子、一灯、汴梁书生…）；修在守护程序里，不动 1,800 个 NPC 文件。

## 补回丢失的标点（2026-10-19，KB 03 §4.6）

转换时丢掉的分号、逗号、引号或文件末尾的 `}`，共 1 个文件，修前 HEAD 载入失败。别的库里同路径的完好副本只比这里少几个标点，按它补回（括号里是那个库）：`/d/jz/npc/jiang.lpc`（dtxyzjb）。修后与 HEAD 逐个对比载入：这 1 个物件全部载入，没有退步（`scripts/lpc_restore_from_twin.py`、`lpc_fix_eaten_quote.py --comma`、`lpc_fix_eof_braces.py`）。

## 旧驱动的类型宽松：缺省参数、无类型形参、数组初始化、`class` 变量（2026-10-19，KB 04 §6.19、§6.20）

原来的 MudOS 把调用少传的参数补 0、把没写类型的形参当 `mixed`、不检查变量的声明类型与初始值，也允许变量叫 `class`；这个驱动在编译时全部拒绝，整个物件载入失败。修了 1 个文件：`/daemon/class/fuqiperform/perform.lpc`（`scripts/lpc_round_files.py` 的修复轮：调用处补写 `0`、无类型形参补 `mixed`、`string X = ({...})` 补星号、void 函数的返回值，以及 `class` 变量改名 `pick_class`）。逐个文件在 HEAD 和改后载入对比：这些文件里 1 个原来载入失败、现在载入，没有退步。

## `x != "a" || x != "b"` 和 `x == "a" && x == "b"`：同一个值的比较链永远成立/永远不成立（2026-10-20，KB 06 §7.282）

`if (arg != "wan" || arg != "丸") return notify_fail(...)` 对任何 `arg` 都为真，`dir == "south" && dir == "north"` 永远为假：条件下面的守卫要么永远拦、要么永远不拦。作者要的是“既不是 A 也不是 B”（`&&`）或“是 A 或 B”（`||`）。`!=` 链的 `||` 改成 `&&`（仅当条件下面是 `return` 的拒绝/守卫），`==` 链的 `&&` 改成 `||`（`scripts/lpc_fix_cmp_chain.py`）。改动：`/d/liandan/baihuagu.h`（1 处）。

## `member_array('/', str)` 改为 `strsrch(str, "/")`：字符字面量的 member_array 按字节搜索（2026-10-20，KB 06 §7.283）

`member_array('/', str)` 里的 `'/'` 是整数，驱动按 UTF-8 **字节**搜索，返回字节偏移（带第三个参数时起点也是字节）；最新的 FluffOS（923cdbc0）在字符串里有非 ASCII 文字时，对每个调用点警告一次（`Warning: member_array(int, string) searches BYTES`）。而 `str[0..idx-1]` 按字符切，中文字符串会在错误的位置截断。改为 `strsrch(str, "/")`（找不到同样返回 -1，按字符计数；`scripts/lpc_fix_member_array_char.py`，JSON 编码器等少数几处手改）。改动：`/adm/daemons/vrm_server.lpc`（1 处）。

## `call_out_info()` 的每一项只有 3 个元素（2026-10-20，KB 06 §7.287）

驱动返回的是 `({ 物件, 函数, 延迟 })`，不带 call_out 的参数，旧代码读第 4 项 `info[i][3]`（`callouts` 指令、`calloutd`、`cod` 工具）一读就报 `Array index out of bounds`，指令从第一行起什么也打印不出来。改为 `(sizeof(info[i]) > 3 ? info[i][3] : 0)`（`scripts/lpc_fix_callout_info.py`）。改动：`/cmds/wiz/callouts.lpc`（1 处）。

## `if (x = 常量)`：条件里写成赋值的比较（2026-10-20，KB 06 §7.290）

`if (arg = "button" || arg = "按钮")`、`if (!arg || arg = "") return 0;`、`else if (check = 0 && tempB != "")`：把 `==` 写成了 `=`，条件的值就是那个常量，分支对所有非零数和任何字符串（连 `""` 都算）永远成立、对 0 永远不成立，变量还被覆盖；驱动对此没有任何警告。每一处 `=` 改成 `==`（`scripts/lpc_fix_cond_assign.py`，共 5 处）。改动：`/cmds/wiz/dns.lpc`（1 处）、`/d/shendian/babu/obj/longzhua.lpc`（4 处）。

## `callouts`：`sizeof(info[i]) == 4` 把每一行都挡掉了（2026-10-20，KB 06 §7.287）

驱动的 `call_out_info()` 每项只有 3 个元素，输出行前的守卫 `if (sizeof(info[i]) == 4)` 永远不成立，指令只打印表头。改为 `>= 3`。改动：`/cmds/wiz/callouts.lpc`（1 处）。

## `socket` / `dumpsocket` 指令：`dump_socket_status()` 驱动里没有（2026-10-20，KB 06 §7.291）

这些巫师指令 `write(dump_socket_status());`，MudOS 的 efun 在 FluffOS 里不存在，指令编译不过。在模拟 efun 文件里补了 `dump_socket_status()`：用 `socket_status()` 排出同样的表（没有 sockets 包的构建，比如 WASM，只有表头；`scripts/lpc_add_sefun.py dump_socket_status`）。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## 翻页器 `start_more(read_file(...))`：文件缺失时 `explode(0)`（2026-10-20，KB 06 §7.300）

东方故事系的翻页器 `void start_more(string msg) { ... explode(msg, "\n") ... }` 被这样调用：`start_more(read_file(HELP_DIR + "help/topics"))`、`start_more(read_file(NEWS))`。压缩包没带的文件使 `read_file()` 回 0，`explode(0, ...)` 在本驱动里报 `Bad argument 1 to explode()`（不带参数的 `help` 指令就是这样出错的），老驱动把 0 当空文本。在 `start_more` 开头加了 `if (!stringp(msg)) return;`（`scripts/lpc_fix_start_more.py`）。改动：`/feature/more.lpc`。

## NPC 的 `chat()` 在 `chat_msg` 为空数组时下标越界（2026-10-21，KB 06 §7.334）

NPC 基类的 `chat()` 是 `if (arrayp(msg = query(...))) { if (random(100) < chance) { rnd = random(sizeof(msg)); if (stringp(msg[rnd])) ...`，不检查列表是否为空。本库现有的 NPC 文件里没有字面写成空 `chat_msg` 的（扫描只认 `set("chat_msg", ({ }))`）；守卫挡的是运行时才为空的列表和以后新增的 NPC。在 `random(100) < chance` 前面加 `sizeof(msg) &&`（`scripts/lpc_fix_chat_empty.py`；`if (random(100) > chance) return 0;` 的写法是 `!sizeof(msg) ||`）。改动：`/obj/npc/smartnpc.lpc`、`/std/char/npc.lpc`、`/u/kugu/std/char/npc.lpc`（共 3 个文件）。

## 巫师命令不带参数时对 0 调用 efun（2026-10-21，KB 06 §7.336）

巫师（管理员）把命令敲成不带参数时，驱动把 0 传给字符串参数；下面的命令第一句就把这个 0 交给 efun，运行时报 `Bad argument 1 to ...`，这条指令从来没有用过。用 `scripts/lpcc_bare.py` 不登录、在一次 `lpcc` 求值里以 0 调用 `main()` 逐个确认后，由 `scripts/lpc_fix_bare_arg.py` 在第一处使用参数的语句前加守卫：文件自带 `int help(object me)` 的，守卫是 `if (!arg) return help(me);`（`help()` 定义在 `main()` 之后的 2 个文件补了原型 `int help(object me);`，否则编译报 `Undefined function help`）；没有 `help()` 的是 `return notify_fail("…\n");`。改动（4 个文件，括号里是接住 0 的 efun）：`/cmds/adm/admove.lpc`（`present`）、`/cmds/adm/baiban.lpc`（`sscanf`）、`/cmds/adm/dumpprog.lpc`（`new`）、`/cmds/wiz/call.lpc`（`replace_string`）。加载检查 HEAD 与工作树对照，没有退步。

## 拼错的 `call_out()` / `input_to()` 目标（KB 06 §7.349，2026-10-21）

计时器或输入提示给驱动的函数名和文件里定义的差一个字母；驱动对不存在的函数静默不理，所以对应的计时从来没有触发过。调用和配套的 `remove_call_out()` 改成已定义的拼法：`find_seal`：`disapprear` → `disappear`（法术产生的封印十分钟后从不消失）。改动：`/d/jjf/obj/find_seal.lpc`。

## 注册到不存在函数的 `add_action`（2026-10-21，KB 06 §7.349）

`add_action("函数", "动词")` 绑定的函数，在对象本身、它包含的头文件、它继承的父类和继承它的子类里都没有定义（`scripts/lpc_scan_callout_targets.py` 静态解析，子类用传递闭包复核，`scripts/lpc_verify_handlers.py` 运行时 `function_exists()` 复核）。驱动从玩家最新的一条动作往回找，遇到这样的句子就报 `*Function for verb 'drop' not found.`，同一个动词的其他处理函数不再尝试（不是最新的一条就悄悄跳过）。删除了 17 条注册（10 个文件，`scripts/lpc_fix_dead_add_action.py`），动词留给别的处理函数：`/d/changan/pinqiting.lpc`（`do_pass`、`do_resign`）、`/d/city/npc/duguoyin.lpc`（`do_vendor_list`）、`/d/eastway/npc/petboss.lpc`（`do_cost`、`do_list`、`do_upgrade`）、`/d/pansi/npc/qingxia.lpc`（`do_yes`）、`/d/qujing/jisaiguo/obj/luche.lpc`（`do_get`、`do_put`）、`/d/qujing/wudidong/cave2.lpc`（`do_push`）、`/d/zhuxian/npc/guard.lpc`（`do_bian`）、`/d/zhuxian/npc/guard1.lpc`（`do_bian`）、`/pet/pet.lpc`（`do_gongji`）、`/pet/petboss.lpc`（`do_cost`、`do_list`、`do_upgrade`）。最多的函数名：`do_cost` 2 处、`do_list` 2 处、`do_upgrade` 2 处、`do_push` 2 处、`do_bian` 2 处。

## 调用了、但这个库自己的守护进程里没有的函数（2026-10-22，KB 06 §7.354）

`MACRO->函数()` 调用的函数在这个库的守护进程里不存在：`call_other()` 对不存在的函数不报错、只返回 0，所以这些功能（时间显示、昼夜事件、名字检查、价格文字……）一直没起作用。同一血统另一个库的同名守护进程里有这些函数，原文照抄到本库守护进程末尾（`scripts/lpc_port_function.py`；调用处传的参数个数、函数体用到的函数 / 全局变量 / 宏 / 字符串键都在本库里有，已核对；守护进程在 HEAD 和工作区都能加载，每个函数用固定参数各调用一次：HEAD 返回 0，现在返回正常的值）：`/adm/daemons/chinesed.lpc` ← aoxiangtianji：`chinese_month()`（1 处调用）。

## `(: 函数 :)` 指针指向对象自己没有定义的函数（2026-10-22，KB 06 §7.355）

`item_desc` / `inquiry` / `chat_msg_combat` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：编译不报错，用到时驱动报 `*Undefined lfun pointer called: 函数名`（`look 某物`、`ask NPC about 话题` 直接出错，战斗 / 闲聊里的指针在 NPC 的 `chat()` 里出错，这一拍心跳的后半段被跳过）。`scripts/lpc_scan_callout_targets.py --kinds=lfun`。 还剩 2 个函数没有补（inquiry 1, chat_msg_combat 1）：原型还在函数体丢了、或者根本没写过，没有可以直接补回的捐赠（别的库同一路径的文件里没有这个函数，或者它还要用本库没有的辅助函数、签名不同），不编造：`/d/death/npc/yanluowang.lpc`:`ask_cancel`、`/d/xueshan/obj/hufabird.lpc`:`saysth`。

## 运行期目录 `log/nosave` 不存在，写日志的 `write_file()` 直接报错（2026-10-22，KB 03 §4.3 补充）

这个库的 22 个文件里有 34 处 `write_file("/log/nosave/...")` / `log_file("nosave/...")`（`static` 改 `nosave` 时连字符串里的日志路径一起改了，原来是 `log/static/`）：`nosave/CRASHES`、`nosave/PURGE`、`nosave/NEWBIEGIFT` 等。压缩包和站点包里没有这个目录，`write_file()` 在目录不存在时抛 `*Wrong permissions for opening file /log/nosave/... for append. "No such file or directory"`，调用它的函数（杀人记录、重启记录、`call` 日志……）当场中断。把 `log/nosave` 记进 `scripts/wasm_keep_dirs.txt`（站点和 pristine 树都按它建空目录）；没有把字符串改回 `static`。证明（`scripts/lpcc_eval.py`，`catch(write_file("/log/nosave/ZZTEST", ...))`，fqyy2 / hy5 / bmxkx2001 的新进程）：补目录前报上面的错误，补后写成功。

## 读不到的留言板：`"/clone/board/x"->foo();` 在 `create()` 里报错（2026-10-22，KB 06 §7.357）

xkx 系的房间在 `setup()` 之后写 `"/clone/board/gaibang_r"->foo();` 来加载留言板（`foo()` 本来就没有定义，只为了触发加载）。这个库没有这个文件，`call_other()` 报 `*call_other() couldn't find object '/clone/board/gaibang_r'`，对象留在内存里、`load_object()` 却抛错：玩家第一次走进房间就看到错误，写在 `create()` 中间的还会切掉后半段。`scripts/lpc_fix_missing_foo.py` 把 2 条单独成行的语句（`/obj/board/xy_b`；`/d/g_quest/target/gumu.lpc`、`/d/target/gumu.lpc`）注释掉并写明原因（别的房间里同样的语句本来就是作者自己注释掉的）。证明和 45 个库的整体加载检查见 KB 06 §7.357。

## `(: 函数名 :)` 指针指向本库没有的函数：只含这个指针的行加了注释（2026-10-22，KB 06 §7.355 补充）

`inquiry` / `item_desc` / `chat_msg*` 里的 `(: 函数名 :)` 指向本对象（含包含文件、继承的父类）没有函数体的函数：用到时（`ask`、`look`、NPC 闲聊）驱动抛 `*Undefined lfun pointer called: 函数名`，这一拍心跳的后半段被跳过。这些函数没有可以补回的来源（别的库同一路径的文件里没有，或者它还要用本库没有的东西），所以 2 个文件里 2 行只含这个指针的行（`"cancel": (: ask_cancel :),` `(: saysth :),`）加了注释，原文保留并写明原因，这一项当作没有这个话题 / 物品 / 闲聊条目（`scripts/lpc_fix_dangling_lfun.py`；`#include` 的文件在库里缺失的对象、指针不在整行上的写法没动）。 前提（`function_exists()`）和加载检查（HEAD 与工作区对比，本库改动的 `.lpc` 文件）的结果见 KB 06 §7.355：没有一个回归。

## 汉字按字节切片的老写法没有换成按字符：改法名 `"澄" + name[2..3]`、辈分判断 `name[0..1] == "澄"` 等 3 处（2026-10-22，KB 06 §7.360）

原档按字节算字符串区间（一个汉字 2 字节）：`name[2..3]` 是名字的第二个字，`name[0..1] == "澄"` 问名字是不是以「澄」开头。转成 UTF-8 之后，这个驱动的区间和 `strlen()` 都按字符算（`strlen("澄观")` 是 2，`"澄观"[0..1]` 是两个字），老算术原样留着、意思全变：拜入少林 / 武当 / 峨嵋等派的玩家被改成错误的法名（二字名 `张三` 变成一个字的 `澄`，更长的名字取到第三个字）。

本库 3 处（2 个文件）：拼名字的赋值 3 处。例：`name[0..1]` → `name[0..0]`（`/d/nanhai/npc/master.lpc:104`）。`scripts/lpc_fix_gbk_slice.py` 把下标按字符重算（社区的 UTF-8 版 `xkx100utf8` 里就是同样的写法，作对照）；没有改的：截断（`name = name[0..7]`，现在最多 8 个字，只是放宽）、ASCII 的区间（`fname[0..3] == "room"`、`ctime(time())[4..19]`）和上下文看不出是汉字的区间。证明（`scripts/lpcc_eval.py`，bixiecanyang；其余各库是同一份文本）：让澄字辈掌门 `attempt_apprentice()` 一个名叫「张三」的访客，HEAD 的法名是 `慧`，改后是 `慧三`；抽样 28 个库的 HEAD / 工作树加载对比 0 退步。工具不幂等（`[0..3]` 折半得 `[0..1]`，又是对齐区间），改过的文件记在 `scripts/gbk_slice_converted.txt`，不要重跑。

## 长度检查按字节写，旁边的提示按汉字写：4 处（2026-10-22，KB 06 §7.362）

老档的 `strlen()` 数字节（一个汉字 2 字节），转成 UTF-8 后它数字符：提示写「必须是 2 到 6 个中文字」的检查还是 `strlen(name) < 4 || strlen(name) > 12`，于是两三个字的房名、帮会名、群名、聊天室名、称号被提示自己说允许的那句话拒绝，上限却是提示的两倍；留言板的标题检查 `i < 4 || i > 24 || i % 2` 还会拒绝所有奇数个字的标题（`post 你好吗`）。本库 4 处（2 个文件）：`if ((strlen(name) < 4) || (strlen(name) > 16)) {`（`/d/city/npc/huangfeihong.lpc:49`）；`if ((strlen(name) < 2) || (strlen(name) > 12)) {`（`/d/city/npc/zhangsunwuji.lpc:166`）。`scripts/lpc_fix_strlen_gate.py` 以提示为准：条件里每个 `strlen` 门槛都恰是提示所说数字的两倍才折半，存长度的变量（`i = strlen(arg);`）的门槛和 `|| i % 2` 奇偶项、其后循环的 `i % 2 == 0 &&` 一并处理；提示里有英文 / 字母 / 字节的不动。证明（`scripts/lpcc_eval.py`，bxsj 的留言板，求值对象继承 NPC 并重写 `edit()` 记录调用，`command("post 标题")`）：HEAD 拒绝「你好」和「你好吗」、放行 23 个字的标题；改后接受前两个、拒绝第三个；shenmo 的 `named.lpc invalid_new_name("张三")`：HEAD 回 `名字只能是2-4个中文字。`，改后回 0。抽样 24 + 15 个库的 HEAD / 工作树加载对比 0 退步。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 23 个文件；茶馆猜诗 `mixup` 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。


## 黑风山 pusa1 用未声明的 ob 且函数外残留 call_out（2026-10-27，KB 06 §7.348 Also）

`d/qujing/heifeng/npc/pusa1.lpc` 的 `announce_success(object who)` 写成 `if (!ob->query("obstacle/hf"))`（`Undefined variable 'ob'`），同目录 `pusa.lpc` 是 `who->query("obstacle/hf") == "done"`；`who->save(); }` 之后还残留 `call_out("die"...); return; }`，落在函数外（`unexpected L_STRING`），对象无程序。改成与 `pusa` 相同的门，并删掉残留语句。证明：HEAD 加载失败；改后加载成功。


## 雪山 obj/hufabird set_level 缺 }（2026-10-27，KB 04 §6.28 Also）

`d/xueshan/obj/hufabird.lpc` 的 `set_level` 在 `setup();` 后少了一个 `}`，后面的 `int heal_up()` / `leave` / `invocation` / `die` 都嵌进了 `set_level`（`unexpected '('`），对象无程序；同目录 `npc/hufabird.lpc` 正常关闭。顺带：`messege_vision`→`message_vision`，`return : die()`→`return ::die()`，以及无 `saysth` 的 `(: saysth :)` 按 7.355 注释掉。证明：HEAD 加载失败；改后加载成功。


## 洗衣盆 is_container 映射缺值编不过（2026-10-27，KB 04 §6.28 Also）

`d/gao/obj/pen.lpc`（或 `d/qujing/gao/obj/pen`）的 `is_container()` 写成 `set("objects", ([ "/u/bula/gao/obj/kaoji" ]));`：映射只有键没有值（`unexpected ']'`），对象无程序。同族 hy5 / xyj2000 已把该函数注释掉。改成标准的 `return 1;`。证明：HEAD 加载失败；改后加载成功。


## 月宫 quest/road 模板缺 index（2026-10-27，KB 06 §7.348 Also）

`d/moon/quest/road.lpc`（及误放在 `npc/road.lpc` 的副本）出口写 `sprintf("%d", index ± 1)`，却没有像 `road1`…`road10` 那样声明 `int index = N;`（`Undefined variable 'index'`），对象无程序。补上 `int index = 5;`（中间段，东西出口都能落到已有房间）。证明：HEAD 加载失败；改后加载成功。


## 星君/罗汉模板缺 ID 宏（2026-10-27，KB 06 §7.348 Also）

`d/dntg/sky/stars/star.lpc` 与 `d/nanhai/luohan/npc/luohan.lpc` 用 `title[ID]` / `first_name[ID]`，真正带号的副本是 `#define ID N` 再 `#include` 本文件；单独编译模板时 `Undefined variable 'ID'`。加 `#ifndef ID` / `#define ID 0` / `#endif`，带号 include 仍用各自的 N。证明：HEAD 模板加载失败；改后模板与 `stars/5`、`luohan5` 均加载成功。


## 雷神 check 在 stop_fight 定义之前调用且 call_out 缺逗号（2026-10-27，KB 04 §6.28 Also）

`d/qujing/start/24/1.lpc` 的 `check()` 里调用 `stop_fight(who)`，函数却写在后面（`Undefined function stop_fight`）；`call_out("lost", 1 who)` 少了逗号（`unexpected L_DEFINED_NAME`）。把 `stop_fight` 挪到 `check` 之前，并改成 `call_out("lost", 1, who)`。证明：HEAD 加载失败；改后加载成功。

## 玉皇 yuhuang1 去引号无法加载（2026-10-27，KB 04 §6.25 Also）

`d/dntg/sky/npc/yuhuang1.lpc`：字符串与路径几乎全部丢掉引号（`set_name(玉皇大帝,…)`、`carry_object(/d/obj/cloth/mangpao)`、`setup()` 后无 `;`），下一句 `int promote_me()` 成语法错误。同目录手足 `yuhuang.lpc` 完好；用本库 `yuhuang` 字节覆盖 `yuhuang1`。证明：HEAD 加载失败；改后加载成功。

## 悬空 ::init / unique::init（2026-10-27，KB 06 §7.259 Also）

`kugu-1/2/3`、`kunxian-suo` 写 `::init();`，`tianyi` 写 `unique::init();`，而 `F_UNIQUE` / `ITEM` / `feature/unique` 没有 `init`；本驱动编译报 `Unable to find the inherited function 'init'`（tianyi 带 `in file 'unique'`），物件无法加载。老驱动把空父调用当返回 0。`lpc_fix_dangling_super.py` 删掉这些语句；`cloth::init()` 保留。证明：HEAD 加载失败；改后加载成功。

## dami 误调 init_unarmed（2026-10-27，KB 04 §6.25 Also）

`d/obj/food/dami.lpc` 继承 `ITEM`+`F_FOOD` 却调用 `init_unarmed(5)`（并 `#include <weapon.h>`），未继承空手兵器基类，驱动报 `Undefined function init_unarmed`。手足 hymud 已注释该行。删掉该调用与无用的 weapon 头。证明：HEAD 加载失败；改后加载成功。

## 深度功能测试（2026-10-27，§6.25 tell_object 参数顺序）

`tell_object("…", me/who)` 参数颠倒（消息当对象）；改为 `tell_object(me/who, "…")`（guest.lpc）。证明：残渣 0；抽样 guest/rukou/forest_c 加载。

## 深度功能测试（2026-10-27，§6.25 tell_object 缺 me（自动放弃/愿否））

一参 `tell_object("…")` 在已有 `me` 时改为 `tell_object(me, "…")`（city.lpc）。证明：抽样 city / xiaolongnv 加载。

## 深度功能测试（2026-10-27，§6.25 tell_object 路径当房间）

`tell_object("/…", …)` → `tell_room(load_object("/…"), …)`（去掉 `.lpc`）。


## 深度功能测试（2026-10-27，§6.25 one-arg message_vision）

`message_vision("…")` 补第二参（`me` / `TP` / `this_player()`）。


## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 钱档在 `/obj/money/`，代码写的是 `/clone/money/`：慈善钱箱 / 兑换 NPC / NPC 现金拿不到钱，2 处（2 个文件）（2026-11-02，KB 06 §7.375）

xkx 家族把钱放在 `/clone/money/`，ES2 家族放在 `/obj/money/`；本库的代码沿用前者，文件（连同自己的 `SILVER_OB` 宏）却是后者，于是 `new()` 回 0：慈善钱箱发新手礼品的 `init()` 抛错、兑换 NPC 对任何钱币都回「你想兑换哪一种钱？」、带现金的 NPC 两手空空。本库 2 处（2 个文件）：`ob = new("/obj/money/silver");`（`/d/huanggong/npc/xue.lpc:148`）; `ob = new("/obj/money/silver");`（`/d/huanggong/npc/xuerengui.lpc:148`）。`scripts/lpc_fix_money_path.py` 以本库自己的 `obj/money/silver.lpc` 为准，把 `.lpc` / `.h` 里的 `/clone/money/` 改成 `/obj/money/`（wizard / 备份 / 测试树不动；带名字的字面量只有当 `obj/money/<名>.lpc` 存在时才改，其余列 KEEP）。证明：旧路径 `/clone/money/` 在本库没有钱档（目录不存在，静态可查），改后引用的 `/obj/money/silver.lpc` 单独加载并可 `set_amount()`；HEAD / 工作树加载对比 0 退步。


## 深度功能测试（2026-11-09，DAEMON→cmd_m 残余语料扫 §6.16/§6.15）

`adm/daemons/network/pingd|pingtcp`（或同族路径）继承 `DAEMON`：补 `#define DAEMON "/std/cmd_m"`（若缺），收养精简 `std/cmd_m.lpc`，并在需要时补 `include/uid.h`。本轮为 2026-11-04 二十三库扫的残余。

## toptend 缺目录：enter_world 写排行榜抛错（2026-11-10，KB 05 §7.11）

`adm/daemons/toptend.lpc` 的 `topten_save` 对 `/data/topten` 或 `/topten` 做 overwrite `write_file`，目录 gitignore 未入档；新人 `enter_world` 触发时抛 *Wrong permissions … No such file or directory*，master 刷「臭虫」WARNING。`scripts/lpc_fix_topten_dir.py`：补 `create()`（`seteuid(ROOT_UID); mkdir(...)`）+ `assure_file(f_name)`，并写入 `wasm_keep_dirs`。xfbhh 抽检：无 keep 目录冷启动后登录写出 rich/exp/…，无 debug.log。

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，port 40020。`scripts/play_login.py` 注册并执行 `look`/`score`/`i`/`quit`。
- 驱动 stdout 与 `debug.log` 无 `*Error`/`Wrong permissions`/`Could not open`/`执行时段错误`。本轮无新编程缺陷。

## `adm/daemons/toptend.lpc` 空榜单与 `sscanf` 崩溃修复（2026-11-15，KB 06 §7.385）

- 通过 `scripts/lpc_fix_topten_guard.py --apply` 将 `topten_query`/`topten_del`/`topten_add` 内的 `file_size(...) == -1` 改为 `<= 0`，补充 `- ({ "" })` 与 `topten_del` 后 `stringp()` / `!sizeof(astr)` 空表保护（空表复用原建榜语句），并将未注释的 `sscanf(astr, "...;%*s", ...) != 3` 改为 `astr[i]` 与 `< 3`（并列行下 FluffOS 将 `%*s` 计入返回值）。已验证 `lpcc_eval.py` `load_object("/adm/daemons/toptend")` 编译加载通过。
## `daemon/class/` 兵器外功 `perform` 徒手崩溃修复（2026-11-19，KB 06 §7.246）

- 扩展 `scripts/lpc_fix_perform_weapon.py` 扫描 `daemon/class/`（同步修补 `! (ob = me->query_temp("weapon"))` 已检判定以消除误报），为本馆 `37` 个未判空直接解引用 `me->query_temp("weapon")` 的绝招补全 `if (!objectp(...)) return notify_fail(...)` 保护（`fighter/wusi-mace/andu.lpc` 另将两处误判对手兵器的 `if (objectp(weapon))` 修为 `if (objectp(weapon) && objectp(weapon2))` 避免 `weapon2->query("name")` 崩溃）。
- 验证：全 `37` 文件 `HEAD` 与工作树差分 `lpcc` 载入零回归（全批 52 馆 1,368 文件 `PASS=1367 FAIL=1` 与 `HEAD` 一致，`regressions=0`），代表馆 `dtxywzxzb` `huohun` 与 `xbtxiii` `lastattack` 徒手实测由 `--head` `*Bad argument 1 to EFUN call_other()` 转为 `err=0`，`lpc_format_changed.py` 与 `scripts/lint.py --files` 均零错误零告警。

## `d/wiz`/`cmds/wiz` UTF-8 中文长度阈值与奇偶位字符校验修复（2026-11-19，KB 06 §7.362 / §7.363）

- 因历史修补脚本跳过含 `/wiz/` 路径而遗漏：修复 `/cmds/wiz/sm.lpc` `check_legal_name()` 中 `strlen(name) < 3 || strlen(name) > max_len`（拒绝合法 2 字法宝名却放行 5-8 字）与 `i % 2 == 0 && !is_chinese(name[i..<0])`（漏检奇数位 ASCII）改为 `< 2 || > max_len / 2` 与逐字 `!is_chinese(name[i..i])`。
- 验证：全 `42` 馆 / `62` 文件 `lpcc` 差分编译全部通过（`ok=62, regressions=0`）；代表 `lpcc_eval.py` 实测 `xyj2000` `sm`（`法宝` `0->1`、`金a棒` `1->0`、`一二三四五` `1->0`）、`mhxy` `comment`（`好` `0->1`、`好a` `1->0`）、`hxxtjqb` `huang`（`天龙` `0->1`、九字 `1->0`）、`hy2000`/`xjcq2000` 自创武功（`剑` `0->1`、`剑a` `1->0`、七字 `1->0`）均与预期一致；`lpc_format_changed.py` 与 `scripts/lint.py --files` 零错误零告警。
## `->query*()` 拼写错误修复（2026-11-19，KB 06 §7.397）

- 全语料排查无定义函数调用（`call_other` 静默返回 `0`），修正 `/d/death/npc/zhangmen.lpc`、`/d/death/npc/guiwang.lpc`、`/daemon/skill/yirubian.lpc`（共 `3` 个文件） 中的 `->qurey`/`->qeury`/`->quert`/`->queyr`/`->quety_temp`/`->querk_skill`/`->quert_respect`/`->query_tmp`/`->quary`/`->queryr`/`->quer` 等拼写错误为标准方法名（并顺手修正 `yirubian.lpc`/`yiruwhip.lpc` 括号错位 `->query("family/master_name") != ...`），消除功能失效或条件误放行问题（保留原文件行尾）。
- 验证：全批 `698` 文件（`691/698` 编译通过、`7` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表对比验证通过（`dtxywzxzb` 非蜀山 `valid_learn` 由 `1` 转为 `0`，`fqyy2` `qurey=0 -> query=50`）；`scripts/lint.py`（新增 `query-method-typo`，共 `69` 条规则）全库与 `--fast` 零错误零告警；`10` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。
## `->receive_*`/`->set_temp`/`->delete_temp` 等调用拼写错误修复（2026-11-19，KB 06 §7.398）

- 续查全语料无定义 `call_other` 调用（静默返回 `0`），修正 `/d/shulin/lin8.lpc`、`/d/shulin/valley.lpc`、`/d/qujing/baigudong/sanchakou.lpc`（共 `3` 个文件） 中的 `->recieve_damage`/`->recieve_wound`/`->recieve_curing`/`->delte_temp`/`->delet_temp`/`->settemp`/`->se_temp`/`->stat_busy`/`->query_skil`/`->quert_skill`/`->queyr_skill` 拼写错误为标准方法名（保留原文件行尾）。
- 验证：全批 `359` 文件中 `321` 个 `.lpc` 差分编译通过 `313/321`（`8` 处为既有历史问题、零新增退化）；`lpc_format_changed.py --apply` 零重排；`lpcc_eval.py` 代表实测通过（`bxsj` `recieve_damage=100 -> receive_damage=60`，`tybxjh` `delet_temp=1 -> delete_temp=0`）；`scripts/lint.py`（新增 `call-method-typo`，共 `70` 条规则）全库与 `--fast` 零错误零告警；`8` 馆代表 `play_boot.sh`+`play_stop.sh` 正常且 `ZERO_DRIVERS`。

## ES2 `F_DBASE` 单参 `set("`/`set_temp("` 与悬空逗号修复（2026-11-20，KB 06 §7.414）

- 修复 `/d/death/npc/yanluowang.lpc`、`/d/jz/obj/yugan.lpc`、`/d/obj/fabao/huntian-ling.lpc`、`/d/obj/fabao/kunxian-suo.lpc`、`/d/qujing/firemount/xiaomiao.lpc` 等共 `9` 个文件 中仅传单一属性名的 `set("k")`/`set_temp("k")`（ES2/Nitan7 `F_DBASE` 缺省第 2 参数为 `0` 致标记失效或写错键名）及 `set("k",)` 悬空逗号编译错误：按各自语义分别补 `", 1"` / `", 0"`、修正 `delete_temp("playing")`（`flute.h` `delete/playing` 笔误）、`delete_temp("apply/long")`（`silk3a.lpc`）、`set_temp("die_reason", ...)`（状态死亡原因）或还原被脚本倒置的双参 `set(prop, var)` / 拼写错误。
- 验证：全批 `1348` 文件 / `182` 馆完成，代表实测涵盖 `21` 馆差分 `lpcc --batch`（零新增编译退化）、`lpcc_eval.py` 前后对照（`fengyun434` / `dtxyzjb` / `bxsj silk3a` / `hell xixing-fanshi` / `jym lu` / `wdxtym dymo+baihu` / `xbtxiii damo` / `xkm tu` / `xajhxo cloth` / `esI copperman` / `xixingzhanji logind` 均通过）、`lpc_format_changed.py --apply` 零重排、`scripts/lint.py`（新增 `one-arg-set` 规则，共 `85` 条）全库 `--all` 与 `--fast` 零错误零告警，以及 `10` 馆代表实机 `play_boot.sh`+`play_stop.sh` 启动正常且 `ZERO_DRIVERS`。

## <SecCrypt>/文件尾乱码截断修复（2026-11-21，KB 04 §6.35）

- 修复 `/d/obj/quest/shuijingqiu.lpc` 第 43 行 `locate_quest(this_player(), arg ...)` 处 `<SecCrypt>`/PUA 截断尾补全为 `);\n}`，以及 `/d/sea/npc/beast1.lpc` 第 75 行 `die()` 闭合花括号后多余的 `U+FFFD` 乱码尾行清理。
- 验证：`lpc_format_changed.py --apply` 对本批 `26` 个文件确认零重排（`sjcs/work/d/wuguan/npc/sunguanshi.lpc` 按历史未格式化状态保持 `KEEP`，`xyj20032/work/d/sea/npc/beast1.lpc` 保留 CRLF，其余 25 份保留 LF）；`lpcc_eval.py` 验证全数 `26/26` 消除 `Illegal character`/`*No program` 编译失败——`13` 份 `shuijingqiu.lpc` 与 `2` 份 `sunguanshi.lpc` 全部干净加载 `PASS`，`11` 份 `beast1.lpc` 全部编译通过并执行 `create()` 至既有的字符串字面量丢字问题 `*Chard: undefined race Ұ.`；`scripts/lint.py`（新增规则 #89 `seccrypt-tail-corruption`）通过 `26/26` `HEAD` 正例、全库 `--all --jobs 8`、`--files` 与 `--fast` 零错误零告警；全批 `18` 馆（端口 `47571..47588`）逐一通过 `play_boot.sh`+`play_stop.sh` 启动验证且 `ZERO_DRIVERS`。

## 键值字符串换行断裂修复（2026-11-21，KB 06 §7.415）

- 修复 `/d/jjf/zuixing2.lpc`（共 `1` 个文件） 中因硬换行截断的键值/映射键字符串字面量（如 `present("li yua\nnji")`、`query_skill("\nforce")`、`query_skill("\nxuanfeng-leg")`、`query("family/fa\nmily_name")`、`set("\ngender")`/`"nicknam\ne"`、`"night\nlight"`/`"no\nbump"`/`"left\nclaw"`、`"\ntime"`/`"\nparry"` 等；英文多词属性恢复空格，其余去除误插换行，保留原有 CRLF/LF 行尾）。
- 验证：`lpc_format_changed.py --apply` 对全批 `168` 份已跟踪文件确认零盲区（保持未格式化文件 `KEEP`）；`lpcc_eval.py` 差分实测跨系代表加载与读取通过（`sje` `hong1` `nickname` 由 `0` 恢复为 `"九指神丐"`，`dtxywzxzb` `zuixing2`/`nitan3` `xuanfeng-leg` 干净加载 `PASS`）；`scripts/lint.py`（新增规则 #96 `newline-in-key-string`）通过 `10/10` `HEAD` 正例、全库 `--all --jobs 8` 与 `--fast` 均 `0` 错误 `0` 告警；`check_ntfs_paths.py` 零问题；`10` 馆代表（`sje`/`pd`/`dtxywzxzb`/`nitan3`/`kxkj`/`shadowgate`/`bmxkx2001`/`yszz`/`hy3`/`mortremains`，端口 `47651..47660`）全部通过 `play_boot.sh`+`play_stop.sh` 且 `ZERO_DRIVERS`。

## 2026-11-23 归档文件尾部截断/控制字节损坏修复（KB 04 §6.57）

- 还原 `/d/qujing/start/24/12.lpc:41-43` 被归档截断损坏的 `carry_object("/d/qujing/tianzhu/obj/piyi")->wear();` 尾部与闭合 `}`（保留原 CRLF/LF 行尾与 `KEEP` 状态）。
- 验证：`lpc_format_changed.py` `0` 错误；`lpcc_eval.py`（`xyj2000`/`xyj2000f`/`sjsh`/`sjshv2578bb`/`xyj20032`/`mhxy` 代表）全数由 `--head` 编译报错转为干净加载 `PASS`；`scripts/lint.py`（新增规则 #118 `xyj-eof-tail-corruption`，共 118 条）`--changed HEAD` 与 `--fast` 零错误零告警；`6` 馆代表 `play_boot.sh`+`play_stop.sh`（端口 `47681..47686`）均通过且 `ZERO_DRIVERS`。

## 2026-11-23 `d/kaifeng/npc/yulan.lpc` 过期 `.h` 引用修复（KB 04 §6.74）

- 将 `/d/kaifeng/npc/yulan.lpc:4,5` 的 `#include "quest_wr.h"` / `#include <reporting.h>` 改为同目录 `.lpc` 版本的 `#include "quest_wr.lpc"` 与 `#include "reporting.lpc"`（保留原 LF 行尾）。
- 验证：`lpc_format_changed.py` `0` 重排；`lpcc --batch` 零错零告警 `PASS`；`scripts/lint.py`（规则 #135 `xyj-yulan-lj-blockers`，共 135 条）`--changed HEAD` 与 `--fast` 零错零告警；`play_boot.sh`+`play_stop.sh`（端口 `47862`）通过且 `ZERO_DRIVERS`。

## 2026-11-27 留言板 `do_document()` 裸指令崩溃修复（KB 06 §7.417）

- 修复 `std/bboard.lpc` 的 `do_document()` 在 `if (!arg || argn > 3)` 之前先执行 `argn = sscanf(arg, ...)`，导致巫师输入裸 `document` 时抛出 `*Bad argument 1 to sscanf()` 的问题：将 `if (!arg) return notify_fail(...);` 提前到 `sscanf()` 之前，与同源 `sjshv150`/`xyj2000` 一致（`bboard-document-sscanf-before-guard`）。

## 2026-11-27 油葫芦 `do_drink()` 裸指令崩溃修复（KB 06 §7.418）

- 修复 `d/obj/food/youhulu.lpc` 的 `do_drink()` 在未判断 `arg` 前直接调用 `present(arg, who)`，导致携油葫芦输入裸 `drink` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (arg && me == present(arg, who) && ...)`，使无参调用安全回落至 `::do_drink(arg)`（`youhulu-do-drink-null-arg`）。

## 2026-11-27 定时广播 `msgd.lpc` `do_delmsg()` 裸 `delmsg` 崩溃修复（KB 06 §7.423）

- 修复 `adm/daemons/msgd.lpc` 的 `do_delmsg()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%d", i)`，导致输入裸 `delmsg` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%d", i) != 1)`（`msgd-do-delmsg-null-arg`）。

## 2026-11-27 西游取经饮食道具 `do_eat()`/`do_drink()` 裸指令崩溃修复（KB 06 §7.424）

- 修复 `d/qujing/baoxiang/obj/dan.lpc`、`d/qujing/pansi/obj/doufu.lpc`、`d/qujing/wuji/obj/jing.lpc`、`d/qujing/wuji2/obj/jing.lpc` 在未判空 `arg` 前直接调用 `present(arg, ...)`，导致玩家输入裸 `eat`/`drink` 时抛出 `*Bad argument 1 to present()` 的问题：补齐 `arg ? present(arg, who) : 0` / `if (!arg || present(arg, me) != dan)` 判空保护（`qujing-food-drink-null-arg`）。

## 2026-11-28 西游取经容器 `do_put()`/`do_get()` 裸指令崩溃修复（KB 06 §7.425）

- 修复 `d/qujing/biqiu/obj/elong.lpc`、`d/qujing/chechi/obj/chantai.lpc`、`d/qujing/chechi/obj/guizi.lpc`、`d/qujing/chechi/obj/youguo.lpc` 的 `do_put()`/`do_get()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s in/from %s", item, id)`，导致玩家输入裸 `put`/`get` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, ...))`（`qujing-container-put-get-null-arg`）。

## 2026-11-28 将军府军械归还 `do_huan()` 裸 `huan` 崩溃修复（KB 06 §7.427）

- 修复 `d/city/npc/sender.lpc` 的 `do_huan()` 在未判空 `arg` 前直接调用 `present(arg, me)`，导致玩家输入裸 `huan` 时抛出 `*Bad argument 1 to present()` 的问题：改为 `if (!arg || !objectp(ob = present(arg, me)))`（`sender-qinping-do-huan-null-arg`）。

## 2026-11-28 开封比武场 `ground2.lpc` `do_debug()` 裸指令崩溃修复（KB 06 §7.429）

- 修复 `d/kaifeng/ground2.lpc` 的 `do_debug()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s %s %s", s0, s1, s2)`，导致输入裸 `@debug@` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (!arg || sscanf(arg, "%s %s %s", s0, s1, s2) != 3)`（`kaifeng-ground2-do-debug-null-arg`）。

## 2026-11-28 唐僧 `ts.lpc` `do_qk()` 裸 `cast` 崩溃修复（KB 06 §7.431）

- 修复 `d/npc/ts.lpc` 的 `do_qk()` 在未判空 `arg` 前直接执行 `sscanf(arg, "%s on %s", cast_id, cast_name)`，导致玩家输入裸 `cast` 时抛出 `*Bad argument 1 to sscanf` 的问题：改为 `if (arg && sscanf(arg, "%s on %s", cast_id, cast_name) == 2)`（`xyj-ts-do-qk-null-arg`）。

- **2026-11-28（KB 06 §7.432）**：修复 `/d/dntg/hgs/npc/liuer-mihou.lpc` 中六耳猕猴 `do_get(string arg)` 未判空 `arg` 即调用 `present(arg, environment(this_object()))`，裸 `get` 触发 `*Bad argument 1 to present()` 崩溃，补齐 `!arg ||` 判空保护，使裸指令回落标准指令。

- **2026-11-28（KB 06 §7.439）**：修复蓬莱鲜花 `/d/penglai/npc/obj/huabak.lpc` `do_eat(string arg)` 未判空 `arg` 即调用 `present(arg, me)` 的裸 `eat` 崩溃，补齐 `!arg ||` 判空保护。

### 2026-11-29 指令运行期崩溃批量修复（§7.452）
- 修复 `/cmds/adm/cpu.lpc` 中的运行期报错（`cpu.lpc` `uptime()==0` 除零 / `xupdate.lpc` `foreach(0)` / `ban.lpc` `sprintf` 参数缺失）。
## 深度功能测试（2026-11-29 Readiness Pass Wave 11）

- **全链路注册/登录/存档/重登**：`play_survey.py --relogin` 通过（`in`、启动 0 错、游玩 0 错、`saved=2`、`relogin=in:0`）。
- **实机漫游、可达地图与指令集**：`play_walk_probe.py --moves 30` 遍历 13 间房、0 异常；`lpc_reach_census.py --load --dead` 419/419 房间、255/255 对象、0 死出口；`lpc_load_census.py --cmds` 117/118 通过（余下巫师测试稿 `cmds/wiz/test.lpc`）。本轮未发现新增代码缺陷。

## 跨馆巡检联动修复（2026-11-30 Readiness Pass Wave 22）

- 修复垃圾桶 NPC `init()` 移动崩溃：`obj/npc/trash*.lpc` 在 `init()` 中同步调用 `command("get ...")` 触发 `*An object was moved at call of init()`，改为 `remove_call_out("do_clean_trash"); call_out("do_clean_trash", 0);` 延迟清理。

## 跨馆实机巡检联动修复（2026-11-30 Pass 2 Wave 2）

- 修复 `cmds/*/bid*.lpc` 动词崩溃：`obj->move(MARKETPLACE)` 后直接 `return notify_fail("拍卖师现在刚来，但没有在拍卖。\n")`（返回 `0`）触发 `*Illegal to move or destruct an object ... which returns zero.`（KB 06 §7.457），改为 `write(...); return 1;`。

### 2026-12-01 深度功能测试（Readiness Pass 2 Wave 11：全指令实时压测 + 实机战斗探针）

- `play_sweep_many.py --probe sweep --shapes quick`：`173` 条玩家指令实机扫测，`0` 控制台/屏幕运行错误。
- `play_sweep_many.py --probe combat`：`11` 个目标实机战斗探针，`0` 错误。

### 深度功能测试（2026-12-01，Readiness Pass 3 Wave 2 跨馆巫师/拍卖指令总清扫）

- 同步修复 `cmds/std/bid.lpc` 的 `clone_object(MARKETPLACE)` -> `load_object(MARKETPLACE)` 并将移动后的 `notify_fail()` 改为 `write(...); return 1;`（KB 06 §7.467 / Rule #249 `bid-clone-marketplace`）。
- 同步修复 `cmds/adm/mv.lpc` 缺失 `file_size(src) == -1` 检查导致 `rename(src, dst)` 抛出 `lstat failed` 的问题（KB 06 §7.466 / Rule #248 `mv-missing-src-file-size-guard`）。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 8 预设巫师动词扫测）

- 使用预设巫师账号运行 `play_sweep_many.py --probe sweep --wiz --shapes quick`（`286v/0err(norobot)`）：clean (dumpallobj valid_write denial only)。

### 深度功能测试（2026-12-02，Readiness Pass 3 Wave 11 跨馆 `clone.lpc` 总清扫）

- 同步修复 `cmds/wiz/clone.lpc` 在 `destruct(obj)` 后返回 `notify_fail(...)`（`= 0`）触发 `Illegal to move or destruct an object ... defining actions` 的问题（改为 `write(...); return 1;`，KB 06 §7.475 / Rule #257 `clone-destruct-notify-fail`）。

## 深度功能测试（2026-12-04，西游记2000 全流程实玩与跨馆修复）

- 修复 `adm/daemons/logind.lpc` 登录首屏 BIG5 乱码（`き絏` / `﹁村癘` 等 GB18030 误解码字节无损还原为正确繁体 UTF-8；永久 CI 规则 Rule #261 `logind-big5-mojibake`，KB 06 §7.479，全库 62 馆同步修复）。
- 修复 `d/wiz/init.lpc` `do_finish()` 新手完成天赋分配首次进城未穿新手衣物（补 `me->save_autoload(); me->restore_autoload();`，首次落地即穿戴 `粗布衣`/`skirt`+`shoes`，全库 25 馆同步修复）。
- 修复 `d/death/npc/pang.lpc` 还阳提示错别字（`满满地聚成了一个人的样子` → `慢慢地聚成了一个人的样子`，全库 38 馆同步修复）。

## 深度功能测试（2026-12-06，WASM 首屏登录去阻断优化）

- 注释 `include/mudlib.h` `#define GB_AND_BIG5`（走自带 `#else encoding("gb", ob)` 路径并令 `convertd` 零开销直通 UTF-8），浏览器访客连线后直达游戏标题与登录提示。

## Readiness C2 Wave 5 深度复测（2026-12-19）

- 实测：`play_survey.py --relogin` `in`（`13` 步、启动 `0` 错、游玩 `0` 错、`saved=2`、`relogin=in:0`）；`play_walk_probe.py` `16` 房 / `50` 步 / `0` findings；`play_combat_probe.py` `0` findings；`play_sweep_lib.py --shapes one` `169` 条指令，`0` 控制台错误（`4` 条 UI：`cemote`/`semote`/`suppasswd`/`quita`）。
- 告警与可达性：`lpc_warnings.py` `8,985` 编译 / `109` 失败，**`0` real warnings**（`2` 条告警位于不可编译的 `d/penglai/_._/10.10/score.lpc` 与 `u/vikee/10.10/score.lpc`，属 moot）；`lpc_reach_census.py` `rooms=419`、`objects=255`、`dead_exits=0`（起点 `/d/city/kezhan`）。本轮无源码修改。
