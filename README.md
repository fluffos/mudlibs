# mudlibs — 283 restored LPC mudlibs (232 unique games), playable in the browser

**▶ Play now, no install: https://mudlibs.fluffos.info/** (English default; Chinese UI at https://mudlibs.fluffos.info/zh/)

![Screenshot of the mudlibs.fluffos.info game gallery](docs/site-preview.png)

This repository is a working museum of LPC MUDs. It holds **283 restored
mudlibs from 232 distinct game codebases**: 211 Chinese MUDs from the golden
age of the Chinese MUD scene (mid-1990s to about 2015) and 72 games and
base libraries in English and other languages. Each one has been recovered
from an archive, converted to UTF-8 and fixed to run on the modern
[FluffOS](https://github.com/fluffos/fluffos) driver.

- **Chinese**: 侠客行, 笑傲江湖, 金庸群侠传, 西游记, 风云, 大唐双龙, 书剑天下,
  东方故事 and their many derivatives and forks. Most are wuxia (武侠) and
  xianxia (仙侠) worlds; there are also a GPLv2 Taiwanese life simulation, a
  Naruto-themed lib and a high-school simulator.
- **English and others**: the historic base libraries (LPMud 1.4.1/2.4.5,
  TMI-2, Nightmare, Dead Souls, Discworld, Foundation, Lima, Genesis) and
  games built on them, plus libs in Polish, Spanish and German.

Every restored lib runs two ways:

- **In the browser**: a WebAssembly build of FluffOS boots the whole game
  (driver, mudlib and virtual filesystem) inside a browser tab, with no
  server. The site at https://mudlibs.fluffos.info/ lets anyone click a
  game and start playing.
- **Natively**: the real FluffOS driver on a real telnet port, just as
  hosting the game worked in 2002, but with a 2020s driver and UTF-8 text.

## Support this project / 支持本项目

This archive is maintained by volunteers. Two things keep it going:

**1. Donate a mudlib.** The collection grows only when someone finds an old
archive. If you have a mudlib on an old disk, in a backup, in a forum
attachment or in an abandoned repository, please send it, whatever state it
is in: partial, broken, without player data, or in GB2312/BIG5. We preserve
the original archive untouched, credit you and the original authors, and
make the game playable in the browser. [Open an issue](https://github.com/fluffos/mudlibs/issues/new)
with a link or attachment and whatever you remember of its history. If you
are an original author and prefer that a lib not be published, tell us and
we will respect that.

**2. Donate to keep it running.** Hosting, build machines and the long hours
of restoration are funded by donations through the FluffOS
[Open Collective](https://opencollective.com/fluffos-579). Every
contribution helps restore the next game.

**捐赠 mudlib。** 这个收藏只有在有人找到旧存档时才会增长。如果你的旧硬盘、
备份、论坛附件或废弃的代码仓库里还留着 mudlib，无论是否完整、能否运行、
有没有玩家数据、是 GB2312 还是 BIG5 编码，都欢迎提供。我们会原样保存原始
存档，注明你和原作者，并让它在浏览器里重新可玩。请
[提交一个 issue](https://github.com/fluffos/mudlibs/issues/new)，附上链接或文件，
以及你记得的来历。如果你是原作者、不希望某个 mudlib 公开，告诉我们即可，
我们会尊重你的意愿。

**资助运行。** 托管、构建和大量修复工作的开销靠捐助维持，可通过 FluffOS 的
[Open Collective](https://opencollective.com/fluffos-579) 支持本项目。

## Fix your own mudlib — the repair toolkit

The scripts that restored this collection work on any LPC mudlib, including
the one you run today. Two commands import your lib (your original is never
touched), fix compile warnings at their source, and prove that every changed
object still loads:

```
scripts/toolkit_import.sh /path/to/your/lib mymud /path/to/your/config UTF-8
scripts/toolkit_fix.sh mymud
```

The toolkit converts encodings, renames `.c` to `.lpc` (FluffOS loads both),
and fixes unused locals, prototype mismatches, `&` written for `&&`, files
inherited twice and more. Every changed object is then loaded from your last
commit and from your working tree to check that nothing regressed. See
**[TOOLKIT.md](TOOLKIT.md)** for requirements, the workflow, what to do when
a lib does not boot, and the full list of tools. The knowledge base behind
it, more than 200 documented bug classes, each with symptom, cause, fix and
detection, is in [`docs/kb/`](docs/kb/).

## Quick start — play in the browser

**https://mudlibs.fluffos.info/** — the GitHub Pages site (built by
`.github/workflows/pages.yml`) hosts every converted lib as a click-to-play
page: it packs each `libs/<slug>/` tree into an in-memory filesystem image,
pairs it with the prebuilt WASM FluffOS driver from the latest fluffos
release, and generates an index page from the per-lib READMEs
(`scripts/gen_site_index.py`, `scripts/wasm_status.json`).

To smoke-test a lib under WASM locally without a browser:

```
node scripts/wasm_client.js ~/src/fluffos/build-wasm/src libs/<slug> \
    --timeout 20 --idle 1.0 --send "" --send "look" --send "quit"
```

To verify a packed site bundle boots: `node scripts/wasm_boot_check.js
<site/slug> <site/_driver>`.

## Quick start — run natively

Requirements: a FluffOS driver built from current master (the WASM and
native builds come from the same source; see `AGENTS.md` for build notes).

```
cd libs/<slug>
~/src/fluffos/build-debug/src/driver config.fluffos
```

Each lib has its own port (see the table below, and the lib's
`config.fluffos`), so several can run at once. Connect with any
UTF-8-capable telnet client, or the bundled test client:

```
python3 scripts/mudclient.py 127.0.0.1 <port>
```

Then register a character — these games generally ask for an English login
id, then a real Chinese name (e.g. 秦风), then a password. Each lib's own
`README.md` documents its specific login flow quirks (hidden BIG5 prompts,
client-version gates, startup grace periods).

## Admin account (管理员账号)

Every lib is being seeded with a **standard local admin account** so you
can immediately use wizard commands (`update`, `goto`, `call`, etc.)
without archaeology into each lineage's wizard-registration mechanism:

- **Login id: `fluffos`  Password: `Mud@2026`**
- A small per-lib patch also **allows connections from `127.0.0.1`
  unconditionally** (short-circuiting IP ban lists, site-restriction
  daemons, and registration throttles), so local and WASM play is never
  blocked by circa-2000 site-gating aimed at other people's networks.
- Legacy **connection-time gates are bypassed** the same way: startup
  grace periods ("server still starting, come back in 30 seconds/5
  minutes") and per-IP anti-flood throttles no longer apply to loopback
  connections. In-game content timers (quit-retention windows, save
  gates) are untouched — those are game design, not hosting protection.
- If a lib's own id/name rules force a different admin id or name, the
  exception is documented in that lib's `README.md` under
  「管理员账号 / Admin account」.

**If you host any of these games on a real network, change this password
first** — it is a published default, deliberately identical across all
libs for local convenience, and grants full in-game wizard/admin power
(including file read/write inside the mudlib).

## The collection — numbering, lineage, and status

Each **unique game/codebase** has a sequential number (`001`–`187`, still
growing as new archives get dropped in). Confirmed derivatives — later
snapshots, rebrands, site builds, and close forks of the *same* codebase —
share the base number with a `-1`/`-2`/`-3` suffix (e.g. `031`
金庸群侠传2008加强版, `031-4` its 侠客行三 rebrand). Lineage was established
by actually diffing core files (`master.c`, `chinese.c`, `logind.c`) across
archives — similar Chinese titles alone turned out to be a *very*
unreliable signal, in both directions. Numbers `9xx` are archives that
turned out not to be LPC mudlibs at all (DikuMUD/Merc C servers, a Windows
mud client, compiled-binary-only releases) or deliberately-deprioritized
English libs; one entry (`033-3`, a binary-only release with no source)
is cataloged for provenance but was never convertible and has no `libs/`
directory.

The same mapping is machine-readable in `lib_numbering.json`, and the raw
files under `archives/` are named `NNN[-M]_<slug>_<original-name>.<ext>`,
one file per distinct archive. `scripts/archives_manifest.tsv` lists each
file's SHA-256, size, catalog number and every name it was ever uploaded
under, so byte-identical re-uploads are kept once without losing provenance.

WASM status values: **playable** = full registration + gameplay verified
end-to-end in the WASM harness (registration, look/score/quit, and the
seeded admin account's login + a wizard command all confirmed); **limited**
= boots and plays under WASM with a known caveat documented in that lib's
own README; **partial (native only)** = an English-language lib
deliberately deprioritized per project policy (see `AGENTS.md` §10.6)
and not pushed through the WASM pass — none currently in the collection
(the sole prior example, `ds386`/Dead Souls, was purged as permanently
out of scope; its raw archive is preserved under `archives/`); **noboot**
= a genuine LPC mudlib that fails to boot for a structural reason unrelated
to this project's own conversion (a missing master object in the archive
itself, a different mudlib codebase family the driver isn't built for)
— not a pending-work item, filed for provenance. Every lib that has been through the
WASM pass also gets a periodic long-sit WASM boot-log sweep — not just a
quick login check — watching the driver's own output for several minutes
to catch lazily-triggered daemon/heartbeat failures that a fast smoke
test would miss; see `AGENTS.md` §10.0 for the tool and §7/§8 for the bug
classes it's found.

<!-- BEGIN NUMBERING TABLE (generated from lib_numbering.json) -->
| # | Slug | Game | Original archive | Port | WASM |
|---|---|---|---|---|---|
| 001 | `shzs` | 山海战神 | `山海战神.rar` | 40001 | WASM playable |
| 002 | `xzyx` | 星战英雄 | `星战英雄.rar` | 40002 | WASM playable |
| 003 | `xyxy2` | 小雨西游Ⅱ (Xiaoyu Xiyou II) | `20150716未知lib.zip` | 40003 | WASM playable |
| 003-1 | `xiaoyuxiyou` | 小雨西游 | `小雨西游.zip` | 40046 | WASM playable |
| 004 | `bxsj` | 书剑天下 (ShuJian MUD) | `bxsj.rar` | 40004 | WASM playable |
| 004-1 | `bxsj1` | 书剑·经典 (ShuJian Classic) | `bxsj1.rar` | 40005 | WASM playable |
| 004-2 | `jinyongwenzi` | 金庸文字版 | `金庸文字版 (1).exe` | 40083 | WASM playable |
| 005 | `chidi` | 江湖 I (Jianghu I) | `chidi.rar` | 40006 | WASM playable |
| 006 | `ds386` | Dead Souls 3.8.6 | `006_ds386_ds3.8.6.zip` | 40205 | WASM playable |
| 006-1 | `dsI` | Dead Souls I | `lpmuds.net/files/deadsouls/dsI.zip, recovered via Wayback Machine 2026-08-26 (https://web.archive.org/web/20160306035507id_/http://lpmuds.net/files/deadsouls/dsI.zip; original site down)` | 40225 | WASM playable |
| 006-2 | `dsII` | Dead Souls II | `mudbytes.net/files/download/843/, recovered via Wayback Machine 2026-08-26 (https://web.archive.org/web/20190802021627id_/http://mudbytes.net/files/download/843/; original site down)` | 40228 | WASM playable |
| 006-3 | `dsIII` | Dead Souls 3.0 | `mudbytes.net/files/download/2733/, recovered via Wayback Machine 2026-08-26 (https://web.archive.org/web/20190802014424id_/http://mudbytes.net/files/download/2733/; original site down)` | 40229 | WASM playable |
| 006-4 | `deadsouls_fluffos` | DeadSouls-FluffOS2019 | `git clone https://github.com/fluffos/dead-souls (HEAD 4e07e92, 2026-09-12; mudlib root is the repo's lib/ directory; .lpc + §9 formatted on the fluffos-org repo)` | 40207 | WASM playable |
| 007 | `dtsl` | DTSL | `DTSL.7z` | 40008 | WASM playable |
| 007-1 | `dtslmud` | 大唐双龙传（LLMUD） | `LLMUD(大唐双龙)v_0.11版.rar` | 40015 | WASM playable |
| 007-2 | `dtsl2` | 大唐双龙 (DaTangShuangLong) | `大唐双龙.rar` | 40043 | WASM playable |
| 008 | `es1_win` | 东方故事（蓝天） — es1_win | `es1_win.rar` | 40009 | WASM playable |
| 008-1 | `esI` | 东方故事 — esI（"屠龙之战"） | `esI.rar` | 40010 | WASM playable |
| 009 | `fengyun434` | 风云Ⅳ — fengyun434 | `fengyun4-3-4.rar` | 40011 | WASM playable |
| 009-1 | `fy2005` | 风云Ⅳ（2005 国内经典版）— fy2005 | `fy2005.rar; upstream https://github.com/seikichin/-mud (commit 8dfe6d5a282cdb02e25d92602dd1f0e14a9afa31, pinned 2026-09-13); repo root is the mudlib` | 40013 | WASM playable |
| 010 | `xiyouji` | 西游记 (A Journey to the West) | `西游记.rar` | 40079 | WASM playable |
| 010-1 | `xyj2000f` | 西游记 2000 — xyj2000f | `fluffos(西游记2000).tar.gz` | 40012 | WASM playable |
| 010-2 | `xiyouji2003` | 西游记[光辉岁月] | `西游记2003.rar` | 40075 | WASM playable |
| 010-3 | `xiyouji450` | 西游记450 | `西游记450.rar` | 40078 | WASM playable |
| 010-4 | `xiyouji2006` | 西游记2006·大唐西游 | `西游记2006之 最终幻想.rar` | 40077 | WASM playable |
| 011 | `fy2` | 风云再起Ⅱ — fy2 | `fy2.rar` | 40014 | WASM playable |
| 011-1 | `fy2qh` | 风云II | `风云II (清华仿写版） (1).ZIP` | 40091 | WASM playable |
| 012 | `mhxy` | 梦幻西游 (mhxy) | `mhxy.rar` | 40016 | WASM playable |
| 012-1 | `mhxyqd` | 梦幻西游（青岛站） | `梦幻西游2002版.rar` | 40050 | WASM playable |
| 013 | `xiakexing2017` | 侠客行 (MUD侠客行2017完整版) | `MUD侠客行2017完整版.zip` | 40017 | WASM playable |
| 014 | `nitan170911` | 仙剑奇侠传 (nitan170911) | `nitan170911.7z` | 40018 | WASM playable |
| 014-1 | `hhsj` | 洪荒世界 | `洪荒世界.rar` | 40106 | WASM playable |
| 014-2 | `xfbhh` | 洪荒世界（修复版） | `修复版洪荒.rar` | 40190 | WASM playable |
| 015 | `nitan6` | 笑傲江湖 (nitan6) | `nitan6.zip` | 40019 | WASM playable |
| 016 | `rzrmud` | 大唐西游 YWX人造人 (rzrmud) | `rzrmud.20130220.tar.gz` | 40020 | WASM playable |
| 017 | `xkx2001` | 侠客行 Ⅰ (The Quest of Oriental Chivalry) | `xkx2001测试用老lib.zip` | 40021 | WASM playable |
| 017-1 | `bmxkx2001` | 侠客行 (The Quest of Oriental Chivalry) — 北美 2001 版 | `北美侠客行2001.rar` | 40039 | WASM playable |
| 018 | `xlqy_new2007` | 新仙侣情缘之飘渺纪元 | `xlqy_new2007.rar` | 40022 | WASM playable |
| 018-1 | `xlqy_early` | 仙侣情缘（早期测试版） | `xlqy-解压看readme.rar` | 40076 | WASM playable |
| 018-2 | `xlqyzdb` | 仙侣情缘·浙大版 | `仙侣情缘浙大版.rar` | 40033 | WASM playable |
| 019 | `xo` | 笑傲江湖（迷你版） | `xo.zip` | 40023 | WASM playable |
| 019-1 | `xo_final` | 笑傲江湖（最终版） | `xo最终版1.2.rar` | 40024 | WASM playable |
| 019-2 | `xajh2` | 笑傲江湖 II | `笑傲江湖II.rar` | 40068 | WASM playable |
| 019-3 | `xajhxo` | 笑傲江湖 XO | `笑傲江湖XO .rar` | 40069 | WASM playable |
| 019-4 | `qhxajh` | 清华笑傲江湖 | `清华笑傲江湖）.tgz` | 40195 | WASM playable |
| 020 | `zzfy` | 郑州风云3 | `zzfy (full).rar` | 40025 | WASM playable |
| 020-1 | `fy3xd` | 风云III修订版 | `风云III修订版  (1).rar` | 40089 | WASM playable |
| 020-2 | `fy3dz` | 风云III典藏版 | `风云III典藏版 (1).rar` | 40090 | WASM playable |
| 021 | `shiji` | 世纪 | `世纪.zip` | 40026 | WASM playable |
| 022 | `dfgs2` | 东方故事二 | `东方故事二 (1).rar` | 40027 | WASM playable |
| 023 | `zhonghua2` | 中华英雄苏州站 | `中华2.rar` | 40028 | WASM playable |
| 024 | `shujian2008` | 书剑天下 2008 | `书剑2008.rar` | 40029 | WASM playable |
| 024-1 | `sjtx2` | 书剑天下（小熊泥苑分站） | `书剑天下.rar` | 40030 | WASM playable |
| 025 | `sjpl2` | 书剑飘零Ⅱ | `书剑飘零II .zip` | 40031 | WASM playable |
| 026 | `xianlvqiyuan` | 仙侣情缘（知秋站 2001版） | `仙侣奇缘新版.rar` | 40032 | WASM playable |
| 027 | `xjcq2000` | 仙剑狂侠2000（仙剑传奇） | `仙剑传奇.rar` | 40034 | WASM playable |
| 028 | `xkxz2` | 侠客新传 (New Legend of the Wandering Swordsman) | `侠客新传(2).rar` | 40035 | WASM playable |
| 029 | `xkyx3b` | 侠客英雄传 III | `侠客英雄传III 可用.zip` | 40036 | WASM playable |
| 030 | `xiakexing100` | 侠客行一百 (Xia Ke Xing - Yi Bai) | `侠客行100.rar` | 40037 | WASM playable |
| 031 | `jqxz2008` | 金庸群侠传（2008 加强版） | `金庸群侠传2008加强版.rar` | 40082 | WASM playable |
| 031-1 | `jqxz2008std` | 金庸群侠传（2008 标准版） | `金庸群侠传2008版.rar` | 40084 | WASM playable |
| 031-2 | `jqxz2008dlx` | 金庸群侠传（2008 超豪华版） | `金庸群侠传2008超豪华版.rar` | 40085 | WASM playable |
| 031-3 | `jqxz2015` | 金庸群侠传（2015版） | `金庸群侠传2015版.rar` | 40086 | WASM playable |
| 031-4 | `xiakexing3` | 金庸群侠传 (原名"侠客行三") | `侠客行III .rar` | 40038 | WASM playable |
| 032 | `xyzxfk` | 夕阳再现-疯狂江湖 | `夕阳再现-疯狂江湖(1).rar` | 40040 | WASM playable |
| 032-1 | `xyzxfy2` | 夕阳再现·风云再起Ⅱ | `夕阳再现-风云再起2.rar` | 40041 | WASM playable |
| 032-2 | `jhfy` | 江湖风云 | `江湖风云 (1).rar` | 40053 | WASM playable |
| 033 | `xyzx3` | 夕阳再现III之炎龙封印 | `夕阳再线III之炎龙封印.rar` | 40042 | WASM playable |
| 033-1 | `ylfyxa3` | 炎龙封印（笑傲江湖·阿飞站） | `炎龙封印-笑傲江湖3阿飞站.rar` | 40062 | WASM playable |
| 033-2 | `longyunmeng` | 龙云梦·炎龙封印（源码版） | `龙云梦-炎龙封印源码版.rar` | 40094 | WASM playable |
| 033-3 | `longyunmeng_binary` | 龙云梦·炎龙封印（二进制版） | `龙云梦-炎龙封印-二进制版.rar` | 40391 | WASM playable |
| 033-4 | `xyzxiiidup` | 夕阳再现III (dup) | `夕阳再现III.rar` | — | not-mudlib |
| 034 | `tianxia` | 天下 Beta | `天下.tar.gz` | 40044 | WASM playable |
| 035 | `tianxiawuxue` | 天下无雪 | `天下无雪.rar` | 40045 | WASM playable |
| 036 | `kxkj` | 狂想空间 | `新狂想空间II.rar` | 40047 | WASM playable |
| 036-1 | `kxkj1` | 狂想空间 | `狂想空间 (1).rar` | 40063 | WASM playable |
| 037 | `yueyingqiyuan` | 月影奇缘 | `月影奇缘.rar` | 40048 | WASM playable |
| 038 | `wmkj` | 未明空间 (Weiming Kongjian / "wmkj") | `未明空间.rar` | 40049 | WASM playable |
| 039 | `moniHuafu` | mnhf | `mnhf.zip` | — | WASM playable |
| 040 | `wuhanzhan` | 大话西游 (A Chinese Odyssey) | `武汉站.rar` | 40052 | WASM playable |
| 041 | `nitan_ceshi` | 泥潭III测试版 / 《終極魔界》 (nitan_ceshi) | `泥潭III测试版.rar` | 40054 | WASM playable |
| 041-1 | `nitan_san` | 泥潭三 / 《終極魔界》 (nitan_san) | `泥潭三.rar` | 40055 | WASM playable |
| 042 | `yxcs` | 浴血重生 | `浴血重生MUD.rar` | 40056 | WASM playable |
| 043 | `haiyang2` | 海洋II 2010 正式无错完整版下载 | `海洋II 2010 正式无错完整版下载 (1).rar` | 40057 | WASM playable |
| 043-1 | `hymud` | 海洋V·星月传奇 | `hymud-main.zip` | 40103 | WASM playable |
| 044 | `huoying` | Naruto | `Naruto.rar` | 40059 | WASM playable |
| 045 | `yanhuangwuhun` | 「武林群侠传」之炎黄武魂Ⅱ | `炎黄武魂_64bit.rar` | 40060 | WASM playable |
| 045-1 | `yhyxs` | 炎黄英雄史（游戏内也称"皇朝再现"） | `炎黄英雄史.rar` | 40061 | WASM playable |
| 046 | `xuanjianlu` | 玄剑录 | `玄剑录.rar` | 40064 | WASM playable |
| 047 | `bixiecanyang` | 碧血残阳 之「豪侠晚歌」 | `碧血残阳之豪侠晚歌.rar` | 40065 | WASM playable |
| 048 | `shenzhou` | 神州 | `神州.rar` | 40066 | WASM playable |
| 049 | `shenmo` | 神魔（西游记之神魔传说） | `神魔20190924版本.rar` | 40067 | WASM playable |
| 050 | `xajhzcjh` | 笑傲江湖之重出江湖 | `笑傲江湖服务端+客户端.rar` | 40070 | WASM playable |
| 051 | `zitengzhan` | 紫藤站 | `紫藤站.rar` | 40071 | WASM playable |
| 052 | `zhongjidiyu` | 终极地狱之轩辕传说 | `终极地狱.rar` | 40072 | WASM playable |
| 053 | `zjdyaryl` | 终极地狱之爱若幽兰 | `终极地狱之爱若幽兰1.166正式版.rar` | 40073 | WASM playable |
| 053-1 | `zjdyzj` | 终极地狱-指间MUD版 | `终极地狱-指间mud版服务端.rar` | 40074 | WASM playable |
| 054 | `xixingzhanji` | 西行战记 | `西行战记.gz` | 40080 | WASM playable |
| 055 | `zsdsj` | 重生的世界 (Revival World) | `重生的世界v1.0.1.rar` | 40081 | WASM playable |
| 056 | `tiexuejianghu` | 铁血江湖 (Tie Xue Jiang Hu) | `铁血江湖.rar` | 40087 | WASM playable |
| 057 | `syxjl` | 随缘洗剑录 | `随缘洗剑录.rar` | 40088 | WASM playable |
| 058 | `mohuanshiji` | 魔幻世纪 (mohuanshiji) | `魔幻世纪.rar` | 40092 | WASM playable |
| 059 | `sjcs` | 三界传说 | `三界传说.rar` | 40097 | WASM playable |
| 060 | `sanjieshenhua` | 三界神话「嘉峪关」 | `三界神话-春节.rar` | 40098 | WASM playable |
| 061 | `zzhj` | 最终幻境 | `最终幻境.zip` | 40099 | WASM playable |
| 062 | `niaoren` | 最新鳥人世界 | `最新鳥人世界.zip` | 40100 | WASM playable |
| 063 | `aoxiangtianji` | 翱翔天际 | `翱翔天际utf8.7z` | 40101 | WASM playable |
| 064 | `yhyxcs` | 银河英雄传说 | `银河英雄传说.zip` | 40104 | WASM playable |
| 065 | `ldtx` | 鹿鼎天下 (in-game: 雄霸天下『西安站』) | `鹿鼎天下.rar` | 40105 | WASM playable |
| 066 | `hc` | 红尘 (in-game: 红尘录) | `红尘.rar` | 40107 | WASM playable |
| 067 | `cctx` | 驰骋天下 | `驰骋天下.rar` | 40161 | WASM playable |
| 068 | `dfgsiiv13b` | 东方故事IIv1.3b | `东方故事IIv1.3b.tar.gz` | 40144 | WASM playable |
| 070 | `dtxywzxzb` | 大唐西游完整修正版 | `大唐西游完整修正版.rar` | 40150 | WASM playable |
| 071 | `ffxymud` | 非凡夕阳MUD | `非凡夕阳MUD.rar` | 40142 | WASM playable |
| 072 | `fys` | 风云三 | `风云三.rar` | 40164 | WASM playable |
| 073 | `fysjmb` | 风云四解密版 | `风云四解密版.rar` | 40165 | WASM playable |
| 074 | `fyzfqyy` | 风云之风起云涌 | `风云之风起云涌.rar` | 40133 | WASM playable |
| 075 | `gjzddmudda` | 国家制度的MUD DA | `国家制度的MUD DA.rar` | 40122 | WASM playable |
| 076 | `hell` | hell | `hell.7z` | 40114 | WASM playable |
| 077 | `hxxtjqb` | 幻想西天加强版 | `幻想西天加强版.rar` | 40177 | WASM playable |
| 079 | `hy2000` | 海洋2000 | `海洋2000.rar` | 40174 | WASM playable |
| 080 | `hy2002` | 海洋2002 | `海洋2002.rar` | 40116 | WASM playable |
| 081 | `hy3` | 火云 | `火云.rar` | 40162 | WASM playable |
| 082 | `hyiishzdscbb` | 海洋II上海站第三次版本 | `海洋II上海站第三次版本.rar` | 40147 | WASM playable |
| 083 | `jh2006` | 江湖2006 | `江湖2006.rar` | 40128 | WASM playable |
| 084 | `jhfy2` | 江湖风云2 | `江湖风云2.rar` | 40137 | WASM playable |
| 085 | `jhfy3` | 江湖风云3 | `江湖风云3.rar` | 40143 | WASM playable |
| 086 | `jyqxc` | 金庸群侠传 | `金庸群侠传 (1).rar` | 40129 | WASM playable |
| 087 | `jyqxc2` | 金庸群侠传 | `金庸群侠传.rar` | 40172 | WASM playable |
| 088 | `jyqxc2013fwq` | 金庸群侠传2013_服务器版 | `金庸群侠传2013_服务器版.rar` | 40108 | WASM playable |
| 089 | `kxkjii2` | 狂想空间II | `狂想空间II.rar` | 40160 | WASM playable |
| 090 | `ldtxii` | 鹿鼎天下II | `鹿鼎天下II.rar` | 40176 | WASM playable |
| 091 | `mnhf` | 模拟华附 | `模拟华附.rar` | 40156 | WASM playable |
| 092 | `nte` | 泥潭二 | `泥潭二.rar` | 40115 | WASM playable |
| 093 | `ntii` | 泥潭II | `泥潭II.rar` | 40151 | WASM playable |
| 094 | `sj` | 世纪 | `世纪.rar` | 40127 | WASM playable |
| 095 | `sje` | 书剑贰 | `书剑贰.rar` | 40146 | WASM playable |
| 096 | `sjecl` | 书剑恩仇录 | `书剑恩仇录.rar` | 40139 | WASM playable |
| 097 | `sjplgfjxb` | 书剑飘零官方教学版 | `书剑飘零官方教学版 .rar` | 40134 | WASM playable |
| 098 | `sjplii` | 书剑飘零II | `书剑飘零II.rar` | 40153 | WASM playable |
| 099 | `sjsh` | 三界神话 | `三界神话（宝鸡站的版本）.rar` | 40141 | WASM playable |
| 100 | `sjshv150` | 三界神话V1.50 | `三界神话V1.50.rar` | 40171 | WASM playable |
| 101 | `sjshv2578bb` | 三界神话v2.578b版 | `三界神话v2.578b版.rar` | 40125 | WASM playable |
| 102 | `sjshwzb` | 三界神话完整版 | `三界神话完整版.rar` | 40113 | WASM playable |
| 103 | `sjshwzjqb` | 三界神话完整加强版 | `三界神话完整加强版.rar` | 40173 | WASM playable |
| 104 | `tybxjh` | 天涯&碧血江湖 | `天涯&碧血江湖.rar` | 40158 | WASM playable |
| 105 | `wlhd` | 武林浩荡 | `武林浩荡.rar` | 40121 | WASM playable |
| 106 | `wqfy` | 无情风云 | `无情风云.rar` | 40124 | WASM playable |
| 107 | `xajdxyj` | 西安交大西游记 | `西安交大西游记.rar` | 40179 | WASM playable |
| 108 | `xajh4gkb` | 笑傲江湖4公开版 | `笑傲江湖4公开版.rar` | 40154 | WASM playable |
| 109 | `xhcii` | 笑红尘Ⅱ | `笑红尘Ⅱ .rar` | 40163 | WASM playable |
| 110 | `xkx100` | 侠客行一百 | `侠客行一百.rar` | 40117 | WASM playable |
| 110-1 | `xkx100utf8` | 侠客行一百 | `git clone https://github.com/fluffos/xkx100 (HEAD 51396a26, 2026-09-12; mudlib root is the repo root; .lpc + §9 formatted on the fluffos-org repo). MudRen/xkx100 is the same tree with a MudCore wrap and was not converted separately` | 40275 | WASM playable |
| 111 | `xkx2000zxb` | 侠客行2000最新版 | `侠客行2000最新版.rar` | 40140 | WASM playable |
| 112 | `xkx2017` | 侠客行2017 | `侠客行2017（MUD）.rar` | 40145 | WASM playable |
| 113 | `xkxc98sj` | 侠客新传98书剑 | `侠客新传98书剑.rar` | 40126 | WASM playable |
| 114 | `xkxyb` | 侠客行一百 | `侠客行一百 (1).rar` | 40152 | WASM playable |
| 115 | `xkyxciii` | 侠客英雄传III | `侠客英雄传III.rar` | 40118 | WASM playable |
| 116 | `xsfyssjb` | 心声风云四升级版 | `心声风云四升级版.rar` | 40149 | WASM playable |
| 117 | `xxcq` | 小雪初晴 | `小雪初晴.rar` | 40135 | WASM playable |
| 118 | `xxcqii` | 小雪初晴II | `小雪初晴II.rar` | 40131 | WASM playable |
| 119 | `xxcqii2` | 小雪初晴II | `小雪初晴II  .zip` | — | WASM playable |
| 120 | `xyj2000` | 西游记2000 | `西游记2000.rar` | 40155 | WASM playable |
| 121 | `xyj20032` | 西游记2003-2 | `西游记2003-2.rar` | 40119 | WASM playable |
| 122 | `xyj2006n` | 西游记2006年 | `西游记2006年.rar` | 40157 | WASM playable |
| 123 | `xyj2006zzzhx` | 西游记2006之最终幻想 | `西游记2006之最终幻想.rar` | 40159 | WASM playable |
| 124 | `xyj451` | 西游记451 | `西游记451.rar` | 40112 | WASM playable |
| 125 | `xysylmhb` | 夕阳三-炎龙美化版 | `夕阳三-炎龙美化版.rar` | 40169 | WASM playable |
| 126 | `xyxyutf8` | 小雨西游utf8 | `小雨西游utf8.zip` | 40168 | WASM playable |
| 127 | `xyzx` | 夕阳再现 | `夕阳再现.rar` | 40180 | WASM playable |
| 128 | `xyzxiiylzymh` | 夕阳再现II-炎龙专用美化客户端 | `夕阳再现II-炎龙专用美化客户端.rar` | 40130 | WASM playable |
| 129 | `xyzxyl201412` | 夕阳再现-炎龙20141231 | `夕阳再现-炎龙20141231.rar` | 40175 | WASM playable |
| 130 | `yhwhpublicfi` | 炎黄武魂public-final-2016-12-08 | `炎黄武魂public-final-2016-12-08.rar` | 40132 | WASM playable |
| 131 | `yxjh` | 浴血江湖 | `浴血江湖.rar` | 40148 | WASM playable |
| 132 | `yxsj` | 逸侠世界 | `逸侠世界.rar` | 40167 | WASM playable |
| 133 | `yxxcii` | 游侠笑传II | `游侠笑传II.rar` | 40136 | WASM playable |
| 134 | `yxzsj` | 逸  俠  之  世  界 | `逸  俠  之  世  界.rar` | 40170 | WASM playable |
| 135 | `yzxiiizylfy` | 阳再线III之炎龙封印 | `阳再线III之炎龙封印.rar` | 40178 | WASM playable |
| 136 | `zjdy2008wzb` | 终极地狱2008完整版 | `终极地狱2008完整版.rar` | 40110 | WASM playable |
| 137 | `zjdywzb` | 终极地狱完整版 | `终极地狱完整版.rar` | 40109 | WASM playable |
| 138 | `zxty` | 再现天涯 | `再现天涯.rar` | 40166 | WASM playable |
| 138-1 | `zxty08nxgbb` | 再现天涯（08年修改版本） | `再现天涯08年修改版本.rar` | 40193 | WASM playable |
| 139 | `zzfy3` | 郑州风云3 | `郑州风云3.rar` | 40120 | WASM playable |
| 141 | `wxddym` | 武学大道 | `武学大道源码.7z` | 40189 | WASM playable |
| 142 | `nt6` | 泥潭6 | `泥潭6.zip` | 40186 | WASM playable |
| 142-1 | `nt6nitan6win` | 泥潭6 (win_nodb版) | `泥潭6nitan6-win_nodb.rar` | 40187 | WASM playable |
| 143 | `yszz` | 妖神之争 | `妖神之争.rar` | 40192 | WASM playable |
| 144 | `njhhdxdes2hx` | es2/侠客行（南京河海大学校内版1.01） | `南京河海大学的es2和xkx《校内_1.01版》.tar.gz` | 40194 | WASM playable |
| 145 | `sgzmudsgz` | 三国志MUD | `145_sgzmudsgz_三国志MUDsgz.tar.gz` | 40196 | WASM playable |
| 146 | `hy` | 海洋（基础版） | `海洋（由千堆雪上传）.rar` | 40182 | WASM playable |
| 146-1 | `hy5` | 海洋5 | `海洋5.7z` | 40183 | WASM playable |
| 147 | `jym` | 金庸梦 | `金庸梦.rar` | 40184 | WASM playable |
| 148 | `nt1` | 泥潭1 | `泥潭1.gz` | 40185 | WASM playable |
| 149 | `wdxtym` | 武动仙途 | `武动仙途源码.rar` | 40188 | WASM playable |
| 150 | `xkm` | 侠客梦 | `侠客梦.rar` | 40191 | WASM playable |
| 151 | `fqyy2` | 风起云涌2 | `风起云涌2修正版.rar` | 40197 | WASM playable |
| 152 | `fy2mg` | 风云II（美国版本） | `风云II(美国版本）.rar` | 40198 | WASM playable |
| 153 | `fy330` | 风云III (3.0) | `风云III(3.0).rar` | 40199 | WASM playable |
| 154 | `xbtxiii` | 雄霸天下III | `雄霸天下III.rar` | 40201 | WASM playable |
| 155 | `xkxlb` | 侠客行（老版/金庸群侠传） | `侠客行老版(金庸群侠传）.rar` | 40202 | WASM playable |
| 156 | `xyj42` | 西游记 4.2 | `西游记4.2.gz` | 40203 | WASM playable |
| 156-1 | `xyj42dup` | 西游记4.2 (dup) | `西游记4.2.rar` | — | not-mudlib |
| 157 | `shujian3` | 书剑3 | `最新独立安卓客户端和书剑源码一键架站.zip` | 40200 | WASM playable |
| 158 | `zjmudhell` | 指尖MUD | `指尖后端.7z` | 40204 | WASM playable |
| 160 | `nightmare3` | Nightmare 3 | `git clone https://github.com/fluffos/nightmare3 (HEAD 3686be7, 2026-09-12; mudlib root is the repo's lib/ directory; .lpc + §9 formatted on the fluffos-org repo)` | 40208 | WASM playable |
| 160-1 | `nightmare4` | Nightmare 4 | `git clone https://github.com/MudRen/nightmare4 (a MudRen bundle of "Nightmare IV"/"Nightmare V" -- the repo's own description: "An influential early lib family. Newly revamped: Unix and Windows driver included together."; only the mudlib root, the repo's lib/ directory, was used -- the bundled fluffos-2.9-ds2.14 driver source tree and win32/driver.exe were ignored, this project uses its own driver build)` | 40234 | WASM playable |
| 161 | `imud` | IMUD@FluffOS.v2019 | `git clone https://github.com/fluffos/imud (commit ba915a20cf02a05be0ec1cfabe32c87dd5e000eb, cloned 2026-08-24; pin advanced 2026-09-12 after .lpc + formatter landed upstream, 2026-10-05 after #2 fixed the compile warnings and #3 added the master's author_file()/domain_file())` | 40209 | WASM playable |
| 162 | `sanguozhi` | 三国志 | `git clone https://github.com/fluffos/sanguozhi (HEAD 80cb871, 2026-09-12; mudlib root is the repo root; .lpc + §9 formatted on the fluffos-org repo)` | 40210 | WASM playable |
| 163 | `nt7` | 王者归来 | `git clone https://github.com/fluffos/nt7 (HEAD 04a1a75e, 2026-09-12; mudlib root is the repo root; .lpc + §9 formatted on the fluffos-org repo)` | 40211 | WASM playable |
| 164 | `lima` | Lima | `gh repo clone limalib/lima (HEAD ffed9c588ee5, 2026-09-03); mudlib root is the repo's lib/ directory. Catalog playable tree was first cloned from archived fluffos/lima dbcef2a (2026-08-24).` | 40212 | WASM playable |
| 165 | `es2` | 东方故事Ⅱ | `git clone https://github.com/mudchina/es2 (commit ae8adf6, cloned 2026-08-25)` | 40214 | WASM playable |
| 166 | `genesis` | Genesis | `git clone https://github.com/genesismud/mudlib (commit 92ce6844, cloned 2026-08-25)` | 40213 | WASM playable |
| 166-1 | `genesis2023` | Genesis (2023) | `git clone https://github.com/zizuph/genesis_mud (commit 14be2a8fb, cloned 2026-12-09)` | 40405 | WASM playable |
| 167 | `realms` | RealmsMUD core-lib | `git clone https://github.com/realms-mud/core-lib (commit bdc812a4b2b417e8c0c527c9e30a1e6224506faa, cloned 2026-08-25; GMCP research/skills/traits messages backported 2026-09-12)` | 40215 | noboot |
| 168 | `finalrealms` | Final Realms | `git clone https://github.com/quixadhal/fr (commit 16308bd, cloned 2026-08-25)` | 40216 | WASM playable |
| 169 | `nitan3` | 泥潭三 / 《終極魔界》 (nitan3) | `git clone https://github.com/mudchina/nitan3 (commit 6f6d92f, cloned 2026-08-25)` | 40217 | WASM playable |
| 170 | `mhxy2002` | 梦幻西游2002版 | `git clone https://github.com/mudchina/mhxy2002 (commit 3be0856, cloned 2026-08-25)` | — | pending |
| 171 | `fy4` | 风云Ⅳ | `git clone https://github.com/mudchina/fy4 (commit b79d809, cloned 2026-08-25)` | — | pending |
| 172 | `jy` | 金庸群侠传 | `git clone https://github.com/mudchina/jy (commit bc60c5c, cloned 2026-08-25)` | — | pending |
| 173 | `tmi2` | TMI-2 | `lpmuds.net/files/tmi2_fluffos_v3.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40220 | WASM playable |
| 174 | `foundation2` | Foundation II | `lpmuds.net/files/foundation/foundation2_fluffos_v1.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40221 | WASM playable |
| 174-1 | `foundation1` | Foundation I | `mudbytes.net File Repository, file #1043, recovered via Wayback Machine snapshot 20190802021701 (original download endpoint down)` | 40248 | WASM playable |
| 175 | `skylib` | Skylib | `lpmuds.net/files/skylib_fluffos_v3.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40222 | WASM playable |
| 176 | `merentha` | Merentha | `lpmuds.net/files/merentha_fluffos_v2.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40223 | WASM playable |
| 177 | `lpuni` | LPUniversity | `lpmuds.net/files/lpuni_fluffos_v1.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40224 | WASM playable |
| 179 | `lil` | Lil | `lpmuds.net/files/lil_0.3.zip, recovered via Wayback Machine 2026-08-25 (original site down)` | 40226 | WASM playable |
| 180 | `swmud` | Star Wars Mud | `git clone https://github.com/coupdeforce/swmud (commit cf33a51, cloned 2026-08-26)` | 40227 | WASM playable |
| 183 | `hylib` | 海洋II MUD | `git clone https://github.com/MudRen/HYLib (commit dd7832c, cloned 2026-08-26)` | — | pending |
| 184 | `dtxy` | 大唐西游 | `git clone https://github.com/MudRen/dtxy (commit 6d3c609, cloned 2026-08-26)` | — | pending |
| 185 | `dshakkard` | ds-hakkard | `git clone https://github.com/hakkard-dev-team/ds-hakkard (commit 06cb87d3cf026ec393cb40969ab14e2426df7f7b, cloned 2026-08-26)` | 40230 | WASM playable |
| 186 | `wllz3` | 武林列传Ⅲ | `wllz.rar` | 40322 | WASM playable |
| 187 | `tmi3` | TMI-3 | `tmi3-a01a.tar.gz (https://sourceforge.net/projects/tmi-3/)` | 40392 | WASM playable |
| 188 | `yhlib` | 炎黄2003 | `git clone https://github.com/MudRen/YHLib` | 40393 | WASM playable |
| 189 | `cistoms` | CISTOMS | `archives/cistoms-cvs.zip (SourceForge CVS snapshot)` | 40394 | WASM playable |
| 190 | `fadingsummer` | Lore of the Fading Summer | `archives/fadingsummer-0.2.tgz (SourceForge fadingsummer 0.2)` | 40395 | WASM playable |
| 191 | `mofn` | Middle of Nowhere | `archives/mofn-cvs.zip (SourceForge CVS snapshot)` | 40396 | noboot |
| 192 | `heaven7` | Heaven7 | `mudbytes_mar302010.zip / 10000/heaven7_2v07.tar.gz (Heaven7 v2.07)` | 40397 | WASM playable |
| 193 | `nanny` | NannyMUD | `nannylib.tgz (1996-03-29 Lysator FTP snapshot)` | 40398 | WASM playable |
| 194 | `tamedhon` | Tamedhon | `td-mudlib.zip (Codeberg Tamedhon open-source mudlib, GPLv3)` | 40399 | WASM playable |
| 195 | `swlpc` | Shattered World (SWLPC 0.9.1) | `mlib-0.9.1.tar.bz2 (Shattered World Core Mudlib 0.9.1, GPLv2)` | 40400 | WASM playable |
| 196 | `osb` | One Step Beyond | `osb-lib-030218.tar.gz (One Step Beyond 2003-02-18 mudlib snapshot)` | 40401 | WASM playable |
| 197 | `unitopia` | UNItopia | `unitopia-mudlib.tar.gz (UNItopia MUDlib public release, Universität Stuttgart)` | 40402 | WASM playable |
| 198 | `silberland` | SilberLand | `silberland-mudlib (https://codeberg.org/lycis/silberland-mudlib, commit 3a80c370)` | 40403 | WASM playable |
| 199 | `wxlm` | 武侠黎明 | `wxlm (https://github.com/lude2001/wxlm)` | 40404 | WASM playable |
| 200 | `newmoon` | New Moon (1994) | `nm4dos.zip (community donation via issue #34, May 1994 MS-DOS New Moon mudlib)` | 40406 | WASM playable |
| 901 | `discworld` | Discworld MUD lib (v3) | `dw_fluffos_v3.zip` | 40206 | WASM playable |
| 901-1 | `dw_fluffos_v1` | Discworld MUD lib (v1) | `dw_fluffos_v1.tar.gz` | 40271 | WASM playable |
| 901-2 | `dw_fluffos_v2` | Discworld MUD lib (v2) | `dw_fluffos_v2.zip` | 40272 | WASM playable |
| 902 | `tomud_vc` | TOMud VC++ 客户端源码 | `TOMud_VC源代码.rar` | — | not-mudlib |
| 903 | `sanguowaizhuan` | 三国歪传 (Diku/Merc) | `三国歪传.rar` | — | not-mudlib |
| 903-1 | `sgwcxz` | 三国歪传 (下载版) | `三国歪传下载.rar` | — | not-mudlib |
| 904 | `atlantis` | 消失的亞特蘭提斯MUD破解版 | `消失的亞特蘭提斯MUD破解版 (2).zip` | — | not-mudlib |
| 905 | `chongchujianghu` | 重出江湖 (C++ engine) | `重出江湖.rar` | — | not-mudlib |
| 905-1 | `chongchujianghu_win` | 重出江湖 WIN完全版 | `重出江湖WIN完全版.rar` | — | not-mudlib |
| 905-2 | `chongchujianghu_linux_src` | 重出江湖 Linux 源码 v2.71 | `重出江湖完整源码linunx_2.71原版.rar` | — | not-mudlib |
| 905-3 | `zcjh` | 重出江湖 | `重出江湖.rar` | — | not-mudlib |
| 905-4 | `zcjh271yb` | 重出江湖 2.71原版 | `重出江湖_2.71原版.rar` | — | not-mudlib |
| 906 | `mofaleidemuba` | 魔法类的泥巴 (EmberMUD) | `魔法类的泥巴.rar` | — | not-mudlib |
| 907 | `tianlongbabu` | 天龙八部 | `天龙八部.tgz` | 40269 | WASM playable |
| 908 | `xianwukungfu` | 仙武kungfu (content module, not a mudlib) | `仙武kungfu.rar` | — | not-mudlib |
| 909 | `fsxy13` | 浮世侠影1.3 | `浮世侠影1.3.rar` | — | not-mudlib |
| 910 | `glhj` | 攻略合集 | `攻略合集.rar` | — | not-mudlib |
| 911 | `jyqs` | 金庸全索 | `金庸全索.rar` | — | not-mudlib |
| 912 | `kxkjii` | 狂想空間II (WWW版, PHP) | `狂想空間Ⅱ(www版).tgz` | — | not-mudlib |
| 913 | `lordstar40` | LordStar 4.0 | `LordStar4.0.7z` | — | not-mudlib |
| 914 | `mhjh10203` | 梦回江湖 1.02.03 | `梦回江湖1.02.03.rar` | — | not-mudlib |
| 915 | `sgqycoljc` | 三国群英传OL私服架设教程 | `三国群英传OL教程.rar` | — | not-mudlib |
| 916 | `szkf` | 神州开发 | `神州开发.rar` | — | not-mudlib |
| 917 | `wintin` | WinTin++ | `WinTin++.7z` | — | not-mudlib |
| 918 | `wlfymudsqyx` | 网路风云MUD社区游戏 | `网路风云MUD社区游戏.rar` | — | not-mudlib |
| 919 | `xjmhmudyx` | 星际迷航MUD游戏 | `星际迷航MUD游戏.rar` | — | not-mudlib |
| 920 | `xky2` | 侠客游2 | `侠客游2.rar` | — | not-mudlib |
| 921 | `xyj` | 西游记(三国群英传2mod) | `西游记(三国群英传2mod).rar` | — | not-mudlib |
| 922 | `xyjjqzl` | 西游记机器资料 | `西游记机器资料.rar` | — | not-mudlib |
| 923 | `yhwhckdm` | 炎黄武魂参考代码 | `炎黄武魂参考代码（d,kungfu,clone）.rar` | 40270 | WASM playable |
| 924 | `yy` | 异域 | `异域.rar` | — | not-mudlib |
| 925 | `zjhd` | 指尖后端 | `指尖后端.7z` | — | not-mudlib |
| 926 | `zjwygjb` | 指尖网页改进版 | `指尖网页改进版（需要v2019驱动）.rar` | — | not-mudlib |
| 927 | `zxmudkhd` | 最新mud客户端 | `最新mud客户端.rar` | — | not-mudlib |
| 928 | `duobao` | duobao | `duobao.7z` | — | password-protected |
| 929 | `nitanpw` | nitan (加密版) | `nitan.7z` | — | password-protected |
| 930 | `sunshadow` | Sundering Shadows | `git clone https://github.com/MudRen/SunderingShadows (fork of SuS-Tsera/SunderingShadows, commit 0fb3102f9058f7d756be6c81f88a6bee04a5c8ff, cloned 2026-08-26)` | 40232 | WASM playable |
| 931 | `zhyx` | 中华英雄 | `git clone https://github.com/MudRen/zhyx (commit 762908319b23b4ae910718daf524f91c70bf5817, cloned 2026-08-26)` | 40233 | WASM playable |
| 932 | `swzf` | 谁与争锋 | `谁与争锋.7z` | — | password-protected |
| 933 | `naruto` | 獵火影忍者人 | `git clone https://github.com/MudRen/mudos-game-naruto (commit 000f286645e810e1cd786130c52d7b9c1747cae8, cloned 2026-08-26)` | 40235 | WASM playable |
| 934 | `revive` | 终极地狱-轩辕传说 | `git clone https://github.com/MudRen/revive (commit 240ea5c4c7cd8cf2d854781648a16398e6df3b16, cloned 2026-08-26)` | 40236 | WASM playable |
| 935 | `residuum` | Nightmare Residuum | `git clone https://github.com/michaelprograms/nightmare-residuum (commit abb51fa5c1b79a71f64a72d7bb50ed749a23082c, cloned 2026-08-26; lib/ tests+harvestable backported 2026-09-12); only the repo's lib/ directory was used as the mudlib root -- the bundled fluffos git submodule (driver/, tracking fluffos/fluffos), the native/ Rust noise-generation addon, and tools/planet-render were ignored, this project uses its own driver build` | 40237 | WASM playable |
| 936 | `revivalworld` | 重生的世界 | `git clone https://github.com/MudRen/RevivalWorld (commit 71dcacb26b9db4a0813543761e2c610a2d4c04df, cloned 2026-08-26)` | 40238 | WASM playable |
| 937 | `es1` | 东方故事(蓝天) | `git clone https://github.com/MudRen/es (commit 4c2177e513c9f2e57fbcca3a9239e6a5096a6b7d, cloned 2026-08-26)` | 40239 | WASM playable |
| 938 | `dreamofseven` | 夢幻七域 | `git clone https://github.com/MudRen/mudos-game-ds (commit 07ea84ebdff5ee49cb482a520bdf1aaeda886cd0, cloned 2026-08-26)` | 40240 | WASM playable |
| 939 | `ninetears` | Ninetears | `git clone https://github.com/unleashed/ninetears (commit 4edd22c75e3fa99be4b5820300491c6b62e06085, cloned 2026-08-26)` | 40241 | WASM playable |
| 940 | `immaster` | 菜鸟飞天传 | `git clone https://github.com/flyinrookie/immaster (commit 43382dc, cloned 2026-08-26), plus its pinned git submodule dependency git clone https://github.com/oiuv/mudcore.git checked out at commit 88d5d3a (the exact commit immaster's own .gitmodules/tree records) -- immaster is a thin content/game layer built on top of the mudcore engine and cannot compile or boot without it` | 40242 | WASM playable |
| 941 | `lpmud141` | LPmud 1.4.1-A | `mudmagic.com/codes/dl/2154/lpmud-1.4.1-A-r10.tar.gz, recovered via Wayback Machine 2026-08-26 (original site down; two working snapshots found, 2006-11-07 and 2006-12-09, identical digest)` | 40243 | WASM playable |
| 941-1 | `lpmud245` | LPmud 2.4.5 | `ftp.lysator.liu.se/pub/lpmud/mudlibs/other/2.4.5.tar.gz (still live, recovered directly 2026-08-31)` | 40262 | WASM playable |
| 942 | `arkadia` | Arkadia | `git clone https://github.com/84rn/lpmud (commit 4be73fa8167a17c246c6bf22a4f528a4b45edd40, cloned 2026-08-26)` | 40244 | WASM playable |
| 943 | `openlib` | OpenLib | `git clone https://github.com/tmcintos/OpenLib (commit 044c60a5266e40f9b469503cf73fa06534d67df7, cloned 2026-08-27); only the repo's mudlib/ directory was used as the mudlib root -- LICENSE and README.md at the repo top level were ignored, this project uses its own driver build` | 40245 | WASM playable |
| 944 | `shadowgate` | ShadowGate | `git clone https://github.com/openshadowgate/shadowgate (cloned 2026-08-28)` | 40246 | WASM playable |
| 945 | `questmud` | QuestMud | `git clone https://github.com/vlehtola/questmud (cloned 2026-08-28)` | 40247 | WASM playable |
| 947 | `havenmud` | Haven | `git clone https://github.com/brainface/havenmud (single-commit snapshot, cloned 2026-08-28)` | 40249 | WASM playable |
| 948 | `sluggymud` | SluggyMUD | `git clone https://github.com/Sluggy/SluggyMUD (commit bad0123cd9dc32e0576e6a9c992c003702a64449, cloned 2026-08-28)` | 40250 | WASM playable |
| 949 | `wilderness` | Wilderness | `https://www.cs.hmc.edu/~jhsu/wilderness/wlib051100.tar.gz (dated May 2000, "compatible with MudOS driver v22.2a21")` | 40251 | WASM playable |
| 950 | `majik3` | Majik 3 | `git clone https://github.com/tleino/majik3 (commit 3e8b11711b91ea9c8249f738d1038703c8452019, cloned 2026-08-28); mudlib root is the repo's lib/ directory -- COPYING, README.1st, bin/, and webclient/ at the repo top level were not part of the mudlib and were not converted` | 40252 | WASM playable |
| 951 | `majik4` | Majik 4 | `git clone https://github.com/tleino/majik4 (commit b24efafe0b53c5b3433f421751e29442cee1262b, cloned 2026-08-28); mudlib root is the repo's lib/ directory -- bin/, COPYING, doc/, README.1st, TODO, and template/ at the repo top level were not part of the mudlib and were not converted` | 40253 | WASM playable |
| 952 | `pd` | Primal Darkness-II | `gh repo clone ehershey/pd (cloned 2026-08-28); mudlib root at libraries/beta-ii/, FMud (Flash client) and bin/ (driver binaries/scripts) excluded` | 40254 | WASM playable |
| 953 | `rifts2` | RiftsMUD2 | `git clone https://github.com/tsathoqqua/RiftsMUD2 (cloned 2026-08-28); mudlib root is the repo's mudlib/ directory -- build/, docker-compose.yml, Dockerfile, local_options/local_options.h, and mud.sh at the repo top level were not part of the mudlib and were not converted` | 40255 | WASM playable |
| 954 | `oxidus` | Oxidus | `gh repo clone gesslar/oxidus-mudlib (submodule-patch; auto_rebase enabled)` | 40256 | WASM playable |
| 955 | `riftsds` | Rifts DS | `git clone https://github.com/grav1tyzero/rifts-ds (cloned 2026-08-30); mudlib root is the repo's lib/ directory -- bin/, extra/, fluffos-2.23-ds03/ (bundled driver source), win32/, and top-level docs/license/batch files were not part of the mudlib and were not converted` | 40257 | WASM playable |
| 956 | `darkelib` | DarkeLIB | `gh repo clone thraeq/DarkeLIB (cloned 2026-08-30); mudlib root is the repo's mudlib/ directory -- Dockerfile, docker-compose.yml, local_options.fluffos, local_options.v22.2b14, mud.sh, and README.md at the repo top level were not part of the mudlib and were not converted` | 40258 | WASM playable |
| 957 | `spacemud` | Spacemud | `gh repo clone limalib/spacemud (HEAD f4428ee, cloned 2026-08-30); mudlib root is the repo's lib/ directory -- adm/, bin/, resources/, CODE_OF_CONDUCT.md, LICENSE, README.md, and SECURITY.md at the repo top level were not part of the mudlib and were not converted` | 40259 | WASM playable |
| 958 | `holymission` | Holy Mission | `github.com/speedbunny/holymission-mud, cloned 2026-08-31` | 40260 | WASM playable |
| 959 | `basis` | Basis | `ftp.lysator.liu.se/pub/lpmud/mudlibs/MudOS/basis-20.tar.gz (still live, recovered directly 2026-08-31)` | 40261 | WASM playable |
| 961 | `lplib8` | LPlib8 | `ibiblio.org/pub/Linux/games/muds/lplib8.tar.z (still live, recovered directly 2026-08-31)` | 40263 | WASM playable |
| 962 | `amylaarmini` | MiniMud | `ftp.lysator.liu.se/pub/lpmud/mudlibs/Amylaar/minilib (still live, recovered directly 2026-08-31)` | 40264 | WASM playable |
| 963 | `brassring` | The Brass Ring | `gh repo clone LashMUD/TheBrassRing (cloned 2026-08-31)` | 40265 | WASM playable |
| 964 | `dock9` | Dock 9 | `github.com/dyher/dock9 (git clone https://github.com/dyher/dock9)` | 40266 | WASM playable |
| 965 | `mundoscuro` | Mundo Oscuro | `git clone https://github.com/gllort/mud (commit e2511b4fc189cfcdeeac44242d0700b5382c4680, cloned 2026-09-04); mudlib root is the repo's lib/ directory -- driver/ and lib.20040222.tar.gz were not part of the mudlib and were not converted` | 40390 | WASM limited |
| 966 | `pkuxkx` | 北大侠客行 | `git clone https://github.com/ly19811105/pkuxkx-utf8 (commit 0eaf237c9970795a51aa4cc04b5b762003300cbd, cloned 2026-09-05); repo root is the mudlib -- already UTF-8 upstream` | 40274 | WASM playable |
| 967 | `formosasaga` | 源流福爾摩沙 | `git clone https://github.com/wade-fs/FormosaSaga (commit a700cf5de8266868d574eb374e0b11da0b5877f5, cloned 2026-09-05); mudlib root is the repo's mudlib/ directory -- the Go MudOS-v22 driver was not converted` | 40276 | WASM playable |
| 968 | `nirvlp312` | Nirvana | `git clone https://github.com/rumplemintz/Nirvlp312mudlib (commit 616cad7472279cc97c9693f893940f5336916ff8, cloned 2026-09-05); repo root is the mudlib` | 40277 | WASM playable |
| 969 | `acme` | Acme | `git clone https://github.com/acmemud/acme-mudlib (commit 8bfa42587d1cb4a7606b73cdce760673582a924d) plus sibling repos acmemud/acme-platform (d210b03), acmemud/acme-flavor-basic (af56a1b), acmemud/acme-flavor-rpg (c2b2160); assembled 2026-09-05; repo root is the mudlib` | 40278 | WASM playable |
| 970 | `xxsj` | 修仙世界 | `git clone https://github.com/Nuiio/fluffos-xiuxian-mud (commit d46eef2c8a5ef90d0b07216e59d6e3a52703d15e, cloned 2026-09-05); mudlib root is mymud/ — bundled fluffos/ driver was not converted` | 40279 | WASM playable |
| 971 | `scratch` | Scratch | `git clone https://github.com/rmanis/scratch (commit 4ac1a4ed898d217a9bb02508709694bd51ecbc76, cloned 2026-09-05); repo root is the mudlib` | 40280 | WASM playable |
| 972 | `paomud` | PaoMUD | `git clone https://github.com/dzpao/pao-mud (commit f855715a97caa5171f3e7cf5696f5f68ae1a9f94, cloned 2026-09-05); repo root is the mudlib` | 40281 | WASM playable |
| 973 | `sagenwelt` | Sagenwelt | `git clone https://github.com/Shea690901/Sagenwelt-Lib (feature/player commit 77266da70c4103890effa3f20c0cadabbed388c3, cloned 2026-09-05); mudlib root is src/` | 40282 | WASM playable |
| 974 | `morgengrauen` | MorgenGrauen | `git clone https://github.com/MorgenGrauen/mg-mudlib (commit a178b88a9cac64480a9475f72a96cd4c183e64c7, cloned 2026-09-05); repo root is the mudlib` | 40283 | WASM playable |
| 975 | `ageofelements` | Age of Elements | `git clone https://github.com/age-of-elements/age-of-elements (commit 4e5cae45d0804f23a1cecbef577b5bcdee5a53cf, cloned 2026-09-05); repo root is the mudlib` | 40284 | WASM playable |
| 976 | `aoh` | Age of Heroes | `git clone https://github.com/seikichin/aoh (commit 6ab8f3679d560a3726ae98b671d7ded7be6fb75d, cloned 2026-09-05); repo root is the mudlib` | 40285 | WASM playable |
| 977 | `sticklib` | StickLib | `git clone https://github.com/StickMUD/StickLib (commit a0750273104c49d7d506d92f232b221b64577853, cloned 2026-09-05); repo root is the mudlib` | 40286 | WASM playable |
| 978 | `simud` | SIMud | `git clone https://github.com/shentino/simud (commit 644b7d4f56bf8d4695442b8efcfd56e0a561fe21, cloned 2026-09-05); mudlib root is mud/` | 40287 | WASM playable |
| 979 | `demonangel` | 恶魔天使 | `git clone https://github.com/MudRen/DemonAngel (commit 9487693, cloned 2026-08-26)` | 40218 | WASM playable |
| 980 | `mortremains` | Mortal Remains | `git clone https://github.com/clockworksoul/MortalRemains (commit 3e9c6a98f9f78629d6e693570f698a043be634d2, cloned 2026-08-26)` | 40231 | WASM playable |
| 981 | `dtxyzjb` | 大唐西游指间版 | `大唐西游指间版.rar` | 40267 | WASM playable |
| 982 | `wlqxcmudlib` | 武林群侠传 MUDLIB | `武林群侠传MUDLIB.7z` | 40268 | WASM playable |
| 983 | `xyzxwww0707` | 夕阳再现 WWW安装客户端 (20100707) | `夕阳再现WWW安装客户端Setup20100707.rar` | — | not-mudlib |
| 984 | `xyzxwww0718` | 夕阳再现 WWW安装客户端 (20100718) | `夕阳再现WWW安装客户端Setup20100718.rar` | — | not-mudlib |
| 985 | `zjmudv13` | 指间MUD V1.3 | `指间MUDV1.3.rar` | — | not-mudlib |
| 986 | `ptjnbxq` | 普通技能编写器 | `普通技能编写器.rar` | — | not-mudlib |
| 987 | `xlwebmud` | 西陆WEBMUD 仗剑江湖 | `西陆WEBMUD仗剑江湖.rar` | — | not-mudlib |
| 988 | `njhhdxfhzxth` | es2/xkx（南京河海大学，含纵横天下） | `南京河海大学的es2和xkx《包含纵横天下》.gz` | — | not-mudlib |
| 989 | `zjmudouter` | zjmud (outer container) | `zjmud.7z` | — | not-mudlib |
<!-- END NUMBERING TABLE -->

## Repository layout

```
archives/                 original archive files, NNN[-M]_<slug>_<original-name> (gitignored;
                          index in scripts/archives_manifest.tsv)
libs/<slug>/raw/          pristine extraction, original encoding/extensions (gitignored,
                          regenerable via scripts/extract.sh)
libs/<slug>/work/         the playable mudlib: UTF-8, .lpc extensions, fixes applied
libs/<slug>/config.fluffos  FluffOS runtime config (port, paths) for this lib
libs/<slug>/README.md     player-facing intro: what the game is, how to log in, quirks
libs/<slug>/NOTES.md      restoration record: layout, every fix applied, known issues
scripts/                  extraction/conversion/test/site tooling:
  extract.sh              archive -> raw/ (zip/rar/7z/tar, SFX exes, odd tars)
  convert_lib.sh          GB18030->UTF-8 + .c->.lpc rename + reference fixups
  lpcc_check.sh           batch-compile every file in a lib against the real master
  mudclient.py            scriptable telnet smoke-test client
  wasm_client.js          same interface, drives an in-process WASM driver
  wasm_boot_check.js      boot-check a packed site bundle under node
  pack_lib_zip.sh / write_play_page.sh / build_site.sh / gen_site_index.py   GitHub Pages build
lib_numbering.json        number <-> slug <-> original archive mapping (machine-readable)
AGENTS.md                 the contributor/agent handbook: pipeline, fix catalog, WASM triage
TOOLKIT.md                how to run the repair toolkit on your own mudlib (toolkit_import.sh, toolkit_fix.sh)
docs/kb/                  the knowledge base: every bug class with symptom, cause, fix, detection
```

## Provenance and licensing

These are **historical community archives**, collected from Chinese MUD
enthusiast sites and forum dumps circulated over roughly two decades. Most
carry no formal license; they were written by volunteer wizard teams
(often building on the ES2/东方故事 or TMI-2 base mudlibs) and shared
informally in that community's tradition. One lib
(`055`/`zsdsj`, 重生的世界) is explicitly GPLv2. This repo
preserves them as cultural artifacts and makes them runnable again; it
does not claim ownership. Original author credits inside the files are
retained untouched. If you are an original author and want a lib
attributed differently or removed, please open an issue.

What this project changed in each lib is intentionally minimal and fully
documented per-lib in `NOTES.md`: encoding conversion, driver-API
compatibility fixes, repairs of pre-existing corruption, and the
local-play conveniences described above. Game content was never invented
— genuinely missing zones/files are documented as gaps, not fabricated.

## Contributing / continuing the restoration

Read **`AGENTS.md`** first. It is the accumulated handbook of this
project: the per-lib conversion pipeline, a catalog of more than 200
driver-compatibility bug classes in `docs/kb/` (with symptoms, root causes, and code
fixes), the WASM triage playbook, and the testing methodology (including
the hard-won rule: a lib is not "working" until a real Chinese name has
registered *and* a post-login `look` has produced output). The current
mission is getting every lib **fully playable under WASM**, which is the
main distribution channel.
