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
import ast
import collections
import operator
import os
import re
import sys
import textwrap

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE_DIR = os.path.join(ROOT, "source")
ARTICLES_DIR = os.path.join(ROOT, "docs", "articles")
DEFAULT_OUT = os.path.join(ROOT, "docs", "output")

API_HEADER = "NurMicroApi.h"
PROTOCOL_HEADER = "NurProtocol.h"
CONFIG_HEADER = "NurApiConfig.h"
# NurMicroApi.h uses constants of NurProtocol.h (it includes it part way through), so parse
# NurProtocol.h first: then every value is known when it is used.
HEADERS = (PROTOCOL_HEADER, API_HEADER)

# #ifdef names that are header guards or language checks, not configuration options.
NON_OPTION_GUARDS = re.compile(r"^!?(_\w*|__cplusplus)$")


# --- Helpers -------------------------------------------------------------------------------

def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def doc_text(comment):
    """Text of a /** ... */ or /**< ... */ comment without the markers and leading '*'."""
    if not comment:
        return ""
    body = re.sub(r"^/\*\*<?|\*/$", "", comment.strip())
    lines = [re.sub(r"^\s*\*(?!/) ?", "", line).rstrip() for line in body.split("\n")]
    return textwrap.dedent("\n".join(lines)).strip("\n")


class Doc:
    """A parsed doc comment: description, @param, @return and @sa."""

    def __init__(self, comment):
        self.text = doc_text(comment)
        self.params = []      # [[name, text]]
        self.returns = ""
        self.see = []         # names as written, e.g. "NurApiFetchTags()", "struct NUR_X"
        desc = []
        current = desc        # where continuation lines go
        for line in self.text.split("\n"):
            m = re.match(r"\s*@(\w+)\s*(.*)$", line)
            if not m:
                if not line.strip() and current is not desc:
                    current = desc
                if current is desc:
                    desc.append(line)
                elif isinstance(current, list):
                    current[1] += " " + line.strip()
                else:
                    self.returns += " " + line.strip()
                continue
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
                current = desc
            elif tag == "fn":  # repeats the declaration
                current = desc
            else:  # @note, @warning, ...: keep the text in the description
                desc.append(rest)
                current = desc
        self.description = "\n".join(desc).strip()

    @property
    def summary(self):
        """First sentence of the description, on one line."""
        para = re.split(r"\n\s*\n", self.description)[0].replace("\n", " ")
        m = re.match(r"(.+?(?<!e\.g)(?<!i\.e)\.)(\s|$)", para)
        return (m.group(1) if m else para).strip()


# --- Header model --------------------------------------------------------------------------

class Item:
    """A function, enum, struct, typedef or define."""

    def __init__(self, kind, name, comment, header, section, conditions, members=(), **fields):
        self.kind = kind
        self.name = name
        self.doc = Doc(comment)
        self.header = header
        self.section = section
        self.conditions = conditions  # e.g. ["CONFIG_GENERIC_READ"], ["!IMPLEMENT_CRC16"]
        self.members = list(members)
        self.__dict__.update(fields)


class Member:
    def __init__(self, name, ctype, comment, value=None, expr=None, in_union=False):
        self.name = name
        self.ctype = ctype
        self.doc = doc_text(comment)
        self.value = value
        self.expr = expr
        self.in_union = in_union


class ParseError(Exception):
    pass


Option = collections.namedtuple("Option", "name value enabled description")

# Comment alternatives shared by the tokenizers: doc block, trailing member doc, other comments.
COMMENTS = r"""
    (?P<trail>/\*\*<.*?\*/)
  | (?P<doc>/\*\*.*?\*/)
  | (?P<comment>/\*.*?\*/|//[^\n]*)
"""

TOKEN = re.compile(r"""
    (?P<line>//[^\n]*)
  | """ + COMMENTS + r"""
  | (?P<pre>\#(?:[^\n\\]|\\.)*)
  | (?P<typedef>typedef\b[^;]*;)
  | (?P<enum>enum\s*(?P<ename>\w*)\s*\{)
  | (?P<struct>struct\s+(?P<sname>\w+)\s*\{)
  | (?P<fwd>struct\s+\w+\s*;)
  | (?P<externc>extern\s*"C"\s*\{)
  | (?P<close>\})
  | (?P<stmt>[^;{}#/]+;)
""", re.S | re.X)

ENUM_TOKEN = re.compile(COMMENTS + r"""
  | (?P<member>(?P<name>[A-Za-z_]\w*)\s*(?:=(?P<expr>(?:[^,/]|/(?![*/]))*))?,?)
  | (?P<skip>\s+|.)
""", re.S | re.X)

STRUCT_TOKEN = re.compile(COMMENTS + r"""
  | (?P<union>(?:union|struct)\s*\{)
  | (?P<uclose>\}\s*(?P<uname>\w*)\s*;)
  | (?P<member>[^;{}/]+;)
  | (?P<skip>\s+|.)
""", re.S | re.X)

WHITESPACE = re.compile(r"\s+")
SECTION = re.compile(r"//\s*---\s*(.+?)\s*-*\s*$")


def strip_copyright(text):
    """Drop the license comment at the top of each file."""
    return re.sub(r"\A\s*/\*.*?Copyright.*?\*/", "", text, count=1, flags=re.S)


# Integer evaluation of the constant expressions in enum values and #defines.
C_NUMBER = re.compile(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\b")
C_CAST = re.compile(r"\(\s*(?:unsigned\s+)?(?:long|int|short|char|u?int\d+_t)\s*\)")
BINARY = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
          ast.Mod: operator.mod, ast.BitOr: operator.or_, ast.BitAnd: operator.and_,
          ast.BitXor: operator.xor, ast.LShift: operator.lshift, ast.RShift: operator.rshift,
          ast.Div: lambda a, b: int(a / b)}  # C division truncates toward zero
UNARY = {ast.USub: operator.neg, ast.UAdd: operator.pos, ast.Invert: operator.invert}


def c_eval(expr, known):
    """Integer value of a simple C constant expression, or None if it cannot be computed."""
    def value(node):
        if isinstance(node, ast.Constant) and isinstance(node.value, int):
            return node.value
        if isinstance(node, ast.Name) and node.id in known:
            return known[node.id]
        if isinstance(node, ast.UnaryOp) and type(node.op) in UNARY:
            return UNARY[type(node.op)](value(node.operand))
        if isinstance(node, ast.BinOp) and type(node.op) in BINARY:
            left, right = value(node.left), value(node.right)
            if isinstance(node.op, ast.LShift) and not 0 <= right < 64:
                raise ValueError("shift out of range")
            return BINARY[type(node.op)](left, right)
        raise ValueError("not a constant expression")
    try:
        return value(ast.parse(C_CAST.sub("", C_NUMBER.sub(r"\1", expr)).strip(), mode="eval").body)
    except (SyntaxError, ValueError, ZeroDivisionError):
        return None


def parse_enum_body(body, known):
    members = []
    pending = None
    next_value = 0
    for m in ENUM_TOKEN.finditer(body):
        kind = m.lastgroup
        if kind == "trail" and members:
            members[-1].doc = doc_text(m.group("trail"))
        elif kind == "doc":
            pending = m.group("doc")
        elif kind == "member":
            expr = (m.group("expr") or "").strip() or None
            value = c_eval(expr, known) if expr else next_value
            members.append(Member(m.group("name"), None, pending, value=value, expr=expr))
            pending = None
            if value is not None:
                known[m.group("name")] = value
            next_value = None if value is None else value + 1
    return members


def parse_struct_body(body):
    members = []
    pending = None
    unions = []  # open nested unions: index in members where each one starts
    for m in STRUCT_TOKEN.finditer(body):
        kind = m.lastgroup
        if kind == "trail" and members:
            members[-1].doc = doc_text(m.group("trail"))
        elif kind == "doc":
            pending = m.group("doc")
        elif kind == "union":
            unions.append(len(members))
        elif kind == "uclose" and unions:
            start = unions.pop()
            if m.group("uname"):  # named union: members are reached through it
                for member in members[start:]:
                    member.name = "%s.%s" % (m.group("uname"), member.name)
        elif kind == "member":
            decl = " ".join(m.group("member").rstrip(";").split())
            mm = re.match(r"(.*?)(\w+)\s*((?:\[[^\]]*\])*)$", decl)
            if mm:
                ctype = c_type(mm.group(1)) + (" " + mm.group(3) if mm.group(3) else "")
                members.append(Member(mm.group(2), ctype.strip(), pending, in_union=bool(unions)))
            pending = None
    return members


def c_type(text):
    """Normalized type: 'struct X*' and 'struct X *' both become 'struct X *'."""
    return re.sub(r"\s*\*", " *", " ".join(text.split())).replace("* *", "**").strip()


def c_decl(ctype, name):
    ctype = c_type(ctype)
    return ctype + name if ctype.endswith("*") else "%s %s" % (ctype, name)


def parse_params(args):
    """[(type, name)] of a C parameter list."""
    out = []
    for a in args.split(","):
        a = " ".join(a.split())
        if not a or a == "void":
            continue
        m = re.match(r"(.*?)(\w+)$", a)
        out.append((c_type(m.group(1)), m.group(2)) if m else (a, ""))
    return out


class Header:
    def __init__(self, name, known):
        self.name = name
        self.raw = read(os.path.join(SOURCE_DIR, name))
        self.text = strip_copyright(self.raw)
        self.items = []
        self.tested = set()  # macros only tested with #ifdef / #if, e.g. NUR_INCLUDE_CONFIG
        self.known = known  # integer values of enum members and defines, shared across headers
        self.parse()

    def line_of(self, pos):
        return self.text.count("\n", 0, pos) + 1

    def braced(self, open_pos):
        """(body, end) of the {...}; declaration starting with the '{' at open_pos."""
        depth = 0
        for i in range(open_pos, len(self.text)):
            if self.text[i] == "{":
                depth += 1
            elif self.text[i] == "}":
                depth -= 1
                if depth == 0:
                    semi = self.text.find(";", i)
                    if semi < 0:
                        break
                    return self.text[open_pos + 1:i], semi + 1
        raise ParseError("%s:%d: unbalanced braces" % (self.name, self.line_of(open_pos)))

    def parse(self):
        text = self.text
        pos = 0
        pending = None   # doc comment waiting for its declaration
        section = None
        stack = []       # conditions of the enclosing #if blocks
        while pos < len(text):
            ws = WHITESPACE.match(text, pos)
            if ws:
                if pending and ws.group().count("\n") > 1:
                    pending = None  # a blank line detaches a doc comment from what follows
                pos = ws.end()
                continue
            m = TOKEN.match(text, pos)
            if not m:  # something the grammar does not know: skip the line
                nl = text.find("\n", pos)
                pos = len(text) if nl < 0 else nl + 1
                pending = None
                continue
            kind = m.lastgroup
            pos = m.end()
            conds = [c for c in stack if not NON_OPTION_GUARDS.match(c)]
            if kind == "doc":
                pending = m.group("doc")
                continue
            if kind in ("comment", "trail"):
                continue
            if kind == "line":
                sm = SECTION.match(m.group("line"))
                if sm:
                    section = sm.group(1)
                    pending = None
                continue
            if kind == "pre":
                self.preprocessor(m.group("pre"), stack, pending, section, conds)
            elif kind == "typedef":
                decl = " ".join(m.group("typedef").split())
                fm = re.search(r"\(\s*\*\s*(\w+)\s*\)", decl)
                name = fm.group(1) if fm else re.findall(r"(\w+)\s*;$", decl)[0]
                self.items.append(Item("typedef", name, pending, self.name, section, conds, decl=decl))
            elif kind == "enum":
                body, pos = self.braced(m.end() - 1)
                self.items.append(Item("enum", m.group("ename") or None, pending, self.name, section,
                                       conds, members=parse_enum_body(body, self.known)))
            elif kind == "struct":
                body, pos = self.braced(m.end() - 1)
                self.items.append(Item("struct", m.group("sname"), pending, self.name, section,
                                       conds, members=parse_struct_body(body)))
            elif kind == "stmt":
                self.statement(m.group("stmt"), pending, section, conds)
            pending = None

    def preprocessor(self, line, stack, pending, section, conds):
        m = re.match(r"#\s*(\w+)\s*(.*)", re.sub(r"\\\n", " ", line), re.S)
        if not m:
            return
        directive, rest = m.group(1), re.sub(r"/\*.*?\*/|//.*", "", m.group(2), flags=re.S).strip()
        if directive in ("ifdef", "ifndef", "if", "elif"):
            self.tested.update(n for n in re.findall(r"[A-Za-z_]\w*", rest) if n != "defined")
        if directive == "ifdef":
            stack.append(rest)
        elif directive == "ifndef":
            stack.append("!" + rest)
        elif directive == "if":
            stack.append(rest)
        elif directive == "elif" and stack:
            stack[-1] = rest
        elif directive == "else" and stack:
            top = stack[-1]
            if re.match(r"!\w+$", top):
                stack[-1] = top[1:]
            elif re.match(r"\w+$", top):
                stack[-1] = "!" + top
            else:
                stack[-1] = "!(%s)" % top
        elif directive == "endif" and stack:
            stack.pop()
        elif directive == "define":
            dm = re.match(r"(\w+)(\([^)]*\))?\s*(.*)", m.group(2), re.S)
            name, params, value = dm.groups()
            trail = re.search(r"/\*\*<.*?\*/", value, re.S)
            value = re.sub(r"/\*.*?\*/|//.*", "", value, flags=re.S).strip()
            number = c_eval(value, self.known) if value and not params else None
            if number is not None:
                self.known[name] = number
            self.items.append(Item("define", name, trail.group(0) if trail else pending, self.name,
                                   section, conds, value=value, number=number, params=params))

    def statement(self, stmt, pending, section, conds):
        decl = " ".join(stmt.split())
        m = (re.match(r"(?:NUR_API\s+)?(?:extern\s+)?(.*?)\bNURAPICONV\s+(NurApi\w+)\s*\((.*)\)\s*;$", decl)
             or re.match(r"extern\s+(.*?)\b(NurCRC16)\s*\((.*)\)\s*;$", decl))
        if not m:
            return
        ret, name, params = c_type(m.group(1)), m.group(2), parse_params(m.group(3))
        prototype = "%s(%s);" % (c_decl(ret, name), ", ".join(c_decl(t, n) for t, n in params))
        self.items.append(Item("function", name, pending, self.name, section, conds,
                               ret=ret, params=params, prototype=prototype))


def config_options():
    """Options of NurApiConfig.h, including the commented-out ones."""
    options = []
    comment = []
    in_block = False
    for line in read(os.path.join(SOURCE_DIR, CONFIG_HEADER)).split("\n"):
        s = line.strip()
        if in_block:
            in_block = "*/" not in s
            comment.append(re.sub(r"\*/.*", "", s).strip())
            continue
        m = re.match(r"(//)?\s*#define\s+(\w+)\s*(.*)$", s)
        if m and not NON_OPTION_GUARDS.match(m.group(2)):
            desc = " ".join(c for c in comment if c and "Copyright" not in c)
            options.append(Option(m.group(2), m.group(3).strip(), not m.group(1), desc))
            comment = []
        elif s.startswith("/*"):
            in_block = "*/" not in s
            comment = [re.sub(r"^/\*+|\*/.*$", "", s).strip()]
        elif s.startswith("//"):
            comment.append(s[2:].strip())
        elif not s:
            comment = []
    return options


def project_version(header_text):
    """MAJOR.MINOR.PATCH from NUR_MICRO_API_VERSION_*, read the same way as scripts/version.sh
    (one '#define NAME <digits>' line per part), or None if a part is missing."""
    parts = [re.search(r"^#define[ \t]+NUR_MICRO_API_VERSION_%s[ \t]+([0-9]+)[ \t]*$" % p,
                       header_text, re.M) for p in ("MAJOR", "MINOR", "PATCH")]
    return ".".join(p.group(1) for p in parts) if all(parts) else None


# --- Articles ------------------------------------------------------------------------------

Article = collections.namedtuple("Article", "file title markdown")

ARTICLE_LINK = re.compile(r"\]\((?!https?:|#)([^)#\s]+\.md)(?:#([\w-]+))?\)")
ARTICLE_FILE = re.compile(r"\d\d-[\w-]+\.md$")
# API names an article writes in backticks: functions, NUR_* names, the handle's flag macros
# and the configuration options.
API_NAME = re.compile(r"`(?:struct |enum )?((?:NurApi\w+|NurCRC16|NUR_\w*[A-Za-z0-9]"
                      r"|(?:RW|PACKET_FLAG|XPC|HAVE|CONFIG|IMPLEMENT|DEF)_\w*[A-Za-z0-9]))(?:\(\))?`")


def load_articles():
    if not os.path.isdir(ARTICLES_DIR):
        return []
    out = []
    for f in sorted(os.listdir(ARTICLES_DIR)):
        if ARTICLE_FILE.match(f):
            md = read(os.path.join(ARTICLES_DIR, f)).strip()
            m = re.match(r"# (.+)", md)
            out.append(Article(f, m.group(1).strip() if m else None, md))
    return out


def strip_code_blocks(md):
    return re.sub(r"^```.*?^```", "", md, flags=re.S | re.M)


def slug(text):
    """GitHub-style heading anchor (also implemented in docs/viewer.html)."""
    text = text.strip().lower().replace("`", "")
    text = re.sub(r"[^\w\- ]", "", text)
    return text.replace(" ", "-")


def heading_slugs(md):
    return {slug(h) for h in re.findall(r"^#{1,6} (.+)$", strip_code_blocks(md), re.M)}


# --- API -----------------------------------------------------------------------------------

class Api:
    """Everything parsed from the headers and the articles."""

    def __init__(self):
        known = {}
        self.headers = {name: Header(name, known) for name in HEADERS}
        self.items = [i for name in HEADERS for i in self.headers[name].items]
        self.functions = [i for i in self.headers[API_HEADER].items if i.kind == "function"]
        self.options = config_options()
        self.version = project_version(self.headers[API_HEADER].raw)
        self.articles = load_articles()

    def of_kind(self, kind):
        return [i for i in self.items if i.kind == kind]

    def names(self):
        """Every identifier the headers define."""
        out = {o.name for o in self.options}
        for h in self.headers.values():
            out |= h.tested
        # CMake cache variables, e.g. NUR_CONFIG_HEADER
        out |= set(re.findall(r"^\s*(?:set|option)\((\w+)", read(os.path.join(ROOT, "CMakeLists.txt")), re.M))
        for i in self.items:
            if i.name:
                out.add(i.name)
            out.update(m.name for m in i.members)
        return out


# --- Checks --------------------------------------------------------------------------------

def check(api):
    """List of problems; empty when everything is fine."""
    problems = []
    if api.version is None:
        problems.append("%s: NUR_MICRO_API_VERSION_MAJOR/MINOR/PATCH not found" % API_HEADER)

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
        problems += [where + ": @param %s has no description" % n for n, t in f.doc.params if not t.strip()]
        if f.ret != "void" and not f.doc.returns:
            problems.append(where + ": no @return")
        if not f.doc.description:
            problems.append(where + ": no description")
        if not f.section:
            problems.append(where + ": not under a '// --- Section ---' marker")

    # Every name a doc comment mentions must exist: comments copied from the full NurApi
    # name functions and structs this API does not have.
    names = api.names()
    for item in api.items:
        texts = "\n".join([item.doc.text] + [m.doc for m in item.members])
        mentioned = set(re.findall(r"\b(NurApi\w+)\s*\(", texts))
        mentioned |= set(re.findall(r"\b(NUR_\w*[A-Za-z0-9])\b(?!\*)", texts))
        mentioned |= {re.sub(r"^(?:struct|enum)\s+|\(\)$", "", s) for s in item.doc.see}
        for name in sorted(mentioned - names):
            problems.append("%s: %s %s mentions %s, which does not exist"
                            % (item.header, item.kind, item.name or "(anonymous)", name))

    files = {a.file for a in api.articles}
    anchors = {a.file: heading_slugs(a.markdown) for a in api.articles}
    for a in api.articles:
        where = "docs/articles/%s" % a.file
        if not a.title:
            problems.append(where + ": must start with a '# Title' line")
        for target, anchor in ARTICLE_LINK.findall(a.markdown):
            if not ARTICLE_FILE.match(target) or target not in files:
                problems.append(where + ": link to %s is not an article (use NN-name.md)" % target)
            elif anchor and anchor not in anchors[target]:
                problems.append(where + ": %s has no heading for #%s" % (target, anchor))
        for name in sorted(set(API_NAME.findall(strip_code_blocks(a.markdown))) - names):
            problems.append(where + ": `%s` is not defined in the headers" % name)
    return problems


# --- Main ----------------------------------------------------------------------------------

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=DEFAULT_OUT, help="output directory")
    ap.add_argument("--check", action="store_true",
                    help="only check doc comments, references, articles and API names")
    args = ap.parse_args(argv)

    try:
        api = Api()
    except ParseError as e:
        print(e, file=sys.stderr)
        return 1
    problems = check(api)
    if problems:
        print("\n".join(problems), file=sys.stderr)
        print("%d problem(s)" % len(problems), file=sys.stderr)
        return 1
    if args.check:
        print("OK: %d functions, %d articles, version %s"
              % (len(api.functions), len(api.articles), api.version))
        return 0
    print("Building the outputs is not implemented yet (Phase 4).", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
