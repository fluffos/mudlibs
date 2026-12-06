#!/usr/bin/env bash
#
# write_play_page.sh -- write ONE lib's play.html + fluffos-boot.js into an
# already-assembled site directory that has that lib's <slug>.zip in it
# (from pack_lib_zip.sh). Deliberately cheap (plain template substitution,
# no rsync/zip work) and NOT cached: build_site.sh runs this unconditionally
# for every packable lib on every run, so editing
# scripts/web_shell_override/index.html (or this script) takes effect for
# the whole site immediately without invalidating any lib's (expensive)
# cached zip -- see pack_lib_zip.sh's header for why that split matters.
#
# Usage: scripts/write_play_page.sh <slug> <driver_dir> <shell_dir> <site_lib_dir> [custom_driver_dir]
#
#   <slug>          directory name under libs/
#   <driver_dir>    dir containing fluffos.js + fluffos.wasm (only validated
#                   here; the driver and the shared client scripts referenced
#                   by play.html live once at the site root, see the dedupe
#                   note in scripts/web_shell_override/index.html)
#   <shell_dir>     dir containing the web terminal index.html (in the
#                   release zip this is the same dir as the driver). When
#                   scripts/web_shell_override/index.html exists it is used
#                   as the page template INSTEAD -- see that file's own
#                   comments; the override must keep the patch anchors below.
#   <site_lib_dir>  the site's already-assembled libs/<slug>/ dir -- must
#                   already contain <slug>.zip (from pack_lib_zip.sh); this
#                   script adds play.html + fluffos-boot.js to it.
#   [custom_driver_dir]  optional: a dir containing a lib-specific
#                   fluffos.js + fluffos.wasm (e.g.
#                   scripts/custom_drivers/lima_swmud/), for a lib whose
#                   secure/check_config.c needs compile-time options the
#                   shared site driver doesn't have. When given, THESE
#                   files are copied into <site_lib_dir> and play.html
#                   references them locally instead of ../_driver/ --
#                   telnet.js/vendor/xterm are driver-config-independent
#                   and still come from the shared _driver/ either way.

set -euo pipefail

SELF_DIR=$(cd "$(dirname "$0")" && pwd)
REPO_ROOT=$(cd "$SELF_DIR/.." && pwd)

if [ $# -ne 4 ] && [ $# -ne 5 ]; then
  echo "usage: $0 <slug> <driver_dir> <shell_dir> <site_lib_dir> [custom_driver_dir]" >&2
  exit 2
fi
SLUG=$1
DRIVER_DIR=$(cd "$2" && pwd)
SHELL_DIR=$(cd "$3" && pwd)
OUT=$4
CUSTOM_DRIVER_DIR=""
if [ $# -eq 5 ] && [ -n "$5" ]; then
  CUSTOM_DRIVER_DIR=$(cd "$5" && pwd)
fi

LIB="$REPO_ROOT/libs/$SLUG"
[ -f "$DRIVER_DIR/fluffos.js" ] && [ -f "$DRIVER_DIR/fluffos.wasm" ] || {
  echo "error: driver not found in $DRIVER_DIR (need fluffos.js + fluffos.wasm)" >&2; exit 1; }
[ -f "$SHELL_DIR/index.html" ] || { echo "error: $SHELL_DIR/index.html not found" >&2; exit 1; }
[ -f "$OUT/$SLUG.zip" ] || { echo "error: $OUT/$SLUG.zip missing -- run pack_lib_zip.sh first" >&2; exit 1; }
if [ -n "$CUSTOM_DRIVER_DIR" ]; then
  [ -f "$CUSTOM_DRIVER_DIR/fluffos.js" ] && [ -f "$CUSTOM_DRIVER_DIR/fluffos.wasm" ] || {
    echo "error: custom driver not found in $CUSTOM_DRIVER_DIR (need fluffos.js + fluffos.wasm)" >&2; exit 1; }
  cp "$CUSTOM_DRIVER_DIR/fluffos.js" "$CUSTOM_DRIVER_DIR/fluffos.wasm" "$OUT/"
fi

SHELL_PAGE="$SHELL_DIR/index.html"
if [ -f "$SELF_DIR/web_shell_override/index.html" ]; then
  SHELL_PAGE="$SELF_DIR/web_shell_override/index.html"
fi

# --- boot config -------------------------------------------------------
# keepDirs: directories wasm_keep_dirs.txt records for this slug -- dirs
# that exist on a booted local tree but hold no git-tracked files, so the
# zip (built from a checkout) lacks them entirely.  Many libs'
# log_file()/write_file()/save_object() calls throw -- silently aborting
# the caller -- on a missing directory at any depth (AGENTS.md's
# missing-directory-swallows-errors pattern), so zip-loader.js must
# recreate these (plus /work/log unconditionally) before boot.
KEEP_DIRS_JSON=$(python3 -c "
import json, sys
slug = sys.argv[1]
keep_list = sys.argv[2]
dirs = []
try:
    with open(keep_list) as f:
        for line in f:
            s, rel = line.rstrip('\n').split('\t')
            if s == slug:
                dirs.append(rel)
except FileNotFoundError:
    pass
print(json.dumps(dirs))
" "$SLUG" "$SELF_DIR/wasm_keep_dirs.txt")

# zjProtocol: does this lib implement the "指间MUD" custom mobile-client
# login handshake (scripts/web_shell_override/zj-protocol.js)? Detected
# from the lib's own source rather than a hand-maintained slug list --
# work/include/zjmud.h (the protocol's own header, defining ZJKEY and the
# ESA/ZJSEP/... message-framing macros) only exists in libs that actually
# use it, so this self-maintains if another one ever turns up.
if { [ -f "$LIB/work/include/zjmud.h" ] || [ -f "$LIB/work/lib/include/zjmud.h" ]; } && grep -qs 'ver1\.0' "$LIB/work/adm/daemons/logind.lpc" 2>/dev/null; then ZJ_PROTOCOL=true; else ZJ_PROTOCOL=false; fi

MUDLIB_SUBDIR=$(python3 -c '
import json, sys
from pathlib import Path
p = Path(sys.argv[1]) / "meta.json"
sub = ""
if p.is_file():
    try:
        m = json.loads(p.read_text(encoding="utf-8"))
        sub = ((m.get("upstream") or {}).get("mudlib_subdir") or "").strip().strip("/")
    except (OSError, json.JSONDecodeError):
        sub = ""
print(sub)
' "$LIB")

cat > "$OUT/fluffos-boot.js" <<EOF
// Generated by scripts/write_play_page.sh -- consumed by play.html.
window.FLUFFOS_BOOT = {
  mount: "/mudlib",
  config: "config.fluffos",
};
window.FLUFFOS_ZIP_BOOT = {
  slug: $(python3 -c 'import json,sys; print(json.dumps(sys.argv[1]))' "$SLUG"),
  zip: $(python3 -c 'import json,sys; print(json.dumps(sys.argv[1] + ".zip"))' "$SLUG"),
  mount: "/mudlib",
  keepDirs: $KEEP_DIRS_JSON,
  zjProtocol: $ZJ_PROTOCOL,
  mudlibSubdir: $(python3 -c 'import json,sys; print(json.dumps(sys.argv[1]))' "$MUDLIB_SUBDIR"),
};
EOF

# --- per-lib play page: patched copy of the web terminal -----------------
# Path patches (MUST all apply -- fail loudly if the upstream page changed):
#   vendor/, telnet.js, fluffos.js -> ../_driver/...
#   locateFile: .wasm from ../_driver/, everything else local.
# (With a custom driver dir given, fluffos.js/wasm stay local to this
# lib's own dir instead -- see the CUSTOM_DRIVER_DIR branch above.)
# Cosmetic patches (title/h1 -> game name) are best-effort.
# (The zip-loader/persist/save-export/tab-lock/sync-hook script tags already
# reference ../_driver/ directly in the template -- see index.html -- so
# they need no per-lib patching here.)
GAME_NAME=$(sed -n 's/^# *//p' "$LIB/README.md" 2>/dev/null | head -1)
[ -n "$GAME_NAME" ] || GAME_NAME=$SLUG
export SLUG GAME_NAME CUSTOM_DRIVER_DIR LIB
python3 - "$SHELL_PAGE" "$OUT/play.html" <<'PYEOF'
import html as _html
import json
import os
import re
import sys

src, dst = sys.argv[1], sys.argv[2]
html = open(src, encoding='utf-8').read()
slug = os.environ['SLUG']
raw_name = os.environ['GAME_NAME']
lib_dir = os.environ.get('LIB', '')
site_url = 'https://mudlibs.fluffos.info'
ga_id = 'G-DZL36HE5PY'
has_custom_driver = bool(os.environ['CUSTOM_DRIVER_DIR'])

meta = {}
if lib_dir:
    meta_path = os.path.join(lib_dir, 'meta.json')
    if os.path.isfile(meta_path):
        try:
            meta = json.load(open(meta_path, encoding='utf-8'))
        except Exception:
            meta = {}

primary_name = re.sub(r'\s*\(' + re.escape(slug) + r'\)\s*$', '', raw_name).strip() or raw_name
name_en = (meta.get('english_name') or '').strip()
if name_en and name_en != primary_name:
    if name_en.lower() in primary_name.lower() or primary_name.lower() in name_en.lower():
        display_title = name_en
    elif len(f'{name_en} ({primary_name})') <= 52:
        display_title = f'{name_en} ({primary_name})'
    else:
        display_title = name_en
else:
    display_title = name_en or primary_name

crumb_name = name_en or primary_name
raw_desc = re.sub(r'\s+', ' ', (meta.get('english_description') or '').strip())
readme_intro = ''
if lib_dir:
    readme_path = os.path.join(lib_dir, 'README.md')
    if os.path.isfile(readme_path):
        try:
            rtext = open(readme_path, encoding='utf-8').read()
            hm = re.search(r'^#\s+.+$', rtext, re.M)
            if hm:
                intro_block = re.split(r'^#', rtext[hm.end():], maxsplit=1, flags=re.M)[0]
                for para in re.split(r'\n\s*\n', intro_block.strip()):
                    para_clean = re.sub(r'\s+', ' ', para.replace('\n', '')).strip()
                    if para_clean:
                        readme_intro = para_clean
                        break
        except Exception:
            readme_intro = ''

if raw_desc:
    full_desc = f'Play {display_title} free in your browser via FluffOS WebAssembly. {raw_desc}'
else:
    full_desc = f'Play {display_title} free in your browser via FluffOS WebAssembly. No install required.'

if len(full_desc) > 160:
    cut = full_desc[:159]
    sp = cut.rfind(' ')
    if sp >= 80:
        cut = cut[:sp].rstrip(' ,;.')
    meta_desc = cut + '…'
else:
    meta_desc = full_desc

esc_title = _html.escape(display_title, quote=True)
esc_crumb = _html.escape(crumb_name, quote=True)
esc_desc = _html.escape(meta_desc, quote=True)
esc_slug = _html.escape(slug, quote=True)

# A lib with its own driver (fluffos.js/.wasm copied into this lib's own
# site dir, see the shell script above) references them locally instead
# of the shared _driver/ -- telnet.js/vendor/xterm are driver-config-
# independent and stay shared either way.
fluffos_js_target = ('fluffos.js' if has_custom_driver
                      else '../_driver/fluffos.js')
locate_file_target = ('locateFile: (f) => f,' if has_custom_driver else
                       "locateFile: (f) => f.endsWith('.wasm') ? '../_driver/' + f : f,")

required = [
    ('href="vendor/xterm.css"', 'href="../_driver/vendor/xterm.css"'),
    ('<script src="vendor/xterm.js"></script>',
     '<script src="../_driver/vendor/xterm.js"></script>'),
    ('<script src="vendor/addon-fit.js"></script>',
     '<script src="../_driver/vendor/addon-fit.js"></script>'),
    ('<script src="telnet.js"></script>',
     '<script src="../_driver/telnet.js"></script>'),
    ('<script src="fluffos.js"></script>',
     '<script src="%s"></script>' % fluffos_js_target),
    ('locateFile: (f) => f,', locate_file_target),
]
for old, new in required:
    if html.count(old) != 1:
        sys.exit('error: pattern not found exactly once in %s: %r\n'
                 '(the release web terminal page changed; update '
                 'scripts/write_play_page.sh)' % (src, old))
    html = html.replace(old, new)

ld_json = json.dumps({
    "@context": "https://schema.org",
    "@type": "BreadcrumbList",
    "itemListElement": [
        {"@type": "ListItem", "position": 1, "name": "Home",
         "item": site_url + "/"},
        {"@type": "ListItem", "position": 2, "name": crumb_name,
         "item": "%s/%s/" % (site_url, slug)},
        {"@type": "ListItem", "position": 3, "name": "Play",
         "item": "%s/%s/play.html" % (site_url, slug)},
    ],
}, ensure_ascii=False).replace('</', '<\\/')

ga_snippet = (
    '<script async src="https://www.googletagmanager.com/gtag/js?id=%s"></script>\n'
    '<script>window.dataLayer=window.dataLayer||[];function gtag(){dataLayer.push(arguments);}'
    "gtag('js',new Date());gtag('config','%s');</script>" % (ga_id, ga_id)
)

cosmetic = [
    # Stable static URL for Google: /<slug>/play.html is the playable
    # page's own canonical (not /<slug>/). Without this, crawlers see a
    # JS shell with no self-URL and often skip indexing the play link.
    ('<title>FluffOS — WebAssembly driver</title>',
     '<title>%s — Play Online Free | FluffOS WASM</title>\n'
     '<link rel="canonical" href="%s/%s/play.html">\n'
     '<meta name="robots" content="index, follow">\n'
     '<meta name="description" content="%s">\n'
     '<link rel="icon" href="/favicon.ico" sizes="any">\n'
     '<link rel="icon" href="/assets/icon.svg" type="image/svg+xml">\n'
     '<meta property="og:type" content="website">\n'
     '<meta property="og:url" content="%s/%s/play.html">\n'
     '<meta property="og:title" content="%s — Play Online Free">\n'
     '<meta property="og:description" content="%s">\n'
     '<meta property="og:image" content="%s/og-image.png">\n'
     '<meta name="twitter:card" content="summary_large_image">\n'
     '<meta name="twitter:image" content="%s/og-image.png">\n'
     '<script type="application/ld+json">%s</script>\n'
     '%s'
     % (esc_title, site_url, esc_slug, esc_desc, site_url, esc_slug,
        esc_title, esc_desc, site_url, site_url, ld_json, ga_snippet)),
    # Breadcrumb trail above the play H1: Home / <lib> / Play. Keeps the
    # WASM shell oriented in the museum hierarchy (and gives crawlers /
    # users a way back) without the old «-in-H1 hack.
    ('<h1>FluffOS / WebAssembly</h1>',
     '<nav class="crumbs" aria-label="Breadcrumb" '
     'style="font-size:12px;opacity:.75;margin:0 0 4px">'
     '<a href="../" style="color:inherit">Home</a>'
     ' / <a href="./" style="color:inherit">%s</a>'
     ' / <span aria-current="page">Play</span></nav>'
     '<h1>%s</h1>' % (esc_crumb, esc_title)),
    ('<div id="bootText">loading driver…</div>',
     '<div id="bootText">loading driver…</div>\n'
     '    <p id="bootDesc" style="color:var(--dim);font-size:12px;max-width:520px;'
     'text-align:center;margin:6px 0 0;line-height:1.5">'
     '%s · <a href="./" style="color:var(--accent)">Game info &amp; source ZIP</a></p>'
     % esc_desc),
    ('<div id="infoDocs"></div>',
     '<div id="infoDocs">'
     '<h2>About %s</h2>'
     '<p>%s</p>%s'
     '<p>Type standard LPMud commands such as <code>look</code>, <code>help</code>, '
     'or <code>who</code> once connected; saves persist locally in your browser.</p>'
     '<p><a href="./">View full archive page, README &amp; source ZIP download</a></p>'
     '</div>'
     % (
         esc_title,
         _html.escape(raw_desc or full_desc, quote=True),
         ('<p>%s</p>' % _html.escape(readme_intro, quote=True))
         if readme_intro and readme_intro != raw_desc
         else '',
     )),
]
for old, new in cosmetic:
    if html.count(old) == 1:
        html = html.replace(old, new)
    else:
        print('warning: cosmetic pattern not found, skipped: %r' % old,
              file=sys.stderr)

open(dst, 'w', encoding='utf-8').write(html)
PYEOF

echo "wrote play page for $SLUG -> $OUT/play.html"
