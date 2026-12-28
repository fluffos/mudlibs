#!/usr/bin/env python3
"""Unit tests for executable repo-hygiene rules in scripts/lint.py."""
from __future__ import annotations

import json
import os
import tempfile
import unittest

import scripts.lint as lint


class TestRepoLintRules(unittest.TestCase):
    def _run_rule(self, rule: str, setup_fn) -> list[tuple]:
        with tempfile.TemporaryDirectory() as tmp:
            orig_repo = lint.REPO
            try:
                lint.REPO = tmp
                metas = setup_fn(tmp)
                col = lint.LintCollector({rule}, True, None)
                lint.run_repo_checks(col, metas, skip_ntfs=True)
                return col.findings
            finally:
                lint.REPO = orig_repo

    def test_no_upstream_rebase_workflow(self):
        def setup_bad(tmp):
            wf = os.path.join(tmp, ".github", "workflows")
            os.makedirs(wf, exist_ok=True)
            open(os.path.join(wf, "upstream-rebase.yml"), "w").write("name: bad\n")
            return {}

        self.assertEqual(len(self._run_rule("no-upstream-rebase-workflow", setup_bad)), 1)
        self.assertEqual(len(self._run_rule("no-upstream-rebase-workflow", lambda tmp: {})), 0)

    def test_meta_schema(self):
        def setup_bad(tmp):
            os.makedirs(os.path.join(tmp, "libs", "foo"), exist_ok=True)
            open(os.path.join(tmp, "libs", "foo", "config.fluffos"), "w").write(
                "mudlib directory : /opt/wrong/work\n"
            )
            return {
                "foo": {
                    "slug": "bar",
                    "wasm_status": "bogus",
                    "hosting": "unknown",
                    "extra_prose": "nope",
                }
            }

        errs = self._run_rule("meta-schema", setup_bad)
        self.assertEqual(len(errs), 5)

        def setup_good(tmp):
            os.makedirs(os.path.join(tmp, "libs", "foo"), exist_ok=True)
            open(os.path.join(tmp, "libs", "foo", "config.fluffos"), "w").write(
                "mudlib directory : libs/foo/work\n"
            )
            return {"foo": {"slug": "foo", "wasm_status": "playable", "hosting": "vendored"}}

        self.assertEqual(len(self._run_rule("meta-schema", setup_good)), 0)

    def test_no_old_range_behavior(self):
        def setup_bad(tmp):
            os.makedirs(os.path.join(tmp, "libs", "foo"), exist_ok=True)
            open(os.path.join(tmp, "libs", "foo", "config.fluffos"), "w").write(
                "old range behavior : 1\n"
            )
            return {"foo": {"slug": "foo"}}

        self.assertEqual(len(self._run_rule("no-old-range-behavior", setup_bad)), 1)

    def test_no_log_refs_in_meta(self):
        errs = self._run_rule(
            "no-log-refs-in-meta",
            lambda tmp: {"foo": {"slug": "foo", "english_description": "Zero errors in debug.log."}},
        )
        self.assertEqual(len(errs), 1)
        ok = self._run_rule(
            "no-log-refs-in-meta",
            lambda tmp: {"foo": {"slug": "foo", "english_description": "A classic wuxia MUD."}},
        )
        self.assertEqual(len(ok), 0)

    def test_no_local_paths_in_docs(self):
        def setup_bad(tmp):
            open(os.path.join(tmp, "AGENTS.md"), "w").write("Run /home/alice/.local/bin/gh\n")
            return {}

        self.assertEqual(len(self._run_rule("no-local-paths-in-docs", setup_bad)), 1)

    def test_lib_numbering_sync(self):
        def setup_bad(tmp):
            os.makedirs(os.path.join(tmp, "scripts"), exist_ok=True)
            json.dump({"libs": [{"slug": "foo", "number": "001", "wasm_status": "noboot"}]},
                      open(os.path.join(tmp, "scripts", "lib_numbering.json"), "w"))
            return {"foo": {"slug": "foo", "number": "001", "wasm_status": "playable"}}

        self.assertEqual(len(self._run_rule("lib-numbering-sync", setup_bad)), 1)

    def test_no_gdrive_refs(self):
        def setup_bad(tmp):
            with open(os.path.join(tmp, "README.md"), "w") as f:
                f.write("See https://drive.google.com/drive/folders/abc123\n")
            return {}

        self.assertEqual(len(self._run_rule("no-gdrive-refs", setup_bad)), 1)
        self.assertEqual(len(self._run_rule("no-gdrive-refs", lambda tmp: {})), 0)


class TestFileLintRules(unittest.TestCase):
    def _run_file_rule(self, rule: str, slug: str, rel: str, content: bytes, extra_files: dict[str, bytes] | None = None):
        with tempfile.TemporaryDirectory() as tmp:
            orig_repo = lint.REPO
            try:
                lint.REPO = tmp
                rel_clean = rel.lstrip("/")
                path = f"libs/{slug}/work/{rel_clean}"
                full = os.path.join(tmp, path)
                os.makedirs(os.path.dirname(full), exist_ok=True)
                with open(full, "wb") as f:
                    f.write(content)
                for erel, econtent in (extra_files or {}).items():
                    efull = os.path.join(tmp, f"libs/{slug}/work/{erel.lstrip('/')}")
                    os.makedirs(os.path.dirname(efull), exist_ok=True)
                    with open(efull, "wb") as f:
                        f.write(econtent)
                ctx = {
                    "slug": slug,
                    "rel": "/" + rel_clean,
                    "is_wiz": False,
                    "active": True,
                    "selected": {rule},
                    "has_embed_h": False,
                    "sefun_wraps_rf": False,
                }
                return lint.check_file_worker((path, ctx))
            finally:
                lint.REPO = orig_repo

    def test_query_tmp_zero_arg_exempt(self):
        ok = self._run_file_rule(
            "query-method-typo",
            "pd",
            "d/citrin/rooms/72.lpc",
            b'int f() { return "/d/citrin/rooms/shack1"->query_tmp(); }\n',
        )
        self.assertEqual(ok, [])
        bad = self._run_file_rule(
            "query-method-typo",
            "dreamofseven",
            "open/hing.lpc",
            b'void g(object ob) { if (ob->query_tmp("SKYCITY/hatred")) return; }\n',
        )
        self.assertEqual(len(bad), 1)
        self.assertEqual(bad[0][0], "query-method-typo")

    def test_dead_u_exits_refinements(self):
        # Missing /u/ path is flagged
        bad = self._run_file_rule(
            "dead-u-exits",
            "sje",
            "d/suzhou/testmatou1.lpc",
            b'set("exits", (["south": "/u/beyond/suzhou/yunhe"]));\n',
        )
        self.assertEqual(len(bad), 1)
        self.assertEqual(bad[0][0], "dead-u-exits")

        # strsrch(file_name(...)) exclusion check is exempt
        ok_excl = self._run_file_rule(
            "dead-u-exits",
            "hhsj",
            "feature/quest.lpc",
            b'if (strsrch(file_name(room), "/u/beyond/") != 0) return 0;\n',
        )
        self.assertEqual(ok_excl, [])

        # Existing /u/ target file in work tree is exempt
        ok_exist = self._run_file_rule(
            "dead-u-exits",
            "sjsh",
            "d/lanling/beijiao1.lpc",
            b'set("exits", (["south": "/u/calvin/\xe5\x85\xb0\xe9\x99\xb5/\xe5\x9c\xb0\xe5\x8c\xba/\xe5\x8c\x97\xe9\x83\x8a2"]));\n',
            extra_files={
                "u/calvin/\u5170\u9675/\u5730\u533a/\u5317\u90ca2.lpc": b"// room\n",
            },
        )
        self.assertEqual(ok_exist, [])

    def test_bad_line1_prefix(self):
        for bad_src in (
            b'nclude <ansi.h>\n',
            b'h # include <room.h>\n',
            b'a inherit "obj/monster";\n',
            b'c  // blade.c\n',
            b'*// Coded by Wiz\n',
            b'/ Room: /d/shaolin/zoulang4.c\n',
        ):
            self.assertEqual(len(self._run_file_rule("bad-line1-prefix", "foo", "a.lpc", bad_src)), 1, bad_src)
        for good_src in (
            b'#include <ansi.h>\n',
            b'// Room: /d/shaolin/zoulang4.c\n',
            b'inherit NPC;\n',
        ):
            self.assertEqual(self._run_file_rule("bad-line1-prefix", "foo", "a.lpc", good_src), [], good_src)

    def test_angle_include_abs_path(self):
        bad = self._run_file_rule("angle-include-abs-path", "foo", "a.lpc", b'#include </open/badman/badman.h>\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("angle-include-abs-path", "foo", "a.lpc", b'#include "/open/badman/badman.h"\n')
        self.assertEqual(ok, [])

    def test_double_arrow_self(self):
        bad = self._run_file_rule("double-arrow-self", "foo", "a.lpc", b'int f(object me) { return me->me->query("x"); }\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("double-arrow-self", "foo", "a.lpc", b'int f(object me) { return me->query("x"); }\n')
        self.assertEqual(ok, [])

    def test_this_object_no_parens(self):
        bad = self._run_file_rule("this-object-no-parens", "foo", "a.lpc", b'void f() { object ob; ob = this_object; }\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("this-object-no-parens", "foo", "a.lpc", b'void f() { object ob; ob = this_object(); }\n')
        self.assertEqual(ok, [])

    def test_mapping_eq_empty(self):
        for bad_src in (
            b'int f(mapping m) { return m == ([]); }\n',
            b'int f(mapping m) { return m != ([ ]); }\n',
        ):
            self.assertEqual(len(self._run_file_rule("mapping-eq-empty", "foo", "a.lpc", bad_src)), 1, bad_src)
        self.assertEqual(self._run_file_rule("mapping-eq-empty", "foo", "a.lpc", b'int f(mapping m) { return !sizeof(m); }\n'), [])

    def test_query_cmp_inside_string(self):
        bad = self._run_file_rule("query-cmp-inside-string", "foo", "a.lpc", b'int f(object ob) { return ob->query("jing<30"); }\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("query-cmp-inside-string", "foo", "a.lpc", b'int f(object ob) { return ob->query("jing") < 30; }\n')
        self.assertEqual(ok, [])

    def test_sizeof_lt_zero(self):
        for bad_src in (
            b'int f(mixed a) { return sizeof(a) < 0; }\n',
            b'int f(string s) { return strlen(s) == -1; }\n',
        ):
            self.assertEqual(len(self._run_file_rule("sizeof-lt-zero", "foo", "a.lpc", bad_src)), 1, bad_src)
        self.assertEqual(self._run_file_rule("sizeof-lt-zero", "foo", "a.lpc", b'int f(mixed a) { return sizeof(a) <= 0; }\n'), [])

    def test_escaped_or_empty_quote(self):
        bad = self._run_file_rule("escaped-or-empty-quote", "foo", "a.lpc", b'string f(string p) { return read_file(p) || \\"\\"; }\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("escaped-or-empty-quote", "foo", "a.lpc", b'string f(string p) { return read_file(p) || ""; }\n')
        self.assertEqual(ok, [])

    def test_sscanf_corrupted_ansi_strip(self):
        bad = self._run_file_rule("sscanf-corrupted-ansi-strip", "foo", "a.lpc", b'int f(string s, string a, string b) { return sscanf(s, "%s*sm%s", a, b); }\n')
        self.assertEqual(len(bad), 1)
        ok = self._run_file_rule("sscanf-corrupted-ansi-strip", "foo", "a.lpc", b'int f(string s, string a, string b) { return sscanf(s, "%s\\e[%*sm%s", a, b); }\n')
        self.assertEqual(ok, [])

    def test_sscanf_cmp_neg_one(self):
        bad = self._run_file_rule("sscanf-cmp-neg-one", "foo", "a.lpc", b'int f(string s, string a) { return sscanf(s, "%s", a) != -1; }\n')
        self.assertEqual(len(bad), 1)
        bad_nested = self._run_file_rule("sscanf-cmp-neg-one", "foo", "a.lpc", b'int f(string s, string a) { return sscanf(trim(s), "%s", a) == -1; }\n')
        self.assertEqual(len(bad_nested), 1)
        ok = self._run_file_rule("sscanf-cmp-neg-one", "foo", "a.lpc", b'int f(string s, string a) { return sscanf(s, "%s", a) == 1; }\n')
        self.assertEqual(ok, [])
        ok_after = self._run_file_rule("sscanf-cmp-neg-one", "foo", "a.lpc", b'int f(string e, string a, string b) { return sscanf(e, "%s@%s", a, b) != 2 || strsrch(b, ".") == -1; }\n')
        self.assertEqual(ok_after, [])


if __name__ == "__main__":
    unittest.main()
