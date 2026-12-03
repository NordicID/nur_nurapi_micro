"""Build the NurMicroApi developer documentation.

Produces, in ``docs/output/`` (or ``--out DIR``):

  nurmicroapi.api.md  single-file reference for humans and AI agents: the hand-written guide
                      (docs/articles/*.md) followed by an API reference generated from the
                      headers in source/ (functions, handle, structs, enums, constants and
                      configuration options)
  llms.txt            short manifest for LLM / agent discovery
  index.html          landing page for GitHub Pages
  viewer.html         Markdown viewer (copied from docs/viewer.html)

Usage:
  python scripts/build_docs.py            # check, then build
  python scripts/build_docs.py --check    # only check: doc comments, @param names, references,
                                          # article titles, links and API names

Standard library only; needs Python 3.8+.
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE_DIR = os.path.join(ROOT, "source")
ARTICLES_DIR = os.path.join(ROOT, "docs", "articles")
DEFAULT_OUT = os.path.join(ROOT, "docs", "output")

API_HEADER = "NurMicroApi.h"
PROTOCOL_HEADER = "NurProtocol.h"
CONFIG_HEADER = "NurApiConfig.h"
HEADERS = (API_HEADER, PROTOCOL_HEADER)

# Conditions that are header guards or language checks, not configuration options.
NOT_OPTIONS = re.compile(r"^(_\w*|__cplusplus)$")


# --- Helpers -------------------------------------------------------------------------------

def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def doc_text(comment):
    """Text of a /** ... */ or /**< ... */ comment without the comment markers and leading '*'."""
    body = re.sub(r"^/\*\*<?|\*/$", "", comment.strip())
    lines = [re.sub(r"^\s*\*(?!/) ?", "", line) for line in body.split("\n")]
    while lines and not lines[0].strip():
        lines.pop(0)
    while lines and not lines[-1].strip():
        lines.pop()
    # Remove the common indentation (continuation lines of @param are indented).
    indent = min((len(l) - len(l.lstrip()) for l in lines if l.strip()), default=0)
    return "\n".join(l[indent:].rstrip() for l in lines)


class Doc:
    """A parsed doc comment: description paragraphs, @param, @return and @sa."""

    def __init__(self, text):
        self.text = text or ""
        self.params = []      # [(name, text)]
        self.returns = ""
        self.see = []         # names
        desc = []
        current = None        # list the next continuation line appends to
        for line in self.text.split("\n"):
            m = re.match(r"\s*@(\w+)\s*(.*)$", line)
            if m:
                tag, rest = m.groups()
                if tag == "param":
                    pm = re.match(r"(\w+)\s*(.*)", rest)
                    self.params.append([pm.group(1), pm.group(2)] if pm else ["", rest])
                    current = self.params[-1]
                elif tag in ("return", "returns"):
                    self.returns = rest
                    current = "return"
                elif tag == "sa":
                    self.see += [s.strip() for s in rest.split(",") if s.strip()]
                    current = None
                else:  # @fn and other tags carry nothing the reference uses
                    current = None
                continue
            if current is None:
                desc.append(line)
            elif not line.strip():
                current = None
                desc.append(line)
            elif current == "return":
                self.returns += " " + line.strip()
            else:
                current[1] += " " + line.strip()
        self.description = "\n".join(desc).strip()

    @property
    def summary(self):
        """First sentence of the description, on one line."""
        para = re.split(r"\n\s*\n", self.description)[0].replace("\n", " ")
        m = re.match(r"(.+?(?<!e\.g)(?<!i\.e)\.)(\s|$)", para)
        return (m.group(1) if m else para).strip()


# --- Header model --------------------------------------------------------------------------

class Item:
    def __init__(self, kind, name, doc, header, section, conditions, **fields):
        self.kind = kind              # function, enum, struct, typedef, define
        self.name = name
        self.doc = Doc(doc)
        self.header = header
        self.section = section
        self.conditions = conditions  # [(macro, defined_required)]
        self.__dict__.update(fields)


class Member:
    def __init__(self, name, ctype, doc, value=None, expr=None, in_union=False):
        self.name = name
        self.ctype = ctype
        self.doc = doc_text(doc) if doc else ""
        self.value = value
        self.expr = expr
        self.in_union = in_union


TOKEN = re.compile(r"""
    (?P<doc>/\*\*(?!<).*?\*/)
  | (?P<trail>/\*\*<.*?\*/)
  | (?P<comment>/\*.*?\*/)
  | (?P<line>//[^\n]*)
  | (?P<pre>\#(?:[^\n\\]|\\.)*(?:\\\n(?:[^\n\\]|\\.)*)*)
  | (?P<typedef>typedef\b[^;]*;)
  | (?P<enum>enum\s*(?P<ename>\w*)\s*\{)
  | (?P<struct>struct\s+(?P<sname>\w+)\s*\{)
  | (?P<fwd>struct\s+\w+\s*;)
  | (?P<externc>extern\s*"C"\s*\{)
  | (?P<close>\})
  | (?P<stmt>[^;{}#/]+;)
""", re.S | re.X)


def strip_copyright(text):
    """Drop the license comment at the top of each file."""
    return re.sub(r"\A\s*/\*.*?Copyright.*?\*/", "", text, count=1, flags=re.S)


def matching_brace(text, open_pos):
    depth = 0
    for i in range(open_pos, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    raise ValueError("unbalanced braces")


C_NUMBER = re.compile(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\b")


def c_eval(expr, known):
    """Integer value of a simple C constant expression, or None."""
    py = C_NUMBER.sub(r"\1", expr)
    py = re.sub(r"\(\s*(?:unsigned\s+)?(?:long|int|short|char|uint\d+_t|int\d+_t)\s*\)", "", py)
    py = py.replace("/", "//")
    names = set(re.findall(r"[A-Za-z_]\w*", C_NUMBER.sub("", py)))
    if not names <= set(known):
        return None
    try:
        value = eval(py, {"__builtins__": {}}, {n: known[n] for n in names})
    except Exception:
        return None
    return value if isinstance(value, int) else None


def parse_enum_body(body, known):
    members = []
    pending = None
    next_value = 0
    pattern = re.compile(r"""
        (?P<trail>/\*\*<.*?\*/)
      | (?P<doc>/\*\*.*?\*/)
      | (?P<comment>/\*.*?\*/|//[^\n]*)
      | (?P<member>(?P<name>[A-Za-z_]\w*)\s*(?:=\s*(?P<expr>(?:[^,/]|/(?![*/]))+?))?\s*(?:,|(?=\s*(?:/|$))))
      | (?P<skip>\s+|.)
    """, re.S | re.X)
    for m in pattern.finditer(body):
        if m.group("trail"):
            if members:
                members[-1].doc = doc_text(m.group("trail"))
        elif m.group("doc"):
            pending = m.group("doc")
        elif m.group("member"):
            expr = (m.group("expr") or "").strip() or None
            value = c_eval(expr, known) if expr else next_value
            member = Member(m.group("name"), None, pending, value=value, expr=expr)
            members.append(member)
            pending = None
            if value is not None:
                known[member.name] = value
                next_value = value + 1
            else:
                next_value = None
    return members


def parse_struct_body(body):
    members = []
    pending = None
    union_depth = 0
    pattern = re.compile(r"""
        (?P<trail>/\*\*<.*?\*/)
      | (?P<doc>/\*\*.*?\*/)
      | (?P<comment>/\*.*?\*/|//[^\n]*)
      | (?P<union>(?:union|struct)\s*\{)
      | (?P<close>\}\s*\w*\s*;)
      | (?P<member>[^;{}/]+;)
      | (?P<skip>\s+|.)
    """, re.S | re.X)
    for m in pattern.finditer(body):
        if m.group("trail"):
            if members:
                members[-1].doc = doc_text(m.group("trail"))
        elif m.group("doc"):
            pending = m.group("doc")
        elif m.group("union"):
            union_depth += 1
        elif m.group("close"):
            union_depth -= 1
        elif m.group("member"):
            decl = " ".join(m.group("member").rstrip(";").split())
            mm = re.match(r"(.*?)(\w+)\s*((?:\[[^\]]*\])*)$", decl)
            if mm:
                ctype = (mm.group(1).strip() + (" " + mm.group(3) if mm.group(3) else "")).strip()
                members.append(Member(mm.group(2), ctype.replace(" *", "*"), pending,
                                      in_union=union_depth > 0))
            pending = None
    return members


def parse_params(args):
    """[(type, name)] of a C parameter list."""
    out = []
    for a in args.split(","):
        a = " ".join(a.split())
        if not a or a == "void":
            continue
        m = re.match(r"(.*?)(\w+)$", a)
        out.append((m.group(1).strip(), m.group(2)) if m else (a, ""))
    return out


class Header:
    def __init__(self, name, known):
        self.name = name
        self.path = os.path.join(SOURCE_DIR, name)
        self.text = strip_copyright(read(self.path).replace("\r\n", "\n"))
        self.items = []
        self.known = known  # integer values of enum members and defines, shared across headers
        self.parse()

    def parse(self):
        text = self.text
        pos = 0
        pending = None
        section = None
        stack = []  # active conditions: (macro, defined_required) or None for other #if
        while pos < len(text):
            ws = re.match(r"\s+", text[pos:])
            if ws:
                pos += ws.end()
                continue
            m = TOKEN.match(text, pos)
            if not m:  # something the grammar does not know: skip the line
                nl = text.find("\n", pos)
                pos = len(text) if nl < 0 else nl + 1
                pending = None
                continue
            kind = next(k for k in ("doc", "trail", "comment", "line", "pre", "typedef", "enum",
                                    "struct", "fwd", "externc", "close", "stmt")
                        if m.group(k) is not None)
            end = m.end()
            conds = [c for c in stack if c and not NOT_OPTIONS.match(c[0])]
            if kind == "doc":
                pending = m.group("doc")
            elif kind in ("comment", "trail"):
                pass
            elif kind == "line":
                sm = re.match(r"//\s*---\s*(.+?)\s*-*\s*$", m.group("line"))
                if sm:
                    section = sm.group(1)
                    pending = None
            elif kind == "pre":
                self.preprocessor(m.group("pre"), stack, pending, section, conds)
                pending = None
            elif kind == "typedef":
                decl = " ".join(m.group("typedef").split())
                fm = re.search(r"\(\s*\*\s*(\w+)\s*\)", decl)
                name = fm.group(1) if fm else re.findall(r"(\w+)\s*;$", decl)[0]
                self.items.append(Item("typedef", name, doc_text(pending) if pending else "",
                                       self.name, section, conds, decl=decl))
                pending = None
            elif kind == "enum":
                close = matching_brace(text, m.end() - 1)
                semi = text.index(";", close)
                members = parse_enum_body(text[m.end():close], self.known)
                self.items.append(Item("enum", m.group("ename") or None,
                                       doc_text(pending) if pending else "", self.name,
                                       section, conds, members=members))
                pending = None
                end = semi + 1
            elif kind == "struct":
                close = matching_brace(text, m.end() - 1)
                semi = text.index(";", close)
                self.items.append(Item("struct", m.group("sname"),
                                       doc_text(pending) if pending else "", self.name,
                                       section, conds, members=parse_struct_body(text[m.end():close])))
                pending = None
                end = semi + 1
            elif kind == "stmt":
                self.statement(m.group("stmt"), pending, section, conds)
                pending = None
            else:  # forward declarations, extern "C" braces
                pending = None
            pos = end

    def preprocessor(self, line, stack, pending, section, conds):
        line = re.sub(r"\\\n", " ", line)
        m = re.match(r"#\s*(\w+)\s*(.*)", line, re.S)
        if not m:
            return
        directive, rest = m.group(1), m.group(2).strip()
        if directive in ("ifdef", "ifndef"):
            stack.append((rest.split()[0], directive == "ifdef"))
        elif directive == "if":
            stack.append(None)
        elif directive == "else" and stack and stack[-1]:
            stack[-1] = (stack[-1][0], not stack[-1][1])
        elif directive == "endif" and stack:
            stack.pop()
        elif directive == "define":
            dm = re.match(r"(\w+)(\()?\s*(.*)", rest, re.S)
            name, function_like, value = dm.group(1), dm.group(2), dm.group(3)
            trail = re.search(r"/\*\*<(.*?)\*/", value, re.S)
            doc = doc_text("/**<" + trail.group(1) + "*/") if trail else (doc_text(pending) if pending else "")
            value = re.sub(r"/\*.*?\*/|//.*", "", value, flags=re.S).strip()
            number = None if function_like else c_eval(value, self.known) if value else None
            if number is not None:
                self.known[name] = number
            self.items.append(Item("define", name, doc, self.name, section, conds,
                                   value=value, number=number, function_like=bool(function_like)))

    def statement(self, stmt, pending, section, conds):
        decl = " ".join(stmt.split())
        m = re.match(r"(?:NUR_API\s+)?(?:extern\s+)?(.*?)\bNURAPICONV\s+(NurApi\w+)\s*\((.*)\)\s*;$", decl)
        if not m:
            m = re.match(r"(?:extern\s+)(.*?)\b(NurCRC16)\s*\((.*)\)\s*;$", decl)
        if not m:
            return
        ret, name, args = m.group(1).strip(), m.group(2), m.group(3)
        prototype = "%s %s(%s);" % (ret, name, ", ".join(
            ("%s %s" % (t, n)).replace("* ", "*").replace(" *", " *") for t, n in parse_params(args)))
        prototype = re.sub(r"\s+\*", " *", prototype)
        self.items.append(Item("function", name, doc_text(pending) if pending else "", self.name,
                               section, conds, ret=ret, params=parse_params(args),
                               prototype=prototype))

    def of_kind(self, kind):
        return [i for i in self.items if i.kind == kind]


def config_options():
    """Options in NurApiConfig.h: [(name, value, enabled, description)]."""
    lines = read(os.path.join(SOURCE_DIR, CONFIG_HEADER)).replace("\r\n", "\n").split("\n")
    options = []
    comment = []
    in_block = False
    for line in lines:
        s = line.strip()
        if in_block:
            comment.append(s.rstrip("*/").strip())
            in_block = "*/" not in s
            continue
        m = re.match(r"(//)?\s*#define\s+(\w+)\s*(.*)$", s)
        if m and not NOT_OPTIONS.match(m.group(2)):
            desc = " ".join(c for c in comment if c and not c.startswith("Copyright"))
            options.append((m.group(2), m.group(3).strip(), not m.group(1), desc))
            comment = []
        elif s.startswith("/*"):
            comment = [s.lstrip("/*").rstrip("*/").strip()]
            in_block = "*/" not in s
        elif s.startswith("//"):
            comment.append(s.lstrip("/").strip())
        elif not s:
            comment = []
    return options


class Api:
    """Everything parsed from the headers."""

    def __init__(self):
        # NurMicroApi.h uses constants of NurProtocol.h, which it includes part way through:
        # parse twice so that the second pass knows every value.
        known = {}
        for _ in range(2):
            self.headers = {name: Header(name, known) for name in HEADERS}
        self.items = [i for h in self.headers.values() for i in h.items]
        self.functions = [i for i in self.headers[API_HEADER].of_kind("function")]
        self.options = config_options()

    def of_kind(self, kind):
        return [i for i in self.items if i.kind == kind]

    def names(self):
        """Every identifier the headers define, for checking names used in the articles."""
        out = set()
        for i in self.items:
            if i.name:
                out.add(i.name)
            for m in getattr(i, "members", []):
                out.add(m.name)
        out.update(o[0] for o in self.options)
        return out


# --- Version -------------------------------------------------------------------------------

def project_version():
    """MAJOR.MINOR.PATCH from NUR_MICRO_API_VERSION_* in NurMicroApi.h, read the same way as
    scripts/version.sh (one '#define NAME <digits>' line per part)."""
    text = read(os.path.join(SOURCE_DIR, API_HEADER)).replace("\r\n", "\n")
    parts = []
    for part in ("MAJOR", "MINOR", "PATCH"):
        m = re.search(r"^#define[ \t]+NUR_MICRO_API_VERSION_%s[ \t]+([0-9]+)[ \t]*$" % part, text, re.M)
        if not m:
            return None
        parts.append(m.group(1))
    return ".".join(parts)


# --- Articles ------------------------------------------------------------------------------

ARTICLE_LINK = re.compile(r"\]\((\d\d-[\w-]+\.md)(?:#([\w-]+))?\)")
API_NAME = re.compile(r"`(?:struct |enum )?((?:NurApi|NUR_)\w*)(?:\(\))?`")


def article_files():
    if not os.path.isdir(ARTICLES_DIR):
        return []
    return sorted(f for f in os.listdir(ARTICLES_DIR) if re.match(r"\d\d-[\w-]+\.md$", f))


def load_articles():
    """{file: (title, markdown)} in file order."""
    out = {}
    for f in article_files():
        md = read(os.path.join(ARTICLES_DIR, f)).replace("\r\n", "\n").strip()
        m = re.match(r"# (.+)", md)
        out[f] = (m.group(1).strip() if m else None, md)
    return out


def strip_code_blocks(md):
    return re.sub(r"^```.*?^```", "", md, flags=re.S | re.M)


# --- Checks --------------------------------------------------------------------------------

def check(api):
    """List of problems; empty when everything is fine."""
    problems = []
    if project_version() is None:
        problems.append("%s: NUR_MICRO_API_VERSION_MAJOR/MINOR/PATCH not found" % API_HEADER)

    function_names = {f.name for f in api.functions}
    for f in api.functions:
        where = "%s: %s()" % (API_HEADER, f.name)
        if not f.doc.text:
            problems.append(where + ": no doc comment")
            continue
        documented = [p[0] for p in f.doc.params]
        declared = [p[1] for p in f.params]
        if documented != declared:
            problems.append(where + ": @param names %s do not match the parameters %s"
                            % (documented, declared))
        for name, text in f.doc.params:
            if not text.strip():
                problems.append(where + ": @param %s has no description" % name)
        if f.ret != "void" and not f.doc.returns:
            problems.append(where + ": no @return")
        if not f.doc.description:
            problems.append(where + ": no description")
        if not f.section:
            problems.append(where + ": not under a '// --- Section ---' marker")

    # Every function and NUR_* name a doc comment mentions must exist (comments copied from
    # the full NurApi name functions and structs this API does not have).
    names = api.names()
    for item in api.items:
        texts = "\n".join([item.doc.text] + [m.doc for m in getattr(item, "members", [])])
        where = "%s: %s %s" % (item.header, item.kind, item.name or "(anonymous)")
        for name in sorted(set(re.findall(r"\b(NurApi\w+)\s*\(", texts))):
            if name not in function_names:
                problems.append("%s mentions %s(), which does not exist" % (where, name))
        for name in sorted(set(re.findall(r"\b(NUR_[A-Z0-9_]*[A-Z0-9])\b(?!\*)", texts))):
            if name not in names:
                problems.append("%s mentions %s, which does not exist" % (where, name))

    articles = load_articles()
    titles = {f: t for f, (t, _) in articles.items()}
    for f, (title, md) in articles.items():
        if not title:
            problems.append("docs/articles/%s: must start with a '# Title' line" % f)
        for target, _anchor in ARTICLE_LINK.findall(md):
            if target not in titles:
                problems.append("docs/articles/%s: link to missing article %s" % (f, target))
        for name in sorted(set(API_NAME.findall(strip_code_blocks(md))) - names):
            problems.append("docs/articles/%s: `%s` is not defined in the headers" % (f, name))
    return problems


# --- Main ----------------------------------------------------------------------------------

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=DEFAULT_OUT, help="output directory")
    ap.add_argument("--check", action="store_true",
                    help="only check doc comments, references, articles and API names")
    args = ap.parse_args(argv)

    api = Api()
    problems = check(api)
    if problems:
        for p in problems:
            print(p, file=sys.stderr)
        print("%d problem(s)" % len(problems), file=sys.stderr)
        return 1
    if args.check:
        print("OK: %d functions, %d articles, version %s"
              % (len(api.functions), len(load_articles()), project_version()))
        return 0
    print("Building the outputs is not implemented yet (Phase 4).", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
