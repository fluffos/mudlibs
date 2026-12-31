#!/usr/bin/env python3
"""Fail the Pages build if the assembled site is missing URLs we claim
to publish.

History (2026-09-13): selective `cp` lists in build_site.sh silently
dropped artifacts that gen_site_index.py already wrote and that the
sitemap / lang-switch / landing pages linked to — first every
`/<slug>/llms.txt`, then the Chinese canonical `/zh/`. A hand-maintained
copy list will rot again the next time the generator grows an output;
this script is the backstop.

Checks (all must pass):
  1. Every file under index-staging/ exists at the same relative path in
     the assembled site/ (staging never holds play.html / .zip, so those
     site-only files are left alone).
  2. Every packable slug has play.html (written by write_play_page.sh,
     not by the generator).
  3. Every <loc> in sitemap.xml resolves to a real file under site/.
  4. The root and /zh/ lang-switch targets exist.
  5. Brand assets (favicon / og-image / icons) exist.
  6. Homepage JSON-LD is the lean CollectionPage form (no giant ItemList).
  7. Homepage HTML prerenders catalog cards (Astro SSR — crawler-visible).
  8. Sitemap entries carry <lastmod> when any lastmod is present.

Usage: verify_site_publish.py <index-staging-dir> <site-dir>
Exit 0 on success; 1 with a missing-path report on failure.
"""

from __future__ import annotations

import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from urllib.parse import urlparse

SITE_ORIGIN = "https://mudlibs.fluffos.info"
INDEXNOW_KEY = "7e4c9a1b5f2d8e0a3c6b9d1e4f7a2c8e"
_CJK_RE = re.compile(r"[\u4e00-\u9fff]")


def check_cjk_title_and_desc(missing: list[str], label: str, text: str) -> None:
    """Verify that a CJK mudlib page preserves Chinese characters in title and meta description."""
    m_title = re.search(r"<title>(.*?)</title>", text, re.S | re.I)
    if not m_title or not _CJK_RE.search(m_title.group(1)):
        missing.append(f"{label} <title> dropped CJK game name")
    m_desc = re.search(
        r'<meta[^>]+name=["\']description["\'][^>]+content=["\']([^"\']*)["\']',
        text,
        re.S | re.I,
    )
    if not m_desc or not _CJK_RE.search(m_desc.group(1)):
        missing.append(f"{label} meta description dropped CJK game name")


def is_redirect_stub(p: Path) -> bool:
    """Return True when HTML file is a lightweight meta-refresh redirect stub."""
    if not p.is_file():
        return False
    return 'http-equiv="refresh"' in p.read_text(encoding="utf-8", errors="replace")


def check_redirect_stub(
    missing: list[str], label: str, p: Path, site: Path, *, expected_target: str | None = None
) -> None:
    """Validate that a redirect stub carries a canonical link and resolves inside site/."""
    text = p.read_text(encoding="utf-8", errors="replace")
    m_canon = re.search(r'<link\s+rel="canonical"\s+href="([^"]+)"', text, re.I)
    m_ref = re.search(r'<meta\s+http-equiv="refresh"\s+content="0;\s*url=([^"]+)"', text, re.I)
    if not m_canon or not m_ref:
        missing.append(f"{label} redirect stub missing canonical or meta refresh")
        return
    target = m_ref.group(1).strip()
    if expected_target and target != expected_target:
        missing.append(f"{label} redirect target={target!r} (expected {expected_target!r})")
    rel = target.lstrip("/")
    if rel.endswith("/"):
        rel += "index.html"
    if not site_path_exists(site, rel):
        missing.append(f"{label} redirect target missing in site/: {target}")


def main() -> int:
    if len(sys.argv) != 3:
        print(
            f"usage: {sys.argv[0]} <index-staging-dir> <site-dir>",
            file=sys.stderr,
        )
        return 2
    staging = Path(sys.argv[1]).resolve()
    site = Path(sys.argv[2]).resolve()
    if not staging.is_dir() or not site.is_dir():
        print(
            f"error: staging and site must be directories "
            f"(got {staging!s}, {site!s})",
            file=sys.stderr,
        )
        return 2

    missing: list[str] = []

    # --- 1. staging mirror -------------------------------------------------
    for src in staging.rglob("*"):
        if not src.is_file():
            continue
        rel = src.relative_to(staging)
        dst = site / rel
        if not dst.is_file():
            missing.append(f"staging→site missing: {rel.as_posix()}")

    # --- 2. play.html + <slug>.html + info.html redirects ------------------
    for index in staging.glob("*/index.html"):
        slug = index.parent.name
        # skip language alias and curated collection dirs
        if slug in ("zh", "zh-Hant", "en", "cn", "assets", "english", "wuxia"):
            continue
        if is_redirect_stub(index):
            check_redirect_stub(missing, f"{slug}/index.html", site / slug / "index.html", site)
            continue
        play = site / slug / "play.html"
        if not play.is_file():
            missing.append(f"play page missing: {slug}/play.html")
        alias = site / f"{slug}.html"
        if not alias.is_file():
            missing.append(f"SEO alias missing: {slug}.html")
        info_stub = site / slug / "info.html"
        if not info_stub.is_file() or not is_redirect_stub(info_stub):
            missing.append(f"{slug}/info.html missing or not a redirect stub")
        else:
            check_redirect_stub(
                missing, f"{slug}/info.html", info_stub, site, expected_target=f"/{slug}/"
            )

    xyzx_redir = site / "xiyangzaixian3" / "index.html"
    if not xyzx_redir.is_file() or not is_redirect_stub(xyzx_redir):
        missing.append("renamed slug redirect missing: xiyangzaixian3/index.html")
    else:
        check_redirect_stub(
            missing, "xiyangzaixian3/index.html", xyzx_redir, site, expected_target="/xyzx3/"
        )

    # --- 3. sitemap locs ---------------------------------------------------
    sitemap = site / "sitemap.xml"
    if not sitemap.is_file():
        missing.append("sitemap.xml missing from site/")
    else:
        try:
            root = ET.fromstring(sitemap.read_text(encoding="utf-8"))
        except ET.ParseError as e:
            missing.append(f"sitemap.xml parse error: {e}")
            root = None
        if root is not None:
            # ElementTree keeps the namespace URI in the tag when present.
            locs = [
                el.text.strip()
                for el in root.iter()
                if el.tag.endswith("loc") and el.text and el.text.strip()
            ]
            for loc in locs:
                if loc.endswith("/play.html"):
                    missing.append(f"sitemap should omit thin terminal play page: {loc}")
                    continue
                path = sitemap_loc_to_path(loc)
                if path is None:
                    missing.append(f"sitemap loc outside site origin: {loc}")
                    continue
                if not site_path_exists(site, path):
                    missing.append(f"sitemap 404: {loc}  (expected {path})")

    # --- 4. lang-switch targets + brand/catalog assets ---------------------
    for required in (
        "index.html",
        "zh/index.html",
        "zh-Hant/index.html",
        "en/index.html",
        "cn/index.html",
        "english/index.html",
        "wuxia/index.html",
        "llms.txt",
        "games.json",
        "robots.txt",
        f"{INDEXNOW_KEY}.txt",
        "assets/pico.min.css",
        "favicon.ico",
        "og-image.png",
        "assets/icon.svg",
        "assets/apple-touch-icon.png",
    ):
        if not (site / required).is_file():
            missing.append(f"required publish path missing: {required}")

    key_file = site / f"{INDEXNOW_KEY}.txt"
    if key_file.is_file() and key_file.read_text(encoding="utf-8") != INDEXNOW_KEY:
        missing.append(f"{INDEXNOW_KEY}.txt content mismatch")

    # --- 5. lean homepage JSON-LD + prerendered cards (Astro SSR) ----------
    index_html = site / "index.html"
    if index_html.is_file():
        text = index_html.read_text(encoding="utf-8", errors="replace")
        if '"@type":"ItemList"' in text or '"@type": "ItemList"' in text:
            missing.append(
                "index.html still embeds ItemList JSON-LD "
                "(expected lean CollectionPage only)"
            )
        if "CollectionPage" not in text:
            missing.append("index.html missing CollectionPage JSON-LD")
        if "FAQPage" not in text or 'class="faq"' not in text:
            missing.append("index.html missing FAQPage JSON-LD or visible FAQ section")
        if 'property="og:image"' not in text and "property='og:image'" not in text:
            missing.append("index.html missing og:image")
        if 'href="/favicon.ico"' not in text:
            missing.append("index.html missing favicon link")
        # Astro prerenders the full catalog into HTML for crawlers.
        n_cards = text.count('class="card ')
        if n_cards < 50:
            missing.append(
                f"index.html only has {n_cards} prerendered catalog cards "
                "(Astro SSR expected a full museum grid for SEO)"
            )
        if "googletagmanager.com/gtag/js?id=G-" not in text:
            missing.append("index.html missing Google Tag (gtag.js)")

    zh_html = site / "zh" / "index.html"
    if zh_html.is_file():
        zh_text = zh_html.read_text(encoding="utf-8", errors="replace")
        if "googletagmanager.com/gtag/js?id=G-" not in zh_text:
            missing.append("zh/index.html missing Google Tag (gtag.js)")
        if "FAQPage" not in zh_text or 'class="faq"' not in zh_text:
            missing.append("zh/index.html missing FAQPage JSON-LD or visible FAQ section")
        if 'hreflang="zh-Hant"' not in zh_text:
            missing.append("zh/index.html missing hreflang=zh-Hant alternate link")

    zhhant_html = site / "zh-Hant" / "index.html"
    if zhhant_html.is_file():
        zhhant_text = zhhant_html.read_text(encoding="utf-8", errors="replace")
        if "googletagmanager.com/gtag/js?id=G-" not in zhhant_text:
            missing.append("zh-Hant/index.html missing Google Tag (gtag.js)")
        if "FAQPage" not in zhhant_text or 'class="faq"' not in zhhant_text:
            missing.append("zh-Hant/index.html missing FAQPage JSON-LD or visible FAQ section")
        if 'hreflang="zh-Hant"' not in zhhant_text:
            missing.append("zh-Hant/index.html missing hreflang=zh-Hant alternate link")
        if "博物館" not in zhhant_text:
            missing.append("zh-Hant/index.html missing Traditional Chinese heading/title")

    for col_rel, must_href in (
        ("english/index.html", 'href="/discworld/play.html"'),
        ("english/index.html", 'href="/ds386/play.html"'),
        ("wuxia/index.html", 'href="/es2/play.html"'),
        ("wuxia/index.html", 'href="/xkx2001/play.html"'),
    ):
        col_path = site / col_rel
        if col_path.is_file():
            col_text = col_path.read_text(encoding="utf-8", errors="replace")
            if "googletagmanager.com/gtag/js?id=G-" not in col_text:
                missing.append(f"{col_rel} missing Google Tag (gtag.js)")
            if "FAQPage" not in col_text or 'class="faq"' not in col_text:
                missing.append(f"{col_rel} missing FAQPage JSON-LD or visible FAQ section")
            if must_href not in col_text:
                missing.append(f"{col_rel} missing curated link {must_href}")

    cjk_slugs: set[str] = set()
    games_json = site / "games.json"
    if games_json.is_file():
        games_doc = json.loads(games_json.read_text(encoding="utf-8", errors="replace"))
        for g_entry in games_doc.get("games") or []:
            if _CJK_RE.search(g_entry.get("name") or ""):
                cjk_slugs.add(g_entry["slug"])

    # Check all staged per-lib hubs, root aliases, and play pages for gtag.js
    # and root-relative links (/<slug>.html and extensionless /<slug> sit at /
    # depth on GitHub Pages, so relative play.html / llms.txt / <slug>.zip 404).
    for index in sorted(staging.glob("*/index.html")):
        slug = index.parent.name
        if slug in ("zh", "zh-Hant", "en", "cn", "assets", "english", "wuxia"):
            continue
        if is_redirect_stub(index):
            continue
        for label, html_path in (
            (f"{slug}/index.html", site / slug / "index.html"),
            (f"{slug}.html", site / f"{slug}.html"),
        ):
            if not html_path.is_file():
                continue
            hub_text = html_path.read_text(encoding="utf-8", errors="replace")
            if label == f"{slug}/index.html" and slug in cjk_slugs:
                check_cjk_title_and_desc(missing, label, hub_text)
            if "googletagmanager.com/gtag/js?id=G-" not in hub_text:
                missing.append(f"{label} missing Google Tag (gtag.js)")
            if f'href="/{slug}/play.html"' not in hub_text:
                missing.append(
                    f"{label} missing root-relative /{slug}/play.html link"
                )
            for bad in (
                'href="play.html"',
                'href="llms.txt"',
                f'href="{slug}.zip"',
            ):
                if bad in hub_text:
                    missing.append(
                        f"{label} contains broken relative link {bad}"
                    )
        play_path = site / slug / "play.html"
        if play_path.is_file():
            play_text = play_path.read_text(encoding="utf-8", errors="replace")
            if slug in cjk_slugs:
                check_cjk_title_and_desc(missing, f"{slug}/play.html", play_text)
            if "googletagmanager.com/gtag/js?id=G-" not in play_text:
                missing.append(f"{slug}/play.html missing Google Tag (gtag.js)")
            if ">Driver crashed</h2>" in play_text:
                missing.append(f"{slug}/play.html contains static '>Driver crashed</h2>' text (Soft 404 trigger)")
            if 'id="bootDesc"' not in play_text:
                missing.append(f"{slug}/play.html missing static '#bootDesc' crawlable description")

    # --- 6. sitemap lastmod consistency ------------------------------------
    sitemap = site / "sitemap.xml"
    if sitemap.is_file():
        sm = sitemap.read_text(encoding="utf-8", errors="replace")
        n_url = sm.count("<url>")
        n_last = sm.count("<lastmod>")
        # lastmod is emitted from lib-commits.json; a cold cache / local
        # gen without --commits yields zero dates — don't fail that case.
        # Once any lastmod exists, site-level URLs (/, /zh/, llms.txt,
        # games.json) must carry it too.
        if n_last and n_last < 4:
            missing.append(
                f"sitemap.xml has only {n_last} <lastmod> tags "
                f"(expected site-level URLs to carry lastmod too)"
            )

    if missing:
        print(
            "ERROR: assembled site is missing published paths "
            f"({len(missing)}):\n  - "
            + "\n  - ".join(missing),
            file=sys.stderr,
        )
        print(
            "\nThis usually means build_site.sh stopped copying something "
            "gen_site_index.py still writes (or sitemap/lang-switch still "
            "links to). Fix the assemble step; do not delete the verifier.",
            file=sys.stderr,
        )
        return 1

    n_staged = sum(1 for p in staging.rglob("*") if p.is_file())
    print(
        f"verify_site_publish: OK "
        f"({n_staged} staging files mirrored, sitemap locs resolve, "
        f"play.html + lang indexes present)"
    )
    return 0


def sitemap_loc_to_path(loc: str) -> str | None:
    """Map a sitemap <loc> URL to a site/-relative filesystem path."""
    parsed = urlparse(loc)
    if parsed.scheme and parsed.netloc:
        origin = f"{parsed.scheme}://{parsed.netloc}"
        if origin.rstrip("/") != SITE_ORIGIN.rstrip("/"):
            return None
        path = parsed.path or "/"
    else:
        path = loc
    if not path.startswith("/"):
        path = "/" + path
    if path.endswith("/"):
        return path.lstrip("/") + "index.html"
    return path.lstrip("/")


def site_path_exists(site: Path, rel: str) -> bool:
    p = site / rel
    if p.is_file():
        return True
    # GitHub Pages also serves dir/index.html for bare directories; accept
    # that form when the sitemap omitted the trailing slash.
    if not rel.endswith(".html") and not rel.endswith(".txt") and not rel.endswith(".json"):
        if (site / rel / "index.html").is_file():
            return True
    return False


if __name__ == "__main__":
    sys.exit(main())
