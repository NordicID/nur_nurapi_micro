"""Tests of scripts/build_docs.py: the header parser, --check and the generated outputs.

Run from the repository root: python -m unittest discover -s tests -t .
"""

import contextlib
import copy
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))

import build_docs  # noqa: E402


def temp_dir(test_class):
    """A temporary directory removed when the test class is done, also if setUpClass fails."""
    d = tempfile.mkdtemp()
    test_class.addClassCleanup(shutil.rmtree, d, ignore_errors=True)
    return d


def write_files(directory, files):
    for name, text in files.items():
        with open(os.path.join(directory, name), "w", encoding="utf-8") as f:
            f.write(text)


def quietly(fn, *args):
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        return fn(*args)


class BuildOutputTest(unittest.TestCase):
    """The real headers and articles: --check passes and the outputs are complete."""

    @classmethod
    def setUpClass(cls):
        cls.out = temp_dir(cls)
        cls.rc = quietly(build_docs.main, ["--out", cls.out])
        cls.api = build_docs.Api()
        cls.files = {}
        for name in (build_docs.API_MD, "llms.txt", "index.html"):
            with open(os.path.join(cls.out, name), encoding="utf-8") as f:
                cls.files[name] = f.read()
        cls.md = cls.files[build_docs.API_MD]

    def test_build_succeeds(self):
        self.assertEqual(self.rc, 0)
        for name in (build_docs.API_MD, "llms.txt", "index.html", "viewer.html"):
            self.assertGreater(os.path.getsize(os.path.join(self.out, name)), 0, name)
        self.assertTrue(os.path.exists(os.path.join(self.out, ".nojekyll")))

    def test_check_passes(self):
        self.assertEqual(build_docs.check(self.api), [])

    def test_every_function_has_a_heading(self):
        self.assertTrue(self.api.functions)
        for f in self.api.functions:
            self.assertIn("\n#### `%s()`\n" % f.name, self.md)

    def test_every_article_included(self):
        self.assertTrue(self.api.articles)
        for a in self.api.articles:
            self.assertIn("\n### %s\n" % a.title, self.md)

    def test_article_links_rewritten(self):
        self.assertNotRegex(self.md, r"\]\(\d\d-[\w-]+\.md")
        self.assertIn("](#porting)", self.md)

    def test_key_names_in_reference(self):
        for text in ("#### `struct NUR_API_HANDLE`", "#### `NurApiInventoryEx()`", "#### `enum NUR_ERRORCODES`",
                     "HAVE_ERROR_MESSAGES"):
            self.assertIn(text, self.md)

    def test_version_and_hashes(self):
        version = self.api.version
        self.assertRegex(version, r"^\d+\.\d+\.\d+$")
        self.assertIn("> Library version: `%s`" % version, self.md)
        self.assertIn("v" + version, self.files["llms.txt"])
        index = self.files["index.html"]
        self.assertIn("v" + version, index)
        self.assertIn("v=" + build_docs.content_hash(self.md), index)
        self.assertIn("v=" + build_docs.content_hash(self.files["llms.txt"]), index)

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

struct NUR_FIX_INNER { int a; };
struct NUR_FIX_PARAMS { struct NUR_FIX_INNER inner; };
struct NUR_FIX_UNUSED { int b; };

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
 * @param params  Parameters with an undocumented struct.
 * @return Zero.
 */
int NURAPICONV NurApiBadRefs(struct NUR_API_HANDLE *hNurApi, struct NUR_FIX_PARAMS *params);
"""


class ParserTest(unittest.TestCase):
    """The parser and --check on a small fixture header."""

    @classmethod
    def setUpClass(cls):
        cls.src = temp_dir(cls)
        write_files(cls.src, {
            build_docs.API_HEADER: FIXTURE_API,
            build_docs.PROTOCOL_HEADER: "/* empty */\n",
            build_docs.CONFIG_HEADER: "// Option doc.\n#define DEF_TIMEOUT 3000\n// Off by default.\n//#define HAVE_THING\n",
        })
        with mock.patch.multiple(build_docs, SOURCE_DIR=cls.src, ARTICLES_DIR=temp_dir(cls)):
            cls.api = build_docs.Api()
        cls.problems = build_docs.check(cls.api)
        cls.functions = {f.name: f for f in cls.api.functions}

    def problems_about(self, name):
        return [p for p in self.problems if name in p]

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

    def test_version_and_options(self):
        self.assertEqual(self.api.version, "1.2.3")
        self.assertEqual([(o.name, o.enabled, o.description) for o in self.api.options],
                         [("DEF_TIMEOUT", True, "Option doc."), ("HAVE_THING", False, "Off by default.")])

    def test_check_reports_each_problem(self):
        self.assertIn("no doc comment", " ".join(self.problems_about("NurApiUndocumented")))
        self.assertIn("@param", " ".join(self.problems_about("NurApiWrongParams")))
        self.assertIn("of the handle must read", " ".join(self.problems_about("NurApiWrongParams")))
        self.assertTrue(self.problems_about("mentions NurApiMissing"))
        self.assertTrue(self.problems_about("mentions NUR_NOT_DEFINED"))
        self.assertEqual(self.problems_about("NurApiDoThing"), [])

    def test_reachable_structs_must_be_documented(self):
        self.assertTrue(self.problems_about("struct NUR_FIX_PARAMS"))
        self.assertTrue(self.problems_about("struct NUR_FIX_INNER"))
        self.assertEqual(self.problems_about("NUR_FIX_UNUSED"), [])

    def test_missing_version_is_reported(self):
        api = copy.copy(self.api)
        api.version = None
        self.assertTrue([p for p in build_docs.check(api) if "NUR_MICRO_API_VERSION" in p])


class ArticleTest(unittest.TestCase):
    """--check and the build on given articles, against the real headers."""

    def api_with_articles(self, files):
        d = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, d, ignore_errors=True)
        write_files(d, files)
        with mock.patch.object(build_docs, "ARTICLES_DIR", d):
            return build_docs.Api()

    def test_good_articles_pass(self):
        api = self.api_with_articles({
            "01-a.md": "# A\n\n## Part one\n\nSee [b](02-b.md#details), [here](#part-one) and `NurApiPing()`.\n",
            "02-b.md": "# B\n\n## Details\n\nUses `struct NUR_API_HANDLE` and `NUR_SETUP_*`.\n",
        })
        self.assertEqual(build_docs.check(api), [])

    def test_broken_articles_are_reported(self):
        api = self.api_with_articles({
            "01-a.md": "No title\n\n[x](99-missing.md) [y](02-b.md#nope) [z](#nowhere) `NurApiNope()`\n"
                       "```c\nNurApiAlsoNope(); /* code is not checked */\n```\n",
            "02-b.md": "# B\n\n## `NurApiPing()`\n",
        })
        problems = "\n".join(build_docs.check(api))
        for expected in ("01-a.md: must start with a '# Title'", "99-missing.md", "#nope", "#nowhere",
                         "`NurApiNope`", "02-b.md: heading #nurapiping"):
            self.assertIn(expected, problems)
        self.assertNotIn("NurApiAlsoNope", problems)

    def test_unsupported_links_and_deep_headings_are_reported(self):
        api = self.api_with_articles({
            "01-a.md": "# A\n\n##### Deep\n\n[x](image.png) [y](01-a.md#a.b) [z](https://example.com/a)\n"})
        problems = "\n".join(build_docs.check(api))
        for expected in ("heading #deep is too deep", "link to image.png", "link to 01-a.md#a.b"):
            self.assertIn(expected, problems)
        self.assertNotIn("example.com", problems)

    def test_check_includes_the_build_checks(self):
        with mock.patch.object(build_docs, "LLMS_TXT", build_docs.LLMS_TXT + "\nCall `NurApiBogus()`.\n"):
            self.assertEqual(quietly(build_docs.main, ["--check"]), 1)

    def test_build_reports_its_own_broken_links(self):
        # Problems check() would report: the build must not write files or raise either.
        api = self.api_with_articles({"01-a.md": "# A\n\n[y](02-b.md#nope) [z](#nowhere)\n", "02-b.md": "# B\n"})
        out = os.path.join(tempfile.mkdtemp(), "out")
        self.addCleanup(shutil.rmtree, os.path.dirname(out), ignore_errors=True)
        problems = "\n".join(quietly(build_docs.build, api, out))
        self.assertIn("02-b.md#nope", problems)
        self.assertIn("#nowhere", problems)
        self.assertFalse(os.path.exists(out))

    def test_build_checks_llms_txt_names(self):
        api = self.api_with_articles({"01-a.md": "# A\n"})
        out = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, out, ignore_errors=True)
        with mock.patch.object(build_docs, "LLMS_TXT", build_docs.LLMS_TXT + "\nCall `NurApiBogus()`.\n"):
            problems = quietly(build_docs.build, api, out)
        self.assertTrue([p for p in problems if "llms.txt" in p and "NurApiBogus" in p])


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

    def test_guide_links_names_outside_code_only(self):
        linker = build_docs.Linker({"NurApiPing": "nurapiping"})
        article = build_docs.Article("01-x.md", "X", "# X\n\nCall `NurApiPing()`.\n\n```text\n`NurApiPing()`\n```")
        lines = build_docs.guide_lines(article, linker)
        self.assertIn("### X", lines)
        self.assertIn("Call [`NurApiPing()`](#nurapiping).", lines)
        self.assertIn("`NurApiPing()`", lines)

    def test_linker_keeps_brackets(self):
        self.assertEqual(build_docs.Linker({})("hNurApi->RxBuffer[0] holds it"), "`hNurApi->RxBuffer[0]` holds it")


if __name__ == "__main__":
    unittest.main()
