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
import datetime
import hashlib
import html
import operator
import os
import re
import shutil
import sys
import textwrap

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE_DIR = os.path.join(ROOT, "source")
ARTICLES_DIR = os.path.join(ROOT, "docs", "articles")
DEFAULT_OUT = os.path.join(ROOT, "docs", "output")
VIEWER_SRC = os.path.join(ROOT, "docs", "viewer.html")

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

    # Structures a caller fills in or reads must be documented: those of the public functions'
    # parameters and of the response union, and the structures they contain.
    structs = {s.name: s for s in api.of_kind("struct")}
    todo = [t for f in api.functions for t, _ in f.params]
    todo += [s for t in api.of_kind("typedef") for s in re.findall(r"struct (\w+)", t.decl)]
    todo += [m.ctype for m in structs["NUR_CMD_RESP"].members if "no function" not in m.doc]
    seen = {"NUR_CMD_RESP"}  # its members are filtered above
    if not structs["NUR_CMD_RESP"].doc.text:
        problems.append("%s: struct NUR_CMD_RESP has no doc comment" % PROTOCOL_HEADER)
    while todo:
        name = re.sub(r"^struct\s+|\s*[*\[].*$", "", todo.pop())
        if name in seen or name not in structs:
            continue
        seen.add(name)
        if not structs[name].doc.text:
            problems.append("%s: struct %s has no doc comment" % (structs[name].header, name))
        todo += [m.ctype for m in structs[name].members]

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


# --- API reference rendering ---------------------------------------------------------------

def code(text):
    return "`%s`" % text


def cell(text):
    """Text for a Markdown table cell."""
    return " ".join(str(text).split()).replace("|", "\\|")


def table(headers, rows):
    out = ["| " + " | ".join(headers) + " |", "|" + " --- |" * len(headers)]
    out += ["| " + " | ".join(cell(c) for c in row) + " |" for row in rows]
    return "\n".join(out)


def condition_text(conditions):
    parts = []
    for c in conditions:
        if re.match(r"!\w+$", c):
            parts.append("%s is not defined" % code(c[1:]))
        elif re.match(r"\w+$", c):
            parts.append("%s is defined" % code(c))
        else:
            parts.append(code("#if " + c))
    return "Available when " + " and ".join(parts) + "." if parts else ""


def value_text(member):
    """Enum member value: hex for bit flags and large values, decimal otherwise."""
    if member.value is None:
        return code(member.expr or "?")
    expr = member.expr or ""
    if member.value >= 0 and ("<<" in expr or "0x" in expr.lower() or member.value >= 256):
        return code("0x%X" % member.value)
    return code(member.value)


class Linker:
    """Turns API names in doc comment text into Markdown code spans and links."""

    NAME = re.compile(r"""
        (?P<tagged>\b(?:struct|enum)\s+(?P<tname>NUR_\w+))
      | (?P<func>\b(?:NurApi\w+|NurCRC16)(?:\(\))?)
      | (?P<expr>\bh(?:Nur)?Api->[\w>.\[\]-]*\w)
      | (?P<caps>\b[A-Z][A-Z0-9]*(?:_[A-Za-z0-9]*)+\*?)
      | (?P<quoted>'[A-Z]')
    """, re.X)

    def __init__(self, anchors):
        self.anchors = anchors   # name -> anchor of its reference heading

    def link(self, name, label):
        anchor = self.anchors.get(name)
        return "[%s](#%s)" % (code(label), anchor) if anchor else code(label)

    def __call__(self, text):
        def repl(m):
            if m.group("tagged"):
                return self.link(m.group("tname"), " ".join(m.group("tagged").split()))
            if m.group("func"):
                name = m.group("func").rstrip("()")
                if name not in self.anchors:  # e.g. NurApiFetchTagz: leave as text
                    return m.group(0)
                return self.link(name, name + "()")
            if m.group("caps"):
                return self.link(m.group("caps"), m.group("caps"))
            return code(m.group(0))
        text = re.sub(r"@sa\s+", "See also: ", text)  # inline @sa in member comments
        # Join wrapped comment lines into paragraphs.
        paras = [" ".join(p.split()) for p in re.split(r"\n\s*\n", text) if p.strip()]
        return "\n\n".join(self.NAME.sub(repl, p) for p in paras)


SECTION_TITLE = "Functions: %s"


def reference_anchors(api):
    """Anchors of the reference headings (slug of the heading text)."""
    anchors = {}
    for f in api.functions:
        anchors[f.name] = slug(code(f.name + "()"))
    for s in reference_structs(api) + [api_handle(api)]:
        anchors[s.name] = slug(code("struct " + s.name))
    for e in reference_enums(api):
        if e.name:
            anchors[e.name] = slug(code("enum " + e.name))
    for t in api.of_kind("typedef"):
        anchors[t.name] = slug(code(t.name))
    return anchors


def api_handle(api):
    return next(s for s in api.of_kind("struct") if s.name == "NUR_API_HANDLE")


def reference_structs(api):
    """Documented structs, except the handle, which has its own page."""
    return [s for s in api.of_kind("struct") if s.doc.text and s.name != "NUR_API_HANDLE"]


def reference_enums(api):
    """Documented enums of the API header that this API uses (the protocol header's enums are
    command codes, rendered separately)."""
    return [e for e in api.of_kind("enum")
            if e.doc.text and e.header == API_HEADER and "Not used by NurMicroApi" not in e.doc.text]


def render_function(f, link):
    out = ["#### %s" % code(f.name + "()"), "", "```c\n%s\n```" % f.prototype, ""]
    if f.conditions:
        out += [condition_text(f.conditions), ""]
    out += [link(f.doc.description), ""]
    if f.doc.params:
        rows = [(code(c_decl(t, n)), link(text)) for (t, n), (_, text) in zip(f.params, f.doc.params)]
        out += [table(("Parameter", "Description"), rows), ""]
    if f.doc.returns:
        out += ["**Returns:** " + link(f.doc.returns), ""]
    if f.doc.see:
        out += ["**See also:** " + ", ".join(link(s) for s in f.doc.see), ""]
    return out


def render_doc(doc, link):
    """Description and @sa of a struct, enum or typedef."""
    out = [link(doc.description), ""]
    if doc.see:
        out += ["**See also:** " + ", ".join(link(s) for s in doc.see), ""]
    return out


def render_struct(s, link):
    out = ["#### %s" % code("struct " + s.name), ""]
    if s.conditions:
        out += [condition_text(s.conditions), ""]
    out += render_doc(s.doc, link)
    rows = [(code(m.name) + (" (union)" if m.in_union else ""), code(m.ctype), link(m.doc))
            for m in s.members]
    out += [table(("Member", "Type", "Description"), rows), ""]
    return out


def render_enum(e, link, title=None):
    out = ["#### %s" % (title or code("enum " + e.name)), ""] + render_doc(e.doc, link)
    rows = [(code(m.name), value_text(m), link(m.doc)) for m in e.members]
    if any(m.doc for m in e.members):
        out += [table(("Name", "Value", "Description"), rows), ""]
    else:
        out += [table(("Name", "Value"), [r[:2] for r in rows]), ""]
    return out


def render_api(api):
    sections = collections.OrderedDict()
    for f in api.functions:
        sections.setdefault(f.section, []).append(f)
    link = Linker(reference_anchors(api))

    out = ["## API Reference", "",
           "Generated from the headers in `source/`: every public function, the handle, the "
           "documented structures, enums, error codes, constants and configuration options.", ""]

    out += ["### Function summary", ""]
    for section, funcs in sections.items():
        out += ["#### %s" % section, ""]
        out += [table(("Function", "Description"),
                      [(link(f.name + "()"), link(f.doc.summary)) for f in funcs]), ""]

    for section, funcs in sections.items():
        out += ["### " + SECTION_TITLE % section, ""]
        for f in funcs:
            out += render_function(f, link)

    out += ["### Handle and callbacks", "",
            "The application provides the transport functions and the buffers in the handle; "
            "see [Porting](#porting).", ""]
    out += render_struct(api_handle(api), link)
    for t in api.of_kind("typedef"):
        out += ["#### %s" % code(t.name), "", "```c\n%s\n```" % t.decl, ""] + render_doc(t.doc, link)

    out += ["### Structures", "",
            "Parameter and response structures. They are packed to match the protocol "
            "byte for byte; see [Memory and Buffers](#memory-and-buffers).", ""]
    for s in reference_structs(api):
        out += render_struct(s, link)

    enums = reference_enums(api)
    out += ["### Enums", ""]
    for e in enums:
        if e.name != "NUR_ERRORCODES":
            out += render_enum(e, link)

    out += ["### Error codes", "",
            "Every function returns `NUR_SUCCESS` or one of these codes; see "
            "[Error Handling](#error-handling).", ""]
    out += render_enum(next(e for e in enums if e.name == "NUR_ERRORCODES"), link)

    out += ["### Command and notification codes", "",
            "Command codes for `NurApiXchPacket()`, and the codes of notifications in "
            "`hApi->resp->cmd` (see [Notifications](#notifications)).", ""]
    for e in api.of_kind("enum"):
        if e.header == PROTOCOL_HEADER and e.name is None and e.doc.text:
            out += render_enum(e, link, title=e.doc.summary.rstrip("."))

    out += ["### Constants", "", "Documented `#define` constants of the headers.", ""]
    rows = []
    for d in api.of_kind("define"):
        if d.doc.text and not d.params:
            value = code(d.value) if d.value else ""
            if d.number is not None and d.value and d.value.strip("()") != str(d.number):
                value += " = %d" % d.number
            rows.append((code(d.name), value, link(d.doc.text)))
    out += [table(("Name", "Value", "Description"), rows), ""]

    out += ["### Configuration options", "",
            "Options of `source/NurApiConfig.h`. Change them in your own header passed in "
            "`NUR_INCLUDE_CONFIG`; see [Build Configuration](#build-configuration).", ""]
    rows = [(code(o.name), code(o.value) if o.value else ("defined" if o.enabled else "not defined"),
             link(o.description)) for o in api.options]
    out += [table(("Option", "Default", "Description"), rows), ""]
    return out


# --- Guide and the single-file reference ---------------------------------------------------

def demote_headings(md, by):
    out, fence = [], False
    for line in md.split("\n"):
        if line.lstrip().startswith("```"):
            fence = not fence
        m = None if fence else re.match(r"^(#{1,6}) ", line)
        out.append("#" * min(6, len(m.group(1)) + by) + line[len(m.group(1)):] if m else line)
    return "\n".join(out)


def heading_ids(lines):
    """[(line index, id)] for every heading, with the viewer's -1, -2 suffixes for repeats."""
    out, counts, fence = [], {}, False
    for i, line in enumerate(lines):
        if line.lstrip().startswith("```"):
            fence = not fence
            continue
        m = None if fence else re.match(r"^#{1,6} (.+)$", line)
        if m:
            base = slug(m.group(1))
            n = counts.get(base, 0)
            counts[base] = n + 1
            out.append((i, "%s-%d" % (base, n) if n else base))
    return out


API_MD = "nurmicroapi.api.md"
REPO_URL = "https://github.com/NordicID/nur_nurapi_micro"
PAGES_URL = "https://nordicid.github.io/nur_nurapi_micro"


def build_api_md(api, timestamp):
    header = [
        "# NurMicroApi Reference", "",
        "> Generated: %s  " % timestamp,
        "> Library version: `%s`  " % api.version,
        "> Source: %s" % REPO_URL, "",
        "Single-file reference for NurMicroApi, the C API for Nordic ID NUR UHF RFID modules on "
        "microcontrollers and other small devices. The **Guide** explains concepts and workflows "
        "with examples; the **API Reference** lists every public function, structure, enum, error "
        "code and build option, generated from the headers. Headings are predictable: search for "
        "``#### `NurApiInventory()` ``, ``#### `struct NUR_API_HANDLE` ``, ``#### `enum NUR_BANK` `` "
        "or a constant name such as `NUR_ERROR_NO_TAG`.", "",
        "## Guide", ""]
    anchors = reference_anchors(api)
    starts = []  # (file, first line index of the article in the guide)
    guide = []
    for a in api.articles:
        starts.append((a.file, len(header) + len(guide)))
        md = demote_headings(a.markdown, 2)
        # Headings keep plain text so that their anchors stay predictable.
        guide += [line if line.startswith("#") else link_api_names(line, anchors)
                  for line in md.split("\n")] + [""]
    lines = header + guide + "\n".join(render_api(api)).split("\n")

    # Rewrite article links to the anchors the headings get in this one file.
    ids = heading_ids(lines)
    bounds = starts + [(None, len(header) + len(guide))]
    local = {}  # (file, slug inside the article) -> id in the whole file
    for (f, start), (_, end) in zip(bounds, bounds[1:]):
        for i, hid in ids:
            if start <= i < end:
                key = (f, slug(re.match(r"^#+ (.+)$", lines[i]).group(1)))
                local.setdefault(key, hid)
                local.setdefault((f, ""), hid)  # the article title
    text = "\n".join(lines)
    text = ARTICLE_LINK.sub(lambda m: "](#%s)" % local[(m.group(1), m.group(2) or "")], text)
    text = re.sub(r"\n{3,}", "\n\n", text).strip() + "\n"
    return text, {hid for _, hid in ids}


def broken_anchors(md, ids):
    """In-page links (#x) without a matching heading."""
    return sorted({a for a in re.findall(r"\]\(#([^)]+)\)", strip_code_blocks(md)) if a not in ids})


def link_api_names(md, anchors):
    """Link backticked API names in the guide to their reference headings."""
    def repl(m):
        name = re.sub(r"^(?:struct|enum) |\(\)$", "", m.group(1))
        return "[%s](#%s)" % (m.group(0), anchors[name]) if name in anchors else m.group(0)
    return re.sub(r"(?<!\[)`((?:struct |enum )?(?:NurApi\w+|NurCRC16|NUR_\w+)(?:\(\))?)`(?!\]\()", repl, md)


# --- llms.txt and index.html ---------------------------------------------------------------

def build_llms_txt(api):
    sections = collections.OrderedDict()
    for f in api.functions:
        sections.setdefault(f.section, []).append("- `%s` - %s" % (f.prototype, f.doc.summary))
    functions = "\n\n".join("### %s\n\n%s" % (s, "\n".join(lines)) for s, lines in sections.items())
    return """# NurMicroApi

> C API for Nordic ID NUR UHF RFID modules on microcontrollers and other small devices. v{version}
> Plain C99: no OS, no heap, no C library needed. The application provides the serial link and two buffers.

Full single-file reference (guide + API + constants): {pages}/{api_md}

## Integrate

- Compile `source/NurMicroApi.c` with `source/` on the include path, or `add_subdirectory()` this
  repository in CMake and link the `nurmicroapi` target.
- Options: your own header passed as `-DNUR_INCLUDE_CONFIG=my_config.h` to the library AND the
  application (see `source/NurApiConfig.h`).

## Minimal use

```c
#include "NurMicroApi.h"

static uint8_t rxBuf[512], txBuf[128];
static struct NUR_API_HANDLE api;

/* Read: return NUR_SUCCESS with *bytesRead > 0, or wait ~1 ms and return NUR_ERROR_TR_TIMEOUT
   with *bytesRead = 0 (the API counts timeouts in read calls). Write: send all bytes. */
static int uart_read(struct NUR_API_HANDLE *h, uint8_t *buf, uint32_t len, uint32_t *bytesRead);
static int uart_write(struct NUR_API_HANDLE *h, uint8_t *buf, uint32_t len, uint32_t *bytesWritten);

static int on_tag(struct NUR_API_HANDLE *h, struct NUR_IDBUFFER_ENTRY *tag)
{{
    /* tag->epcData (tag->epcLen bytes), tag->rssi, tag->antennaId; valid only here */
    return NUR_SUCCESS;
}}

int read_tags(void)
{{
    struct NUR_API_HANDLE *h = &api;
    int rc, n, count;

    h->TransportReadDataFunction = uart_read;
    h->TransportWriteDataFunction = uart_write;
    h->RxBuffer = rxBuf; h->RxBufferLen = sizeof(rxBuf);
    h->TxBuffer = txBuf; h->TxBufferLen = sizeof(txBuf);

    while (NurApiPing(h) != NUR_SUCCESS) {{ }}
    NurApiClearTags(h);
    rc = NurApiInventory(h, NULL);
    if (rc == NUR_ERROR_NO_TAG) return NUR_SUCCESS;
    if (rc != NUR_SUCCESS) return rc;
    count = h->resp->inventory.numTagsMem;
    for (n = 0; n < count && rc == NUR_SUCCESS; n++)
        rc = NurApiFetchTagAt(h, 1, n, on_tag);
    return rc;
}}
```

## Key rules

- Every function returns `NUR_SUCCESS` (0) or a `NUR_ERROR_*` code; use the names, not numbers.
- Results are in `hApi->resp` (a union in the RX buffer); the next call overwrites it.
- `NUR_ERROR_NO_TAG` from an inventory means an empty field, not a failure.
- The TX buffer is not bounds-checked: size it for the largest command sent. The RX buffer must
  hold the largest response; `NurApiFetchTagAt()` needs room for one tag only.
- Not re-entrant: one call at a time, from one task. Never call NurApi functions from callbacks.
- Setup changes are volatile until `NurApiStoreCurrentSetup()`.
- Tag access: singulate with `RW_SBP` and a `NUR_SINGULATIONBLOCK` (EPC bank, bit address 32,
  mask = EPC); addresses of reads and writes are in 16-bit words.
- Irreversible: lock with `NUR_LOCK_PERMALOCK`/`NUR_LOCK_PERMAWRITE`, `NurApiKillTag()`,
  `NurApiPermalock()` with lock set, and `NurApiProgramBootloader()`.

## Functions

{functions}

## Docs

- [{api_md}]({pages}/{api_md}): guide + API reference
- [Viewer]({pages}/viewer.html): browsable version
- [Source]({repo}) and [examples]({repo}/tree/master/examples)
""".format(version=api.version, pages=PAGES_URL, api_md=API_MD, repo=REPO_URL, functions=functions)


INDEX_HTML = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>NurMicroApi Documentation</title>
<meta name="description" content="Developer documentation for NurMicroApi, a C API for Nordic ID NUR UHF RFID modules on microcontrollers.">
<link rel="alternate" type="text/markdown" href="{api_md}" title="NurMicroApi reference (Markdown)">
<style>
  :root {{
    --navy: #012169; --navy-hover: #324C86; --accent: #012169; --accent-tint: #DCE9F4;
    --bg: #f4f5f7; --surface: #ffffff; --border: #e2e4e9; --border-strong: #d0d2d8;
    --text: #1a1a2e; --text-2: #5a5f72; --muted: #8b8fa3; --code-bg: #eef0f4;
  }}
  @media (prefers-color-scheme: dark) {{
    :root {{
      --accent: #8fb0e8; --accent-tint: #1c2a47;
      --bg: #0f1420; --surface: #171d2b; --border: #273046; --border-strong: #34405a;
      --text: #e6e9f0; --text-2: #aab1c3; --muted: #7d859a; --code-bg: #1f2737;
    }}
  }}
  *, *::before, *::after {{ box-sizing: border-box; }}
  body {{
    margin: 0; background: var(--bg); color: var(--text); line-height: 1.6;
    font-family: "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif; font-size: 15px;
  }}
  code, pre {{ font-family: "Cascadia Code", Consolas, Menlo, "Liberation Mono", monospace; font-size: 13px; }}
  code {{ background: var(--code-bg); padding: 1px 5px; border-radius: 4px; }}
  a {{ color: var(--accent); }}
  .topbar {{
    background: var(--navy); color: #fff; height: 56px; padding: 0 16px;
    display: flex; align-items: center; gap: 12px;
  }}
  .topbar .logo {{ font-weight: 700; font-size: 16px; flex: 1; }}
  .topbar .logo span {{ font-weight: 400; opacity: .75; margin-left: 6px; font-size: 13px; }}
  .topbar a {{ color: #fff; text-decoration: none; font-size: 13px; padding: 6px 12px;
    border: 1px solid rgba(255,255,255,.35); border-radius: 6px; }}
  .topbar a:hover {{ background: var(--navy-hover); }}
  .container {{ max-width: 860px; margin: 32px auto; padding: 0 16px; }}
  h1 {{ font-size: 26px; margin: 0 0 6px; }}
  h2 {{ font-size: 17px; margin: 0 0 12px; }}
  .subtitle {{ color: var(--text-2); margin: 0 0 24px; }}
  .grid {{ display: grid; grid-template-columns: repeat(auto-fill, minmax(240px, 1fr)); gap: 12px; }}
  .card-row {{
    display: flex; background: var(--surface); border: 1px solid var(--border);
    border-top: 3px solid var(--navy); border-radius: 8px; overflow: hidden;
  }}
  .card-row:hover {{ border-color: var(--border-strong); border-top-color: var(--accent); }}
  .card {{ flex: 1; min-width: 0; padding: 14px 16px; text-decoration: none; color: var(--text); }}
  .card:hover {{ background: var(--accent-tint); }}
  .card-title {{ font-weight: 600; }}
  .card-file {{ font-size: 13px; color: var(--muted); }}
  .dl-btn {{
    width: 48px; display: flex; align-items: center; justify-content: center;
    border-left: 1px solid var(--border); color: var(--text-2); text-decoration: none; font-size: 18px;
  }}
  .dl-btn:hover {{ background: var(--navy); color: #fff; }}
  .panel {{
    margin-top: 24px; padding: 20px; background: var(--surface);
    border: 1px solid var(--border); border-radius: 8px;
  }}
  .panel p {{ margin: 0 0 10px; color: var(--text-2); }}
  pre {{
    margin: 0; padding: 12px 14px; background: var(--code-bg); border-radius: 6px;
    overflow-x: auto; line-height: 1.5;
  }}
  pre code {{ background: none; padding: 0; }}
  table {{ width: 100%; border-collapse: collapse; }}
  td {{ padding: 8px 10px; vertical-align: top; border-top: 1px solid var(--border); }}
  tr:first-child td {{ border-top: none; }}
  td:first-child {{ font-weight: 600; white-space: nowrap; }}
  td:last-child {{ color: var(--text-2); }}
  .foot {{ margin-top: 24px; font-size: 12px; color: var(--muted); }}
  @media (max-width: 600px) {{
    td {{ display: block; padding: 4px 0; border-top: none; }}
    tr {{ display: block; padding: 8px 0; border-top: 1px solid var(--border); }}
    tr:first-child {{ border-top: none; }}
  }}
</style>
</head>
<body>
  <div class="topbar">
    <div class="logo">NurMicroApi<span>v{version}</span></div>
    <a href="{repo}">GitHub</a>
  </div>
  <div class="container">
    <h1>Developer documentation</h1>
    <p class="subtitle">C API for Nordic ID NUR UHF RFID modules on microcontrollers and other small devices.
      One self-contained Markdown reference, readable in the viewer or by AI coding assistants.</p>
    <div class="grid">
      <div class="card-row">
        <a class="card" href="viewer.html?doc={api_md}&amp;v={h_api}">
          <div class="card-title">Guide and API reference</div>
          <div class="card-file">{api_md}</div>
        </a>
        <a class="dl-btn" href="{api_md}?v={h_api}" download title="Download Markdown">&#x2B07;</a>
      </div>
      <div class="card-row">
        <a class="card" href="llms.txt?v={h_llms}">
          <div class="card-title">Agent manifest</div>
          <div class="card-file">llms.txt</div>
        </a>
        <a class="dl-btn" href="llms.txt?v={h_llms}" download title="Download">&#x2B07;</a>
      </div>
    </div>

    <div class="panel">
      <h2>Integrate</h2>
      <p>Compile <code>source/NurMicroApi.c</code> with <code>source/</code> on the include path, or with CMake:</p>
      <pre><code>add_subdirectory(nur_nurapi_micro)
target_link_libraries(my_app PRIVATE nurmicroapi)</code></pre>
      <p style="margin-top:10px">Provide two transport functions and two buffers in <code>struct NUR_API_HANDLE</code>;
        see <a href="viewer.html?doc={api_md}&amp;v={h_api}#porting">Porting</a>.
        <a href="{repo}/releases">Releases</a> include the sources and sample programs for Windows and Linux;
        <a href="{repo}/tree/master/examples">examples/</a> has one sample per use case and a bare-metal MCU template.</p>
    </div>

    <div class="panel">
      <h2>Using these docs with AI assistants</h2>
      <p><code>{api_md}</code> is a single Markdown file designed for direct ingestion by LLM-based coding assistants.</p>
      <table>
        <tr><td>Claude Code</td><td>Ask it to fetch <code>{pages}/{api_md}</code>, or add that URL to your project's <code>CLAUDE.md</code> / <code>AGENTS.md</code>.</td></tr>
        <tr><td>GitHub Copilot</td><td>Type <code>#fetch {pages}/{api_md}</code> in chat, or add the URL to <code>.github/copilot-instructions.md</code>.</td></tr>
        <tr><td>Cursor / Windsurf</td><td>Download <code>{api_md}</code> into your project and reference it with <code>@file</code> / <code>@docs</code>.</td></tr>
        <tr><td>Chat assistants</td><td>Upload the file or paste the URL.</td></tr>
      </table>
      <p style="margin:10px 0 0"><a href="llms.txt">llms.txt</a> is a short manifest for agent discovery.</p>
    </div>
    <p class="foot">Generated {timestamp}</p>
  </div>
</body>
</html>
"""


def content_hash(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()[:8]


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("  %s (%.1f KB)" % (os.path.relpath(path, ROOT), len(text.encode("utf-8")) / 1024))


def build(api, out_dir):
    """Write the outputs; returns a list of problems found in the generated reference."""
    timestamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    api_md, ids = build_api_md(api, timestamp)
    broken = broken_anchors(api_md, ids)
    if broken:
        return ["%s: links to missing headings: %s" % (API_MD, ", ".join("#" + a for a in broken))]
    llms = build_llms_txt(api)
    os.makedirs(out_dir, exist_ok=True)
    print("Building docs into %s" % os.path.relpath(out_dir, ROOT))
    write(os.path.join(out_dir, API_MD), api_md)
    write(os.path.join(out_dir, "llms.txt"), llms)
    write(os.path.join(out_dir, "index.html"), INDEX_HTML.format(
        version=html.escape(api.version), api_md=API_MD, repo=REPO_URL, pages=PAGES_URL,
        h_api=content_hash(api_md), h_llms=content_hash(llms), timestamp=timestamp))
    shutil.copyfile(VIEWER_SRC, os.path.join(out_dir, "viewer.html"))
    print("  %s (copied)" % os.path.relpath(os.path.join(out_dir, "viewer.html"), ROOT))
    write(os.path.join(out_dir, ".nojekyll"), "")  # GitHub Pages: serve the files as they are
    return []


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
    problems = build(api, args.out)
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
