# naruto — 獵火影忍者人 / "Naruto X Hunter" (ES2/Neolith lineage)

Source: `git clone https://github.com/MudRen/mudos-game-naruto` (commit
`000f286645e810e1cd786130c52d7b9c1747cae8`, cloned 2026-08-26). Slug
`naruto`, number 933, port 40235 (932/40234 were picked first but
collided live with a concurrent session's `nightmare4` onboarding;
reassigned before first boot). GitHub self-describes the repo as
"source code of Naruto X Hunter mud"; a sibling repo `MudRen/Naruto`
(no relation confirmed below) was a tiny, effectively-empty stub and
not the archive used here. MudRen's copy is a fork of
`https://github.com/zwshen/mudos-game-naruto`. Rechecked 2026-09-04:
zwshen `master` is **1 commit behind** our snapshot (`000f286` is
MudRen's "增加驱动自动编译和运行脚本" only). No extra mudlib content
on the original. Do not re-onboard.

## Relationship to the already-onboarded `huoying` — read before assuming duplicate

**This is the same base engine as `huoying`, not the same game.**
`huoying`'s `adm/obj/master.c`/`.lpc` is byte-identical in structure to
this archive's (same copyright header, same `connect(int port)`
`MUD_PORT`/`HTTP_PORT` switch, same function bodies — diffed directly,
confirmed) — both trace to the same "Neolith 0.0.2" / ES2 (Annihilator)
Naruto-reskin bootstrap template, and huoying's own NOTES.md already
documents the identical hardcoded-`MUD_PORT` bug class this archive
also has. But content-wise they are not comparable: `huoying`'s
`world/area/` contains exactly one subdirectory (`wizard`, the bare
template's own test room, no built-out game world at all — its own
archive was sourced from a `Naruto.rar` distribution, presumably an
early/minimal snapshot), while this archive has ~20 fully-built domains
(`muye`, `sand_hole`, `four_wheel_tower`, `god_forest`, `whale_island`,
etc.) plus a large multi-wizard `u/` personal-build tree, and — per its
own GitHub description and its own in-game login banners/system
announcements (see below) — has evolved into an explicit crossover with
a *second* anime franchise (Hunter × Hunter), not just a bigger Naruto
game. Treated as a legitimate, independently-developed sibling in the
same spirit as this collection's existing `zhyx`/`yanhuangwuhun`/
`demonangel`/`es2`/`haiyang2` ES2-family cluster (shared engine
ancestry, explicitly cross-referenced, but each with its own
substantively distinct game world) — **not** marked `duplicate_of`
`huoying`. Flagging this relationship explicitly per this project's own
convention for shared-lineage siblings, and because the evidence (a
byte-identical shared boilerplate file, literally overlapping
"火影"/Naruto branding) is unusually strong compared to the typical
"shared framework, independently diverged" case.

The game's own branding is genuinely dual/crossover, not just
Naruto-themed: the login sequence displays two separate ANSI-art
banners in sequence (one captioned "Hunter X Hunter", one captioned
"火影忍者"), the repo ships both `hunter_welcome.jpg` and
`naruto_welcome.jpg` screenshots, an in-game system announcement reads
"獵火影忍者人(NaHu) 重大公告" (literally 獵人 "Hunter" + 火影忍者
"Naruto" + 人 "person", stitched into one portmanteau with an explicit
"NaHu" abbreviation), and the daemon/class + daemon/skill trees contain
parallel `daemon/class/naruto/*` (ninjutsu) and `daemon/class/hxh/*`
(Hunter license classes, with Hunter x Hunter's six Nen categories —
放出/操作/変化/特質/具現化/強化 — implemented as real skill
categories, e.g. `skill:emit` for 放出系). This dual branding/content
is original to the archive, not something introduced by this porting
pass.

## Encoding

`file(1)` initially misidentified the raw archive as ISO-8859 text with
occasional escape sequences; decoding a sample string with both GB18030
and BIG5 and eyeballing a `write("...")` literal (`naruto.conf`'s own
`name : 火影` line) confirmed **BIG5** (Traditional Chinese, Taiwan
origin), not the mainland GBK/GB18030 default this collection's other
archives mostly use.

`scripts/convert_lib.sh libs/naruto/raw/naruto libs/naruto/work BIG5`:
`already_utf8=262 converted=4168 lossy=22 skipped_binary=20`; renamed
2,895 files to `.lpc`; fixed 2,653 literal `.c"` references; converted
1 local angle-bracket include to quotes; `static`→`nosave` touched 15
files.

- **`static`→`nosave` string-literal collision** (AGENTS.md §4.3,
  same class already documented for `demonangel`/`es2`/`zhyx`): all 18
  hits were `log_file("static/...")` path literals (`master.lpc`'s
  `"static/CRASHES"`, plus `"static/OUTWARD"`, `"static/GIVE"`,
  `"static/PURGE"`, `"static/CLONE"`, `"static/promotion"`,
  `"static/OKIP"`, `"static/RESTORE"`, `"static/SUICIDE"`,
  `"static/CHPASS"`, `"static/CALL_PLAYER"`, `"static/UPDATE"`,
  `"static/SUMMON"`, one commented-out `"static/DROP"`) — confirmed a
  real `log/static/` directory exists in the raw archive; reverted all
  18 back to `"static/...`.  No `#define nosave static` shim collision
  found (`include/globals.h` only has a harmless `#define nosave
  nosave` self-definition).
- **Two extension-based-scan stragglers `file(1)` misclassified as
  binary**, found via a full-tree UTF-8-decode walk beyond
  `convert_lib.sh`'s own coverage:
  - `doc/help/class/hunter/skill/variation/variation` (52 bytes) —
    `file(1)` reported "OpenPGP Secret Key" purely because its first
    byte happened to match that format's tag byte (the claimed
    packet length, 7524, wildly exceeds the actual 52-byte file size,
    confirming the false positive); actual content is a two-line BIG5
    help-text snippet ("變化系程度 (variation)"). Converted with
    `iconv -f BIG5 -t UTF-8`.
  - `u/r/roger/book` — genuinely binary (a directory-listing-style
    dump embedding filenames like `e100-ar1.c`), zero references
    anywhere in the tree by that name; a personal wizard's orphaned
    scratch file. Left as-is, matching this project's standard
    "genuine binary, correctly left alone" handling.
- Both `.gitignore`/`.DS_Store` artifacts (macOS metadata, present in
  several subdirectories of the raw archive) were deleted from `work/`
  before the compile sweep.

## Fixes applied (driver-incompatibility bugs)

- **§5.3-class: hardcoded `MUD_PORT` in `master.lpc`'s `connect()`
  dispatch** — `include/globals.h` had `#define MUD_PORT 8000` (the
  archive's original port), but `adm/obj/master.lpc`'s `connect(int
  port)` `switch`es on the literal incoming port with no `default`
  case, so every real connection to this lib's assigned port (40235)
  fell through the switch with nothing returned. Boots clean, banner
  prints, `Accepting telnet connections` line appears — but every real
  client immediately got `Can not accept connection from ... due to
  error in connect().` with zero LPC-level error. **This exact bug
  class, with this exact fix, is already documented in the
  already-onboarded `huoying`'s own NOTES.md** (same engine lineage —
  see above). Fixed identically: `#define MUD_PORT 40235` (updated
  again to 40235 after the port was reassigned from an initial
  40234/932 that collided with a concurrent session).
- **§15w-class: `master.lpc`'s `log_error()` checked for capitalized
  `"Warning"`, this driver emits lowercase `"warning:"`** — identical
  bug and identical fix to the one already documented in this
  collection's `zhyx` (a different, unrelated ES2/yh2003-family lib)
  and independently in `huoying` (same lineage as this lib). Every
  ordinary compile warning from every lazily-loaded file (e.g. a
  routine "Unused local variable" — extremely common throughout this
  archive) was broadcast to whichever player happened to be connected:
  the garbled ANSI-punctuation line `！·#￥%……—*（` for a regular
  player (from `master.lpc`'s own literal fallback string), or
  `#ERROR：<message>` for a wizard. Confirmed live and very
  reproducible before the fix — a single fresh registration showed the
  garbled line repeatedly (once per lazily-compiled dependency with any
  warning) — and confirmed gone (0 occurrences across 3 independent
  fresh-registration test runs) after. Fixed by matching both cases:
  ```lpc
  if (strsrch(message, "Warning") == -1 && strsrch(message, "warning") == -1)
  ```
- **Corrupted historical save data, stray-backslash class (same shape
  as `demonangel`'s "马厩\" typo, but in shipped *data*, not source)**
  — `data/chinese.o` (the live, preloaded `adm/daemons/chinesed.lpc`'s
  entire English↔Chinese translation dictionary, restored via
  `restore_object(file, 1)` on every boot) failed with
  `*restore_object(): Illegal mapping format while restoring dict.`
  every single boot, silently leaving the whole in-game translation
  feature permanently empty (caught by `master.lpc`'s own `preload()`
  `catch()`, so non-fatal but invisible unless you check
  `log/preload.log`). Root-caused by embedding the save file's one
  `dict (["..."])` line into a throwaway test `.lpc` file and compiling
  it with `lpcc` directly (far more precise than reasoning about
  `restore_object()`'s own generic error text) — found a genuine
  syntax error, not just a suspicious control byte: one dictionary
  entry, `"outfit kick":"踢技全餐\","anemometer":"風速計"`, has a
  stray backslash immediately before what should have been the value
  string's closing quote (`踢技全餐\"` instead of `踢技全餐"`), which
  escapes past the intended closing quote and swallows the rest of the
  mapping literal into one string until the next real unescaped quote.
  Fixed by removing the stray backslash directly in the shipped
  `data/chinese.o`; re-verified restore succeeds cleanly (confirmed via
  the same throwaway-test-file technique, then via a real boot showing
  an empty `log/preload.log`).
- **The identical stray-backslash-before-closing-quote typo, repeated
  independently across 9 more source files** — found by grepping the
  whole tree for `\",` after the `chinese.o` diagnosis above suggested
  it might not be a one-off. 2 of the 11 total hits found this way
  turned out to be unrelated, correctly-escaped `\"` sequences inside
  ordinary strings (`obj/roommaker.lpc`, `adm/daemons/buildingd.lpc` —
  both compile fine, left untouched). The other 9 are genuine hard
  compile failures, all fixed by removing the stray backslash:
  - `world/area/four_wheel_tower/npc/fire_sk.h` (a **shared** combat
    message string, `message_vision(sprintf("...龜派氣功\"NOR"...`,
    `\"` immediately before what should be the closing quote of a
    string-macro-string concatenation chain) — this single header is
    `#include`d by **10** NPC files (`monkey1/2/3`, `kingkong1/2/3`,
    `ape1/2/3`, `baboon3`), all 10 of which failed to compile until
    this one shared fix.
  - `world/area/muye/npc/nightkid.lpc` (5 instances in one acupoint-name
    array literal — `"腎俞\"`, `"肺俞\"`, `"心俞\"`, `"氣海俞\"`,
    `"厥陰俞\"`).
  - `world/area/sand_hole/npc/doctor.lpc` (`"阿蓋\"`), `world/eq/leg/gai.lpc`
    (`set_name(HIG"阿蓋\"NOR, ...)` — a real, reachable equipment item,
    not personal-sandbox content).
  - 6 further `daemon/skill/piece/martial/*.lpc` files
    (`gun_finger`, `gun_ten`, `gun_gentian`, `animal_yan`,
    `briar_suffuse`, `gun_ban`, `gun_whip` — all sharing one
    copy-pasted `"膝蓋\", "膝部", ...` body-part-list literal).
  - `u/r/roger/work_q/wwizall.lpc` (a slightly different shape: not a
    missing backslash-escape but a misplaced closing quote —
    `set_name("【"HIR"神化"HIW"卷軸"NOR"】, ({ "book"...` was missing
    the `"` that should have closed the string right after `】`, so
    the string swallowed the following `, ({ ` and the bare identifier
    `book` broke the syntax on the next token; fixed by adding the
    missing `"` in the right place: `"】", ({ "book"...`).
  - `u/s/savior/board/savior.lpc`: unrelated one-off typo found in the
    same investigation pass — `inherit BULLETIN_BOARD` missing its
    terminating semicolon. Added it.
- **Unguarded `load_object(0)` in `logind.lpc`'s `enter_world()`** —
  `err = catch(room=load_object(user->query("startroom")))` passes
  whatever `query("startroom")` returns straight to `load_object()`
  with no type check; for a brand-new character (unset `startroom`/
  `recoverroom` properties — always the case on first login) this is a
  bare `int 0`, and this driver throws `*Bad argument 1 to
  find_object() Expected: string Got: 0` instead of MudOS's more
  tolerant nil-coercion. The `catch()` already present meant this
  never blocked login in practice (the very next fallback,
  `load_object(START_ROOM)`, always succeeds and the character lands
  correctly — confirmed live, `look` always showed the correct
  starting room even before this fix) — but it silently wrote 1-2
  runtime-error entries to `log/catch_error` on **every single new
  registration**, an "MudOS tolerated a nil call/load, this driver
  enforces strict typing" case matching the class already catalogued
  for the ES2 family elsewhere in this collection (e.g. `demonangel`'s
  `carry_object()`/`move()` fixes). Fixed by guarding both call sites
  with `stringp()`:
  ```lpc
  room = 0;
  if( stringp(user->query("startroom")) )
      err = catch(room=load_object(user->query("startroom")));
  ...
  room = 0;
  if( stringp(user->query("recoverroom")) )
      err = catch(room = load_object(user->query("recoverroom")));
  ```
  Verified: `log/catch_error` is empty after a fresh registration,
  where it previously always had these two entries.
- **`feature/save.lpc`'s shared `restore()` mixin left
  `restore_object()` uncaught** — this one function backs `restore()`
  for essentially every persistent class in the archive (daemons,
  areas, bulletin boards, etc., via `inherit F_SAVE`). The overwhelming
  majority of shipped saves restore cleanly (confirmed: the
  `chinese.o` fix above was the only *dictionary-class* corruption
  found), but at least two old bulletin-board saves are corrupted in a
  way that isn't a simple stray-backslash typo and wasn't chased down
  line-by-line (they're large files of genuine multi-year, multi-line
  **real historical player post content**, not something to
  hand-edit/guess-fix per this project's "don't invent or restore
  content" boundary — see AGENTS.md §7.7's identical `jyqxc` precedent
  for "reformatting legacy corrupted saves is out of scope, fix the
  code path instead"): `data/board/propose.o` (`*restore_object():
  Illegal mapping format while restoring dbase.`) and
  `data/board/bug.o` (`*restore_object(): Invalid utf8 string while
  restoring dbase.`). Confirmed live: a wandering wizard-homage NPC
  (`world/area/wizard/npc/luky`/`annihilator`, both on the
  preloaded-area's own random-walk AI) stepping into
  `world/area/wizard/{propose,bug}` triggers each room's own
  `create()` → its bulletin board's `create()` → `setup()` →
  `restore()`, hard-erroring `create()` uncaught before this fix (the
  room/board object simply fails to finish loading — this is also why
  both `/world/area/wizard/bug` and `/world/area/wizard/propose`
  appeared as bare, textless `lpcc_check.sh` "Fail to load object"
  failures with no visible error text: `lpcc`'s per-target invocation
  doesn't surface uncaught *runtime* create() errors as diagnostic
  text the way it does compile-time syntax errors). Fixed at the
  shared mixin, benefiting every caller uniformly (same "fix once at
  the shared utility" shape as `demonangel`'s `feature/move.lpc` catch()
  fix):
  ```lpc
  int restore()
  {
      string file;
      mixed err;
      int ret;
      seteuid(getuid());
      if( stringp(file = this_object()->query_save_file()) ) {
          err = catch(ret = restore_object(file, 1));
          if( err ) return 0;
          return ret;
      }
      return 0;
  }
  ```
  Verified live: both boards' rooms now load without error; the two
  still-corrupt saves surface as caught, properly-logged
  `log/catch_error` entries (routed through `master.lpc`'s real
  `error_handler()` apply) instead of aborting anything. The
  underlying board *content* remains genuinely corrupted/unreadable
  (both boards effectively start empty) — a pre-existing data
  integrity gap, not something restored.

## Confirmed NOT needed / pre-existing content, not fixed

- **`daemon/class/naruto/assassin.lpc`, `daemon/condition/hair_cd.lpc`,
  `daemon/condition/rain.lpc`** — each fails to load with a generic,
  textless `lpcc_check.sh` "Fail to load object" (same
  runtime-error-not-surfaced-by-lpcc limitation noted above). Root
  cause, found by reading `adm/daemons/daemond.lpc`'s
  `register_class_daemon()`/`register_condition_daemon()`: each throws
  a real `error("DAEMON_D: registration conflict, and access
  denied.\n")` when a file registers a class/condition name that the
  daemon's own saved registry (`data/daemon.o`) already maps to a
  *different* file. Checked `data/daemon.o` directly: `"class:assassin"`
  is registered to `/daemon/class/naruto/police` (not `assassin`),
  `"condition:hair_cd"` to `/daemon/condition/hundred_cd`, and
  `"condition:rain"` to `/daemon/condition/elf` — all three of *these*
  specific files are confirmed-orphaned duplicates/superseded drafts
  (zero references anywhere else in the tree by their own path), not
  the live, currently-registered owner of that class/condition name.
  Genuine pre-existing content state (an old renamed/duplicated
  skill-class file left behind), not a driver-compat bug — not fixed.
- **The remaining ~45 `lpcc_check.sh` failures** are entirely personal
  wizard sandbox content under `u/` (`byron`, `savior/area/abaddon`,
  `york`, `mouse` — by far the largest cluster, `roger`, `hitomi`,
  `alickyuen`, `acme`, `flying`) plus 2 plain-text `doc/wiz/{ref,concepts}/
  lpc` files that `convert_lib.sh`'s extension-based rename swept up
  (Usenet-post-style prose, not real LPC source, same class as
  `demonangel`'s identical `doc/ref/lpc.lpc` finding). Spot-checked
  several: some are genuinely broken/incomplete personal drafts
  (`u/b/byron/skyclub/area01.lpc` ends mid-statement with a bare stray
  `x` token — an unfinished edit, not something to guess-complete;
  `u/m/mouse/shadow/copy.lpc` calls `::evade()` against a parent that
  never defines `evade()`; `u/m/mouse/lv60/npc.lpc` references an
  undefined `do_fight` in a closure), others are simply unreferenced by
  anything else in the tree (`u/m/mouse/bone/marsh.lpc` — confirmed via
  `grep -rl`). None of the 48 remaining failures are reachable from the
  registration/gameplay path exercised below.

## Network / outbound-connections check (AGENTS.md caveat)

Two real socket-touching subsystems exist in this archive:
`adm/intermud/i2d.lpc` (a full Intermud-2 UDP service — `create()`
immediately does `socket_create(DATAGRAM, ...)` +
`socket_bind()` + `resolve()`) and `adm/daemons/userid.lpc` (a
port-113 ident-lookup client). **Neither is preloaded**
(`adm/etc/preload` has no `i2d`/`userid`/`dns_master` entry — the
archive doesn't even ship a `dns_master.lpc`), and grepping every
caller: `i2d.lpc`'s only non-`adm/intermud/`-internal caller is
`cmds/wiz/mudlist.lpc` (an explicit wizard-only command); `userid.lpc`'s
only two call sites, both in `logind.lpc`'s `enter_world()`, are
**commented out** (`// IDENT_D->query_userid(...)`) — confirmed dead on
the actual login path (a `cmds/wiz/userid.lpc` wizard command is the
only live caller). This lib makes **zero outbound network connections**
during boot or during the full registration/gameplay test below; safe
for an automated reboot loop.

## Boot / registration verification

- `~/src/fluffos/build-debug/src/lpcc`, single-file, confirmed clean on
  all core base classes before ever running a full batch sweep (per
  this project's RAM-safety discipline): `adm/obj/master`,
  `adm/obj/simul_efun`, and a scoped `--batch` run over all 74
  `std/*.lpc` + `feature/*.lpc` files — 74/74 passed (peak RSS
  14MB, ~1s).
- Full `lpcc_check.sh` batch sweep (all 2,895 objects): peaked around
  ~670MB RSS (well under the 10GB safety threshold), completed in well
  under a minute. First pass: 2,828/2,895 (97.7%) before any fixes.
  After applying all fixes above: **2,847/2,895 = 98.3%** pass, 48
  failures remaining, all confirmed personal-sandbox/dead-content per
  the section above.
- Real `build-debug` driver boot on port 40235: clean, `Accepting
  telnet connections` banner, zero fatal `debug.log` errors (only
  benign compile warnings, correctly routed to `log/log` after the
  `log_error()` fix, never shown to a connecting player).
- Full registration flow verified via raw socket scripts
  (`scripts/mudclient.py`), multiple independent runs with real
  Chinese names (`qinfeng`/秦風, `qinfengb`/秦楓, `qinfengc`/秦雪,
  `fluffos`/浮浮): English id (3-10 letters only — digits rejected
  with a clear message) → confirm new character (y/n) → password
  (entered twice) → email address → gender (m/f) → Chinese display
  name → lands in 巫師神殿 ("Wizard's Temple",
  `/world/area/wizard/guildhall`, populated by several
  homage/lineage NPCs including 天朝帝國 阿奈雷特(Annihilator), the
  original ES2 author). `look` correctly re-displays the room; `score`
  shows a fully populated character sheet (level/age/race/gender, six
  attributes, HP/MP/energy bars, an ASCII equipment-slot diagram);
  `who` shows the correct player-list table; `say` produces the
  correct self-echo; `whoami` shows the correct UID/EUID; relogin
  (restore path) works cleanly with no re-registration prompt; `quit`
  produces a clean "歡迎下次再來！" every time. **Zero occurrences**
  of the garbled `！·#￥%……—*（` line and **empty** `log/catch_error`
  across the final verification runs (both were reliably present/
  non-empty on every run before the `log_error()` and `load_object(0)`
  fixes above).
- Admin account seeded: id `fluffos`, password `Mud@2026`, display
  name 浮浮 (title shown in-game: 天尊). Granted `(admin)` via this
  lineage's own mechanism (identical to `huoying`/`demonangel`/`zhyx`):
  appended `fluffos (admin)` to `adm/etc/wizlist` (plain `<euid>
  (status)` text format) alongside the pre-existing `mudren (admin)`
  entry. Verified: `fluffos`/`Mud@2026` login succeeds, `look` shows
  the wizard-only room-path suffix (`/world/area/wizard/guildhall`),
  `update /adm/obj/master` succeeds ("master: loaded successfully.
  重新編譯 /adm/obj/master.lpc ... 成功。") — the canonical
  read+compile ACL check per AGENTS.md §1.5.
- Save files for the orchestrator to add (not gitignored, normal add):
  `libs/naruto/work/data/login/f/fluffos.o`,
  `libs/naruto/work/data/user/f/fluffos.o`. All other test characters'
  save data (`qinfeng`, `qinfengb`, `qinfengc`) was deleted before
  finishing, per convention.

## Not run this session

- **LPC formatter (§9)**: not run — every edit this session was small
  (a handful of lines each: one macro constant, one string-literal
  backslash removal repeated across a handful of files, one shared
  mixin's `catch()` guard) and manually reviewed against the
  surrounding code's existing style rather than auto-formatted.
- **Full deep §10.7-style playthrough / WASM pass**: out of scope for
  this onboarding session per the task brief (native boot +
  registration verification only).

## 深度功能測試（§10.7 round two, 2026-08-27）

Full continuous playthrough per AGENTS.md §10.7: registered a real test
character (`qinfengf` / 秦風德, deleted before commit), tested
look/score/inventory/who/whoami through several state changes (post-
register, post-village-join, post-combat), village join, safe-sparring
combat, quit/relogin persistence (twice, including a real reconnect
after several minutes of intervening investigation work). Admin account
`fluffos`/`Mud@2026` re-verified working (login, wizard room-path
suffix, no password-policy issue). Two real, severe programming bugs
found and fixed live; the five standing cross-cutting patterns
(§7.121/§8.3a/§7.122/§7.123/§7.124) were checked systematically, one
more (benign) §8.3a instance found and fixed, the rest confirmed clean.

### Bug 1 — §8.1 length-gate variant: `is_chinese()`'s `strlen(str)>=2` tail-slice gate rejected every odd-length Chinese name

`adm/simul_efun/chinese.lpc`'s `is_chinese(str) { if( strlen(str)>=2 &&
str[0] > 160 ) return 1; return 0; }` is the exact length-gate variant
already documented in AGENTS.md §8.1 (found previously on `dfgsiiv13b`).
`adm/daemons/logind.lpc`'s `check_legal_name()` calls it on a *tail
slice* of the candidate name at every even byte-position
(`is_chinese(name[i..<0])`, a GBK-byte-era idiom meaning "is there a
full 2-byte hanzi starting here") — under this driver's per-codepoint
`strlen()`, the LAST character's tail slice is always exactly 1
character long, so `strlen(str)>=2` is false and `is_chinese()` always
returns 0 for it whenever that lands on an even loop index, i.e.
whenever the name's total character count is **odd**. Confirmed live:
a 2-character name (`秦楓`) registered fine, but a 3-character name
(`秦風德`) was rejected every time with "對不起，請您用「中文」取名字。"
— exactly the "some lengths work, some don't, no obvious pattern from
one test name" symptom AGENTS.md §8.1 warns about. This also explains
why the *onboarding* session's own registration verification missed it
entirely: all 4 of its test names (`秦風`/`秦楓`/`秦雪`/`浮浮`) happened
to be 2 characters long.

**Fix** (`adm/simul_efun/chinese.lpc`), per §8.1's documented remedy —
drop the length requirement, check only the first character's codepoint
range regardless of the slice's total length:
```lpc
int is_chinese(string str)
{
    if( !strlen(str) ) return 0;
    return str[0] >= 0x4e00 && str[0] <= 0x9fff;
}
```
Verified live: a fresh 3-char-name registration (`王小明`) and a
5-char one both now succeed; a 2-char name still works as before.
`is_chinese()`'s two other call sites (`chinese.lpc`'s own
`break_chinese_string()`, `channeld.lpc`'s emote-detection) also pass
tail-slices or whole strings — the first-character-only check is
correct for all of them.

**Sibling check**: `huoying` (byte-identical `master.lpc`) is worth a
quick grep for the same `is_chinese()`/`check_legal_name()` shape if it
is ever deep-tested, though its own NOTES.md describes it as having no
built-out game content beyond the bootstrap wizard room, so this may
never be exercised there.

### Bug 2 — new bug class, added as AGENTS.md §7.126: two independent driver-incompatibility bugs together made the ENTIRE built-out game world (not just the tutorial hub) unreachable from a fresh registration

Found by trying to walk from the starting room (`世界巫師神殿`) to
anywhere else. Two separate, compounding bugs, both fixed:

**2a — `command_hook`'s movement gate rejected any non-`string` exit
value, silently blocking the bare compass word the room itself
advertises.** `feature/char/command.lpc`'s central dispatcher only
routes a bare direction word (e.g. `east`) to `/cmds/std/go.lpc` when
`stringp(environment()->query("exits/" + verb))` is true:
```lpc
else if( (verb != "go") && environment()
         &&	stringp(environment()->query("exits/" + verb))
         &&	GO_CMD->main(this_object(), verb) )
```
But an "exit into a coordinate-based AREA" is legitimately authored as
a **mapping** (`{"filename":..., "x_axis":N, "y_axis":N}`) — used by
180+ room files in this archive, e.g. `world/area/wizard/propose.lpc`'s
own `"east"` exit — and `go.lpc`'s `do_room_move()` already fully
supports and correctly resolves that shape. The `stringp()` gate
rejected it outright, so typing the *exact word the room's own `look`
listing shows* (`這裡明顯的出口是 west 和 east。`) produced the
driver's generic unrecognized-command fallback (`config.fluffos`'s
`default fail message`, which happens to be in Simplified Chinese —
initially mistaken for a mudlib string, traced to the driver's
`__DEFAULT_FAIL_MESSAGE__` config value via `strings` + a grep of
`add_action.cc`'s `notify_no_command()`) with **zero indication the
real problem was a type check**, not a missing exit. The single-letter
alias route (`e` → `aliasd.lpc` → `go east`) happened to bypass this
gate entirely (`verb=="go"` skips the branch), which is why the
onboarding session's registration test — which never left the starting
room via a coordinate-based exit — never hit this.

**Fix**: accept any defined exit value, matching `go.lpc`'s own type
handling, instead of requiring a string:
```lpc
else if( (verb != "go") && environment()
         &&	environment()->query("exits/" + verb)
         &&	GO_CMD->main(this_object(), verb) )
```

**2b — NEW BUG CLASS (added as AGENTS.md §7.126): stale `.c` extensions baked into `.o` save-file DATA (not source) for every coordinate-AREA room-exit door, surviving this project's own `.c`→`.lpc` rename.** Even after fixing 2a, walking onto
several of the wizard-temple AREA's own door tiles (e.g. the free
`transfer` room that is the *sole* route from the tutorial hub to
`muye`/`whale_island`/`sifa_isle`) still failed with a generic "這個方
向的出口有問題，請通知管理者來處理" error. Root cause: `std/area/map.lpc`'s
`valid_leave()` resolves a door tile's `room_exit`/`area_exit` value
through the AREA's own `file_path()` helper (substituting the
`__DIR__`/`_DIR_*_` macro placeholders these values are stored with),
then calls `load_object()` on the result — but the **stored value
itself** still carries a literal `.c` extension from before this
archive's `.c`→`.lpc` conversion (e.g. `"__DIR__transfer.c"` resolves
to `/world/area/wizard/transfer.c`, but the real file is now
`transfer.lpc`). Unlike the original MudOS driver (`.c`/`.lpc`
interchangeable), this driver resolves an explicit extension exactly,
so `load_object()` silently returns 0 and `valid_leave()` rejects the
move. **This is not confined to one room** — a corpus grep across every
`world/area/**/*.o` file found **210 affected save files / ~969 stale
`.c` references** to `room_exit`/`area_exit`/`filename` values,
spanning virtually every built-out domain (`muye`, `whale_island`,
`sifa_isle`, `four_wheel_tower`, `god_forest`, `sand_hole`, etc.) — in
practice this made the ENTIRE hand-built game world beyond the
tutorial-area's plain-string exits unreachable via ordinary movement,
since the free `transfer` teleport hub (the game's own documented
"level 1 is free" route out of the tutorial area) was itself one of
the broken doors.

This is a distinct class from AGENTS.md §4.2 item 2 ("bare paths in
plain-text data files") — that class is a literal, static path string;
this one is a macro-style placeholder (`"__DIR__foo.c"`) resolved at
runtime through a custom substitution function, which is why it wasn't
caught by `convert_lib.sh`'s source-only `.c`-reference fixups (`.o`
save data is out of scope for that sweep) or by any live `look`/short
single-room registration test. **Fix** — patch the single choke point
both `room_exit` and `area_exit` resolution flow through
(`std/area/map.lpc`'s `file_path()`), stripping a trailing bare `.c`
after the macro substitutions:
```lpc
if( strlen(dir) > 2 && dir[strlen(dir)-2..] == ".c" )
    dir = dir[0..strlen(dir)-3];
```
This transparently fixes all 210 affected `.o` files without touching
any of them directly (`.lpc`-suffixed values are unaffected — `.lpc`'s
last two characters are `pc`, never matching the check). Verified live:
`load_object()` on `transfer`'s resolved path now succeeds (confirmed
via a direct `eval`), and a test character walking `east` from
`world/area/wizard/propose.lpc` — previously blocked by bug 2a — now
correctly lands in the `wizard.lpc` AREA at the exact coordinate the
room's own exit mapping specifies; from there the character reached
`muye` village (via an `eval`-assisted reposition, since the coordinate
grid's own live-redrawing ANSI map view made scripted multi-step
compass-walk timing unreliable for further live confirmation — see
"Not fully confirmed live" below), joined the 木葉 (Muye) village via
`say 加入` to 伊魯卡 (confirmed: title changed to `木葉村成員`), and
fought the safe practice dummy (`world/npc/stake.lpc`, `no_combat`/
`no_defend`/`no_evade`, commented-out `receive_damage()` — this
archive's own designated §10.7 "safe sparring mechanism") via `fight
stake` with real damage messages and energy-point cost, confirmed
persisting across quit/relogin.

**Added as new AGENTS.md entry `### 7.126`** (this is a materially
different mechanism from every existing `.c`/`.lpc`-rename catalog
entry in §4.2 — data-embedded macro placeholders resolved by a custom
per-lib function, not a literal path) — flagged there for a corpus-wide
check on any other archive using a similar coordinate-AREA engine with
a `__DIR__`-substitution-style save format (this ES2/Neolith lineage's
`std/area/map.lpc` in particular — `huoying`, `zhyx`, `yanhuangwuhun`,
`demonangel`, `es2`, `haiyang2` are the already-identified siblings,
though most have far smaller or no built-out AREA-grid game worlds so
the blast radius will vary; worth a `grep -c '\.c"' world/area/**/*.o`
sanity check on each before assuming it's unaffected).

### Standing cross-cutting patterns (§7.121/§8.3a/§7.122/§7.123/§7.124) — checked explicitly

- **§7.121 (float economy math declared `int`)**: not found. Checked
  every currency/shop file (`std/money.lpc`, `adm/daemons/exchanged.lpc`,
  `std/room/hockshop.lpc`, all 6 `bank.lpc` variants) — all arithmetic
  is plain integer, no float division/multiplication anywhere in a
  value/price/cost computation. `adm/daemons/combatd.lpc`'s
  `normalDistribution()` does real float math but is correctly declared
  `float` throughout (not a false instance).
- **§8.3a (`private` demoted after inheritance, blocking `add_action`)**
  — **one confirmed, fixed instance**: `feature/char/command.lpc`'s
  `cmd_quit()`/`cmd_update()` (both `add_action`-registered as `"quit"`/
  `"update"` fallbacks in the same file's `init_command()`) were
  declared `private int`, and this file is inherited into `std/char.lpc`
  → the player body, the exact §8.3a shape (`command_hook` itself was
  already correctly `protected nomask`, not `private` — no issue
  there). **Zero live impact confirmed**: both are explicitly documented
  in their own comments as *fallbacks* ("萬一 quit 指令壞掉時，備用的
  quit"), and the real "quit"/"update" verbs are handled by
  `command_hook`'s own `find_command()`-based dispatch to the real
  `QUIT_CMD`/`/cmds/wiz/update.lpc` regardless — confirmed live via
  every `quit` in this session working correctly. Fixed anyway (dropped
  `private`, zero behavior change to the working path) so the
  documented "backup if the real command breaks" intent actually works
  if it's ever needed. A second `private`-heavy file, `adm/obj/mailbox.lpc`,
  was checked and is **not** an instance — it is loaded standalone
  (never inherited via `include/globals.h`'s `MAILBOX_OB`), so its
  `add_action` calls register against the same file that declares the
  `private` functions — no inheritance boundary, no demotion.
- **§7.122 (autoload-style item duplication)** — investigated in
  depth, **confirmed NOT vulnerable**, unlike the TMI-2-lineage cases.
  This archive's `feature/user/autoload.lpc` (`save_autoload()`/
  `restore_autoload()`, also reused for ninja-pet persistence in
  `daemon/skill/naruto/ninja/{animal_taming,obj/pet}.lpc`) has the same
  *shape* (`restore_autoload()` unconditionally `new()`s every item
  with no "already present" guard) but not the same *precondition*:
  (1) this driver's `feature/save.lpc` wraps the raw `save_object()`/
  `restore_object()` efuns, which — unlike the TMI-2 port — never
  independently serialize inventory sub-objects at all, so there is no
  "baked into inventory twice" vector; (2) `restore_autoload()`'s only
  two call sites (`obj/user.lpc`'s `setup()`, called exactly once from
  `logind.lpc`'s `enter_world()`; `animal_taming.lpc`'s `call_dog()`,
  guarded against re-summoning over an already-live pet via
  `me->query_temp("pet")`) both run on a freshly-`new()`d object with
  guaranteed-empty inventory, and the net-dead/force-takeover reconnect
  paths (`logind.lpc`'s `reconnect()`) never re-call `setup()` on an
  already-live body. No fix needed; documented here since it's exactly
  the shape the pattern describes and is worth ruling out explicitly
  rather than skipping.
- **§7.123 (bare file-scope `IDENT = (...)` statement)**: not found.
  The only two matches for the detection grep
  (`^[a-zA-Z_][a-zA-Z0-9_]* = \(\[|\(\{`) are `std/area.lpc`'s
  `LOO = ({}); icon = ([]);` (inside `save()`) and
  `world/item/cchess.lpc`'s `TABLE = ([...`(inside `init_tab()`) — both
  genuinely inside a function body, just zero-indented.
- **§7.124 (fraction vs. percentage unit mismatch)**: not found. The
  only percentage-threshold mechanism in this archive (`cmds/usr/wimpy.lpc`'s
  auto-flee `wimpy <stat> at <ratio>`, backed by `feature/statistic.lpc`'s
  `st_notify` mapping) is `int`-typed end to end with no shipped default
  (0 = off until a player opts in) and its one runtime comparison
  (`st_current[type]*100/query_stat_maximum(type) < st_notify[type]`)
  correctly compares two same-unit 0-100 integer percentages. No
  `= 0.N;` literal assigned to an `int`-declared field anywhere in the
  corpus (checked via `grep -E '= 0\.[0-9]+;'` corpus-wide).

### Not fully confirmed live

- **Skill training was reached but gated by content, not a bug**: `train
  <skill> from ka` at the 木葉忍者學校 correctly reports "你必須要有
  陣營「muye」的聲望才能進行訓練" (village-reputation requirement beyond
  simple membership) — a legitimate, internally-consistent design gate
  (matches the newbie-help-documented reputation/quest system), not a
  bug; not pursued further per this project's content/design scope
  boundary.
- Reaching `muye` village and the practice-dummy room used an
  `eval`-assisted reposition (moving the already-registered test
  character directly via a second, admin-privileged connection) rather
  than a pure scripted compass walk, because the coordinate-AREA's own
  live-refreshing ANSI map view made a purely scripted multi-step
  walk's timing unreliable to interpret (repeated identical `--send`
  lines sometimes landed differently than expected against the
  redrawing screen) — this is a test-tooling limitation, not a
  suspected bug; the two real bugs above (2a/2b) were independently
  confirmed via direct `eval` calls to the exact functions involved,
  not dependent on the flaky manual-walk timing.
- Deeper economy/shop and death/respawn flows: not reached live this
  session (time budget went to the movement-blocking bugs, which were
  higher severity — the entire built-out world was unreachable before
  the fix, which is a precondition for testing everything downstream of
  it).

### ES2-family cross-check (2026-08-27): AGENTS.md §7.129 `tell_room()` bug found and fixed — NOT on the core death path, but real elsewhere

Following up on `es1`'s severe §7.129 find (a shared `tell_room()`
wrapper forwards its omitted `exclude` arg to `message()` as a literal
`int(0)`, which this driver's `message()` rejects), checked this direct
ES2-family descendant. `std/char.lpc`'s core `die()` uses
`message_vision()`, not `tell_room()`, for its death announcement —
explaining why this bug went unreported before, despite this lib
already having real bugs found and fixed earlier in this same
document. But `adm/simul_efun/message.lpc`'s `tell_room(ob, str,
exclude)` still unconditionally forwarded the bare, defaulted
`exclude` straight to `message()`, and a real 2-argument call site
exists in `obj/user.lpc`'s `net_dead()` (the "時空一陣波動...瞬間由這個
世界消失" announcement made on every abrupt disconnect when the
player isn't inside an area-room). This would have crashed uncaught on
every ordinary net-dead disconnect. **Fix**: `message("tell_room",
str, ob, exclude)` → `message("tell_room", str, ob, exclude ||
({}))`, identical pattern to `es1`/`es2`/`haiyang2`/etc. Verified live
using this lib's own `cmds/adm/eval.lpc` (a genuine `eval` command,
unlike most siblings): post-fix, `eval tell_room(environment(me),
"TESTMSG_2ARG_OK\n"); return 1;` and the 3-arg form both completed
with no crash. `include/compress_obj.h` (the sibling §7.14 bug from
the same `es1` finding) does not exist anywhere in this lib's tree —
not applicable.

## WASM status audit (2026-09-01)

`playable`. Booted `~/src/fluffos/build-wasm/src` via
`scripts/wasm_client.js` -- clean boot, zero fixes needed. Full session
verified with a real Chinese name: registration (English id, y/n
confirm, password + confirm, email, gender m/f, Chinese display name),
landing in 巫師神殿 (Wizard's Temple), `look`/`score`/`quit` all
correct. Consistent with this lib's own "confirmed making zero
outbound network connections" finding above -- no sockets-package
issues encountered.

## 深度功能测试（§10.7，2026-10-08）— 编译警告整理

`scripts/lpc_warnings.py naruto --fix` 加 `scripts/lpc_fix_no_effect.py --apply`，共改动 260 个 `.lpc` 和 3 个 `.h`（多为删去未用的局部变量）。HEAD 与工作树分别加载（新进程）：257 -> 257 通过，无回退；改过的头文件的 43 个包含者 42 -> 42 通过。启动时警告 12 -> 0；新进程登录（输入名字）正常。
手改 `adm/daemons/logind.lpc`：`reset()` 的 `room`、`ob` 只在 `#if 0` 里用到，声明挪进去；`init_new_body()` 里从未用到的 `penalty` 删去。

## 深度功能测试（§10.7，2026-10-08）— `.lpc` 后缀的定宽切片

`.c` 改名 `.lpc` 时只改了字符串没改切片宽度：`f[<2..] == ".lpc"` 拿两个字符比四个字符，永远不成立（`!=` 永远成立），按后缀筛文件、去后缀的代码因此从不运行或截成 `x.l`（KB 06 §7.238）。`scripts/lpc_lpc_suffix_slice.py --apply` 改了 1 处比较、0 处去后缀（如 `cmds/wiz/update.lpc`）；改动的文件 HEAD 与工作树分别加载（新进程），无回退。

- 2026-10-10：`work/.gitignore` 的 `debug*` 规则把 4 个 efun 说明文件（`doc/efuns/debug_info`、`debugmalloc` 及 `doc/wiz/efuns/internals/` 下的同名文件）挡在版本库外，站点上 `help debug_info` 找不到；已 `git add -f`（KB 02 §2.2）。

- 2026-10-10：编译警告第二轮（按驱动报告逐条修）：按位 & 改逻辑运算 0 处，返回类型/原型 0 处，NPC+F_UNIQUE 的 init() 0 个，带初始化的未用局部变量 2 个，只在 #if 分支用的声明移进分支 0 个文件；改动 2 个文件，HEAD 与工作树各载入一次无回退（2 objects; HEAD PASS 2, tree PASS 2; regress 0; newly loading 0），这些文件的警告 2 -> 0。

## 编译警告收尾（2026-10-13）

手工清零；改动的 11 个对象（含 `cmds/std/kill` 和几个 NPC）在 HEAD 与工作树各载入一次，regress 0。

- `cmds/std/kill.lpc` 先问目标 `obj->accept_kill(me)`，非零就不再动手（`if (... && obj->accept_kill(me)) return;`），所以 `accept_kill()` 的返回值是有意义的。八个 NPC（`u/m/mouse/bone/npc/ton`、`world/area/` 下的 `ka`、`clemens`、`johnson`、`nightkid`、`ye`、`lu`、`xiao`）返回 `int`，而它们继承的 `feature/npc/` 六个职业基类（villager、soldier、fighter、bandit、seasoldier、seabandit）写的是 `void`。基类改 `int accept_kill(object ob)`，`return;` 改 `return 0;`、末尾补 `return 0;`——`void` 的结果本来就当 0 读，行为不变，签名与子类一致。

- 2026-10-14：新驱动（FluffOS 970d9f09）报 `Float value truncated to int`（#1426）。27 个文件 40 处：赋值、初始化、return 改写成 `to_int(...)`（值不变，只是写明截断）。改动的对象新进程各载入一次，无回退（`scripts/lpc_fix_float_trunc.py`，KB 04 §6.10）。
- 2026-10-14（续）：留言板存档里有 BBS 彩色字，彩色控制码夹在一个双字节字的两个字节中间（前字节、`ESC[1m`、后字节），另外有被截断的半个字，所以整份文件按任何编码都解不开，留言板一直是空的。`scripts/lpc_save_encoding.py` 先把控制码挪到字后面、丢掉孤立的前字节，再按本库的编码转成 UTF-8，结果按存档格式解析通过才写回。

## 存档读不出来：BIG5/GBK 0x5C 字后的反斜杠（2026-10-15，KB 03 §4.4）

`/data/board/propose.o`：第二字节为 0x5C 的字（功、许、么、俞、賊……）MudOS 存档时写成 `\\`，转成 GB 后字保留，多出的一个反斜杠转义了后面的引号（`成功\",` 字符串收不了尾），或反过来，MudOS 当作被 0x5C 转义的引号成了字符串的结尾（`出\"俞" >`）。`restore_object()` 报 `Illegal mapping format`，留言板等从空白开始。在出错处去掉或补上这一个反斜杠，直到能读回（`scripts/lpc_save_encoding.py --from-raw`），驱动核对全部能读回。

## `move()` 的目标房间文件不存在时不再抛错（2026-10-18，KB 06 §7.96）

`feature/move.lpc` 的 `move()` 把 `err = catch(dest = load_object(dest))` 当存在检查，可目标文件不存在时 `load_object()` 返回 0、`catch` 不触发，接着 `dest->receive_object()` 抛出 `Bad argument 1 to EFUN call_other()`。留言板 `std/bboard.lpc` 的 `setup()` 把自己 `move()` 到 `location` 房间，那是巫师的私人房间时（档案里没有这个文件），留言板连同刷出它的房间一起载入不了。`catch` 之后补上 `if (!objectp(dest)) return 0;`（kxkj 系是 `ob`），移动失败、对象留在原处。抽样的留言板原本就能载入，这一句只是防御。

## 登录密码超过 255 字节：`crypt()` 抛错（2026-10-20，KB 06 §7.294）

驱动的 `crypt()` 对超过 255 字节的密钥直接报错（`Error in crypt(), check your salt`），老驱动则按任意长度散列。在登录提示符下输入 256 字节以上的密码，密码检查那一行就抛错，连线停在一个裸的 `> ` 提示符上，登录走不完（`password` 指令的旧密码检查同样）；用 300 个 `x` 当参数的扫描发现的。`/adm/obj/simul_efun.lpc` 里补了一个同名的 simul_efun `crypt(key, salt)`：只有超长的密钥才被截短（先截到 255 个字符，再逐字符截到 `sizeof(to_buffer(key)) <= 255`，限制按字节算，一个汉字占三个字节），再交给 `efun::crypt()`；普通密码原样散列，已存的密码散列不受影响（`scripts/lpc_add_sefun.py crypt`）。

## sefun `cat()`：缺文件时 `write(0)` 报错（2026-10-20，KB 06 §7.297）

`void cat(string file) { write(read_file(file)); }`：文件不存在（压缩包没带的欢迎/公告文件，或只有运行中的 mud 才会写的日志）时 `read_file()` 回 0，`write(0)` 在本驱动里报 `Bad argument 1 to receive()`，调用者（登录对话、`cat` 指令）被中断；老驱动什么也不打印。改成 `write(read_file(file) || "");`（`scripts/lpc_fix_cat_unchecked.py`）。改动：`/adm/simul_efun/file.lpc`。

## 翻页器 `start_more(read_file(...))`：文件缺失时 `explode(0)`（2026-10-20，KB 06 §7.300）

东方故事系的翻页器 `void start_more(string msg) { ... explode(msg, "\n") ... }` 被这样调用：`start_more(read_file(HELP_DIR + "help/topics"))`、`start_more(read_file(NEWS))`。压缩包没带的文件使 `read_file()` 回 0，`explode(0, ...)` 在本驱动里报 `Bad argument 1 to explode()`（不带参数的 `help` 指令就是这样出错的），老驱动把 0 当空文本。在 `start_more` 开头加了 `if (!stringp(msg)) return;`（`scripts/lpc_fix_start_more.py`）。改动：`/feature/user/more.lpc`。

## 存档里的 `.c` 文件名改成 `.lpc`（2026-10-21，KB 03 §4.2 第 9 项）

存档里写着 `"/d/city/npc/wei.c"` 这样的文件名；extract 时源文件已经全部改成 `.lpc`，而驱动对带扩展名的路径只认字面，`new()` / `load_object()` / `move()` 都找不到它，调用方多半把失败当成「没有这个东西」悄悄跳过。本库 155 个存档共 1032 处按 `scripts/lpc_fix_save_dotc.py` 改成 `.lpc`（只改 `.lpc` 存在而 `.c` 不存在的字符串；玩家存档、备份、留言板、巫师目录和文件索引缓存不动）。`data/questd.o` 的 `assigner` 有 66 个 NPC 文件当键：改前一个都不存在（`getItemFile()` 本来就返回 `.lpc`），改后 66 个全部存在；`world/area/*` 里各建筑存档的 `filename` 指向地图房间 `muye.c` 之类，同样改成 `.lpc`。改动：`/data/questd.o`（314 处）、`/data/ward.o`（5 处）、`/world/area/bone/sell.o`（1 处）、`/world/area/bone/sell_s.o`（1 处）（等共 155 个存档）。

## `chpass`：先把参数写进日志，再对它 `sscanf`（2026-10-21，KB 06 §7.336）

管理员扫描里 `chpass` 不带参数报 `Bad argument 1 to sscanf() Expected: string Got: 0.`（`cmds/adm/chpass.lpc`）：指令先 `log_file("nosave/CHPASS", ... arg)`（`%s` 吃得下 0），再 `sscanf(arg, "%s %s", userid, new_passwd)`。静态扫描只看第一次提到参数的语句，现在会越过这种只是打印或记录的提及；在记录之前加 `if (!arg) return notify_fail("指令格式：chpass <使用者代号> <密码>\n");`。

## `log/` 下的日志子目录没有人建：写日志的 `write_file()` / `log_file()` 报错（2026-10-22，KB 06 §7.358）

这个库的代码往 `log/` 的 2 个子目录写日志：`log/http`（`obj/http.lpc`）、`log/intermud`（`adm/intermud/i2d.lpc`）。压缩包、`git clone` 和站点包里都没有这些目录（本地启动没有写过它们，`gen_keep_dirs.py` 没记），`write_file()` 对不存在的目录抛 `*Wrong permissions for opening file /log/dlog/money for append. "No such file or directory"`，调用它的函数在写日志那一行中断，后面的奖励、标志、步骤都没有执行。本库的 `log_file()` 是 `write_file(LOG_DIR + file, text)`，目录不存在就抛同样的错误（实测）。把 `log/http`、`log/intermud` 记进 `scripts/wasm_keep_dirs.txt`（`scripts/lpc_keep_log_dirs.py`；站点和 pristine 树按它建空目录）。证明（`scripts/lpcc_eval.py`，在 `/adm/daemons` 这类目录下的求值对象里写 `/log/zzdirprobe/...`，新进程）见 KB 06 §7.358 的实测表。

## 按字节写的汉字循环、茶馆猜诗和同盟频道标题（2026-10-23，KB 06 §7.363）

老档按字节做「一个汉字」：`while (i--) if (i % 2 == 0 && !is_chinese(name[i..<0]))` 只检查偶数下标，奇数位上的拉丁字母（`张a`）会过；茶馆猜诗 `mixup()` 用 `strlen(str)/2` 再 `j=j+j`、`str[k..k+1]` 交换两字节；泥潭系 `channeld` 的 `switch (strlen(fname)) case 4/6/8/10` 和 `strlen(family)==4/6` 按字节长度给同盟 / 门派名加空格。本驱动的 `strlen()` 和区间都按字符算。`scripts/lpc_fix_byte_char.py`：去掉奇偶项、把区间改成 `name[i..i]`，按字符重写 `mixup()` 并把 `strlen(first)>=14` 折成 7，频道标题的 case / 门派长度改成字符数（对照 aoxiangtianji）。本库 汉字循环 / `is_chinese` 区间 1 个文件。证明（`scripts/lpcc_eval.py`）：sjplii 的 `check_legal_name` 在 HEAD 接受「张a」、改后拒绝，两边都接受「张三」；xkx100 的 `clubpoem->mixup("离离原上草")` 得到「离离原草上」（真交换汉字）；nitan_san 两字同盟名得到 `【 兄  弟 】`。关键对象加载通过。

## 深度功能测试（2026-10-27，§6.10 未知 pragma save_binary/optimize）

删除本库中 FluffOS 不认的 `#pragma save_binary` / `#pragma optimize…` 行。


## 深度功能测试（§10.7，2026-11-10）— 重测

手启：`build-debug`；端口 40235。

覆盖：注册 `fluffos`/`Mud@2026`/浮浮 → 巫師神殿 `look`/`score`/`inventory`/`who`/`say` →
`east` 白魔法陣 / `west` 回神殿 → `quit` → 重连再进神殿/`score`/`quit`。

驱动 stdout：无 compile warning、无 runtime Error。无新编程缺陷。
（`data/login`/`data/user` 在本库 `.gitignore` 内，管理员档未入库。）

## 深度功能测试（§10.7，2026-11-14）

pristine + build-debug，归档端口 40235。**修复 `adm/obj/master.lpc` `connect(int port)` 缺少 `default:` 分支（KB 03 §5.3）**：原 `switch (port)` 仅匹配 `MUD_PORT`（40235）与 `HTTP_PORT`，导致非常规端口（49235）与 WASM（`port=0`）均返回 `0` 并拒收连接。将 `case HTTP_PORT:` 置于前、`case MUD_PORT:` 与 `default:` 合并。验证：`lpc_format_changed.py` 保留原格式、`lpcc --batch libs/naruto/config.fluffos adm/obj/master.lpc` PASS（0 警告），`play_boot.sh`（port 49235）+ `play_login.py` 与 `wasm_client.js`（`port=0`）均顺利连线并正常注册入场，stdout 0 错误/警告。

## 深度功能测试（§10.7，2026-12-15）— Wave 3 准备度与清理 `replace_program`

- 自动化探针：`play_survey.py --relogin` 8 步入场（`in:0`）；`play_sweep_many.py` `sweep`（85 动词 / 6 `needed-escape`）、`combat`（7 目标 / 2 `needed-escape`）、`walk`（5 房 / 12 步）全部 `0` 崩溃、`0` 控制台报错。
- 清理 `replace_program`：`scripts/lpc_drop_replace_program.py --apply naruto` 移除 22 个文件中的 22 处冗余 `replace_program` 调用（保留 2 处）。
- 复测：`lpcc` 全库扫描（2,847 个可编译文件 / 48 个巫师沙盒及文档文件）`0` 条真实编译警告。
