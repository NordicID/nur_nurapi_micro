"""Tests of scripts/build_docs.py: the header parser, --check and the generated outputs.

Run from the repository root: python -m unittest discover -s tests -t .
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))

import build_docs  # noqa: E402


def quiet(fn, *args):
    """Run fn with stdout and stderr discarded; returns its result."""
    with open(os.devnull, "w") as devnull:
        out, err = sys.stdout, sys.stderr
        sys.stdout = sys.stderr = devnull
        try:
            return fn(*args)
        finally:
            sys.stdout, sys.stderr = out, err


class PatchedPaths:
    """Point build_docs at other source or article directories for one test."""

    def __init__(self, **paths):
        self.paths = paths

    def __enter__(self):
        self.saved = {k: getattr(build_docs, k) for k in self.paths}
        for k, v in self.paths.items():
            setattr(build_docs, k, v)

    def __exit__(self, *exc):
        for k, v in self.saved.items():
            setattr(build_docs, k, v)


class BuildOutputTest(unittest.TestCase):
    """The real headers and articles: --check passes and the outputs are complete."""

    @classmethod
    def setUpClass(cls):
        cls.out = tempfile.mkdtemp()
        cls.rc = quiet(build_docs.main, ["--out", cls.out])
        with open(os.path.join(cls.out, build_docs.API_MD), encoding="utf-8") as f:
            cls.md = f.read()
        cls.api = build_docs.Api()

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.out)

    def test_build_succeeds(self):
        self.assertEqual(self.rc, 0)
        for name in (build_docs.API_MD, "llms.txt", "index.html", "viewer.html", ".nojekyll"):
            self.assertTrue(os.path.exists(os.path.join(self.out, name)), name)
        for name in (build_docs.API_MD, "llms.txt", "index.html", "viewer.html"):
            self.assertGreater(os.path.getsize(os.path.join(self.out, name)), 0, name)

    def test_check_passes(self):
        self.assertEqual(build_docs.check(self.api), [])

    def test_every_function_has_a_heading(self):
        self.assertGreaterEqual(len(self.api.functions), 60)
        for f in self.api.functions:
            self.assertIn("\n#### `%s()`\n" % f.name, self.md)

    def test_every_article_included(self):
        self.assertTrue(self.api.articles)
        for a in self.api.articles:
            self.assertIn("\n### %s\n" % a.title, self.md)

    def test_article_links_rewritten(self):
        self.assertNotRegex(self.md, r"\]\(\d\d-[\w-]+\.md")

    def test_in_page_links_resolve(self):
        ids = {hid for _, _, hid in build_docs.headings(self.md.split("\n"))}
        links = set(build_docs.ANCHOR_LINK.findall(build_docs.strip_code_blocks(self.md)))
        self.assertTrue(links)
        self.assertEqual(sorted(links - ids), [])

    def test_key_names_in_reference(self):
        for text in ("NUR_ERROR_TR_TIMEOUT", "#### `struct NUR_API_HANDLE`", "#### `NurApiInventoryEx()`",
                     "HAVE_ERROR_MESSAGES", "#### `enum NUR_ERRORCODES`", "NUR_NOTIFY_BOOT = 0x80,"):
            self.assertIn(text, self.md)

    def test_version_everywhere(self):
        self.assertRegex(self.api.version, r"^\d+\.\d+\.\d+$")
        self.assertIn("> Library version: `%s`" % self.api.version, self.md)
        with open(os.path.join(self.out, "llms.txt"), encoding="utf-8") as f:
            self.assertIn("v" + self.api.version, f.read())
        with open(os.path.join(self.out, "index.html"), encoding="utf-8") as f:
            index = f.read()
        self.assertIn("v" + self.api.version, index)
        self.assertNotIn("${", index)

    def test_version_matches_version_sh(self):
        bash = shutil.which("bash")
        if not bash:
            self.skipTest("bash not available")
        try:
            out = subprocess.run([bash, "scripts/version.sh", "get"], cwd=ROOT, capture_output=True,
                                 text=True, timeout=30)
        except (OSError, subprocess.SubprocessError) as e:
            self.skipTest("cannot run bash: %s" % e)
        if out.returncode != 0:
            self.skipTest("version.sh did not run here: %s" % out.stderr.strip())
        self.assertEqual(out.stdout.strip(), self.api.version)


FIXTURE_API = """/* Copyright fixture */
#define NUR_MICRO_API_VERSION_MAJOR\t1
#define NUR_MICRO_API_VERSION_MINOR\t2
#define NUR_MICRO_API_VERSION_PATCH\t3
#define NUR_API
#define NURAPICONV
/** Fixture flags. */
enum NUR_FIX_FLAGS
{
\tNUR_FIX_A = (1L<<0),\t/**< A. */
\t/** B, documented before. */
\tNUR_FIX_B = 0x10,
\tNUR_FIX_C,\t\t// plain comment
\tNUR_FIX_ALL = ((1U << 31) - 1)
};
/** The handle. */
struct NUR_API_HANDLE
{
\tint x;\t/**< X. */
};
/** Response. */
struct NUR_CMD_RESP
{
\tuint8_t cmd;\t/**< Command. */
\tunion {
\t\tuint8_t rawdata[1];\t/**< Data. */
\t} u;
};
/** Errors. */
enum NUR_ERRORCODES { NUR_SUCCESS = 0, NUR_ERROR_X = 0x1000 };

// --- Things ---

/** Do a thing with many parameters.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param first   The first one.
 * @param second  The second one.
 * @return NUR_SUCCESS.
 */
NUR_API int NURAPICONV NurApiDoThing(struct NUR_API_HANDLE* hNurApi,
                                     uint8_t first,
                                     uint32_t *second);

#ifdef CONFIG_FIX
/** Optional thing. @param hNurApi The handle. @return Zero. */
int NURAPICONV NurApiOptional(struct NUR_API_HANDLE *hNurApi);
#endif

int NURAPICONV NurApiUndocumented(struct NUR_API_HANDLE *hNurApi);

/** Wrong parameter names.
 * @param hNurApi The handle.
 * @param other   Not the real name.
 * @return Zero.
 */
int NURAPICONV NurApiWrongParams(struct NUR_API_HANDLE *hNurApi, int value);

/** Refers to NurApiMissing() and NUR_NOT_DEFINED.
 * @param hNurApi The handle.
 * @return Zero.
 */
int NURAPICONV NurApiBadRefs(struct NUR_API_HANDLE *hNurApi);
"""


class ParserTest(unittest.TestCase):
    """The parser and --check on a small fixture header."""

    @classmethod
    def setUpClass(cls):
        cls.src = tempfile.mkdtemp()
        with open(os.path.join(cls.src, build_docs.API_HEADER), "w", encoding="utf-8") as f:
            f.write(FIXTURE_API)
        with open(os.path.join(cls.src, build_docs.PROTOCOL_HEADER), "w", encoding="utf-8") as f:
            f.write("/* empty */\n")
        with open(os.path.join(cls.src, build_docs.CONFIG_HEADER), "w", encoding="utf-8") as f:
            f.write("// Option doc.\n#define DEF_TIMEOUT 3000\n// Off by default.\n//#define HAVE_THING\n")
        cls.articles = tempfile.mkdtemp()
        with PatchedPaths(SOURCE_DIR=cls.src, ARTICLES_DIR=cls.articles):
            cls.api = build_docs.Api()
            cls.problems = build_docs.check(cls.api)
        cls.functions = {f.name: f for f in cls.api.functions}

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.src)
        shutil.rmtree(cls.articles)

    def test_multi_line_parameters(self):
        f = self.functions["NurApiDoThing"]
        self.assertEqual([n for _, n in f.params], ["hNurApi", "first", "second"])
        self.assertEqual(f.prototype, "int NurApiDoThing(struct NUR_API_HANDLE *hNurApi, uint8_t first, "
                                      "uint32_t *second);")
        self.assertEqual(f.section, "Things")
        self.assertEqual(f.doc.summary, "Do a thing with many parameters.")

    def test_conditions(self):
        self.assertEqual(self.functions["NurApiOptional"].conditions, ["CONFIG_FIX"])
        self.assertEqual(self.functions["NurApiDoThing"].conditions, [])

    def test_enum_values_and_docs(self):
        enum = self.api.named("enum", "NUR_FIX_FLAGS")
        values = {m.name: (m.value, m.doc) for m in enum.members}
        self.assertEqual(values["NUR_FIX_A"], (1, "A."))
        self.assertEqual(values["NUR_FIX_B"], (16, "B, documented before."))
        self.assertEqual(values["NUR_FIX_C"], (17, ""))
        self.assertEqual(values["NUR_FIX_ALL"][0], 0x7FFFFFFF)

    def test_named_union_members(self):
        names = [m.name for m in self.api.named("struct", "NUR_CMD_RESP").members]
        self.assertEqual(names, ["cmd", "u.rawdata"])

    def test_version(self):
        self.assertEqual(self.api.version, "1.2.3")

    def test_options(self):
        self.assertEqual([(o.name, o.enabled, o.description) for o in self.api.options],
                         [("DEF_TIMEOUT", True, "Option doc."), ("HAVE_THING", False, "Off by default.")])

    def test_check_reports_each_problem(self):
        text = "\n".join(self.problems)
        self.assertIn("NurApiUndocumented(): no doc comment", text)
        self.assertIn("NurApiWrongParams(): @param names ['hNurApi', 'other'] do not match", text)
        self.assertIn("mentions NurApiMissing, which does not exist", text)
        self.assertIn("mentions NUR_NOT_DEFINED, which does not exist", text)
        self.assertNotIn("NurApiDoThing", text)

    def test_missing_version_is_reported(self):
        with PatchedPaths(SOURCE_DIR=self.src, ARTICLES_DIR=self.articles):
            api = build_docs.Api()
        api.version = None
        self.assertIn("NUR_MICRO_API_VERSION", "\n".join(build_docs.check(api)))


class ArticleCheckTest(unittest.TestCase):
    """--check on broken articles, against the real headers."""

    def check_articles(self, files):
        d = tempfile.mkdtemp()
        try:
            for name, text in files.items():
                with open(os.path.join(d, name), "w", encoding="utf-8") as f:
                    f.write(text)
            with PatchedPaths(ARTICLES_DIR=d):
                return "\n".join(build_docs.check(build_docs.Api()))
        finally:
            shutil.rmtree(d)

    def test_good_articles_pass(self):
        self.assertEqual(self.check_articles({
            "01-a.md": "# A\n\n## Part one\n\nSee [b](02-b.md#details), [here](#part-one) and `NurApiPing()`.\n",
            "02-b.md": "# B\n\n## Details\n\nUses `struct NUR_API_HANDLE` and `NUR_SETUP_*`.\n",
        }), "")

    def test_broken_articles_are_reported(self):
        text = self.check_articles({
            "01-a.md": "No title\n\n[x](99-missing.md) [y](02-b.md#nope) [z](#nowhere) `NurApiNope()`\n"
                       "```c\nNurApiAlsoNope(); /* code is not checked */\n```\n",
            "02-b.md": "# B\n\n## `NurApiPing()`\n",
        })
        for expected in ("01-a.md: must start with a '# Title' line",
                         "link to 99-missing.md is not an article",
                         "02-b.md has no heading for #nope",
                         "no heading for #nowhere",
                         "`NurApiNope` is not defined",
                         "02-b.md: heading #nurapiping has the anchor of a reference heading"):
            self.assertIn(expected, text)
        self.assertNotIn("NurApiAlsoNope", text)


class HelperTest(unittest.TestCase):
    def test_c_eval(self):
        self.assertEqual(build_docs.c_eval("((1U << 31) - 1)", {}), 0x7FFFFFFF)
        self.assertEqual(build_docs.c_eval("(64L * 1024L) / A", {"A": 256}), 256)
        self.assertEqual(build_docs.c_eval("-5 / 2", {}), -2)          # C truncates toward zero
        self.assertIsNone(build_docs.c_eval("1 << 1000", {}))          # bounded shifts
        self.assertIsNone(build_docs.c_eval("9 ** 9 ** 9", {}))         # no power operator
        self.assertIsNone(build_docs.c_eval("UNKNOWN + 1", {}))

    def test_headings_skip_code_and_number_repeats(self):
        lines = ["# A", "```", "# not a heading", "```", "## A", "  ```sh", "# also code", "  ```"]
        self.assertEqual([hid for _, _, hid in build_docs.headings(lines)], ["a", "a-1"])

    def test_linker_does_not_link_inside_code(self):
        api = build_docs.Api()
        linker = build_docs.Linker(build_docs.reference_anchors(api))
        article = build_docs.Article("01-x.md", "X", "# X\n\nCall `NurApiPing()`.\n\n```text\n`NurApiPing()`\n```")
        lines = build_docs.guide_lines(article, linker)
        self.assertIn("[`NurApiPing()`](#nurapiping)", lines[2])
        self.assertEqual(lines[5], "`NurApiPing()`")

    def test_linker_keeps_brackets(self):
        self.assertEqual(build_docs.Linker({})("hNurApi->RxBuffer[0] holds it"), "`hNurApi->RxBuffer[0]` holds it")


if __name__ == "__main__":
    unittest.main()
