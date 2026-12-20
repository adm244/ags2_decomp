#!/usr/bin/env python3
"""quality_check.py -- the mechanical half of QUALITY.md for the AGS 2.x trees.

The compiler is the oracle: a refactor is only acceptable when the built
object still reproduces the original instruction stream.  This tool checks the
part of QUALITY.md that can be decided WITHOUT a build:

    file-header            a file must open with a header comment (QUALITY C1)
    naming-file            file names are lowercase (N5)
    naming-function        function names are anchored or lower_snake_case (N1)
    magic-number           a bare hex literal >= 0x100 needs provenance (C3)
    raw-address            an image address needs the anchor it comes from (C3)
    invented-identifier    var_NN / sub_XXXX / unk_ / ... are forbidden (F2)
    untyped-declaration    implicit-int definitions are forbidden (F3)
    stub-without-evidence  a stub must say why it is a stub (F1)
    todo-without-reference TODO/FIXME needs an issue reference (C5)
    duplicate-macro        a macro is defined in more than one file (F5)
    duplicate-helper       two functions with the same body (F6)
    tab-in-code            indentation is spaces, never tabs (F7)

The tool NEVER writes to the source tree.  It reads files, prints one line per
violation, prints a per-category summary and exits non-zero when anything is
reported.

usage:
    python3 tools/quality_check.py                      # every <repo>/ags*/src
    python3 tools/quality_check.py ags206/src ac.cpp    # explicit paths
    python3 tools/quality_check.py --json report.json ags220/src
exit status: 0 clean, 1 violations, 2 usage error.
"""
import argparse
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)

# ---------------------------------------------------------------------------
# vocabulary
# ---------------------------------------------------------------------------

# A comment that justifies a number: it says how the number was measured, which
# anchored symbol or offset it belongs to, which specification defines it, or
# points at the report that records the measurement.
PROVENANCE = re.compile(r"""(?ix)
      \b(measured|anchor(?:ed)?|spec|provenance|evidence|verbatim|ungated|stub)\b
    | \btraps?\s*\d+
    | \b(see|from|at|in)\s+(orig/|work/|0x)
    | \b2\.\d\d\b                       # a version note, e.g. "2.20: ..."
    | \b0x[0-9a-f]{4,}\b                # an address cited in the comment
    | \bwork/[\w./-]+
    | \bissues/\d+
    | \b#\d+
    """)

# TODO/FIXME must carry a reference a reader can follow.
TODO_REF = re.compile(r"""(?ix)
      \bissues/\d+ | \bTRAPS\s+\d+ | https?:// | \bwork/[\w./-]+ | \[[A-Z]+-\d+\] | \b#\d+
    """)

# Identifiers that belong to a draft, never to a decompiled source tree.
INVENTED = [
    (re.compile(r'\bvar_\d+\b'), 'var_NN placeholder name'),
    (re.compile(r'\bsub_[0-9a-fA-F]{4,}\b'), 'sub_XXXX placeholder name'),
    (re.compile(r'\bdword_[0-9a-fA-F]+\b'), 'dword_XXXX placeholder name'),
    (re.compile(r'\bDAT_[0-9a-fA-F]+\b'), 'DAT_XXXX placeholder name'),
    (re.compile(r'\bFUN_[0-9a-fA-F]+\b'), 'FUN_XXXX placeholder name'),
    (re.compile(r'\bLAB_[0-9a-fA-F]+\b'), 'LAB_XXXX placeholder name'),
    (re.compile(r'\bloc_[0-9a-fA-F]+\b'), 'loc_XXXX placeholder name'),
    (re.compile(r'\bunk_[A-Za-z0-9_]+\b'), 'unk_* placeholder name'),
]

HELPER_BY_ADDRESS = re.compile(r'\bhelper_0x([0-9a-fA-F]+)\b')
UNKNOWN_FIELD = re.compile(r'\bunknown_[A-Za-z0-9_]+\b')
HEX_LITERAL = re.compile(r'\b0x[0-9a-fA-F]+\b')
FUNC_NAME_OK = re.compile(r'^[a-z][a-z0-9_]*$')
FILE_NAME_OK = re.compile(r'^[a-z0-9_]+\.(cpp|h)$')
DEFINE_RE = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)\b(.*)$')
UPPER_NAME = re.compile(r'^[A-Z][A-Z0-9_]{2,}$')
PTR_CAST = re.compile(r'\(\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?\w+\s*\*+\s*\)\s*0x[0-9a-fA-F]+')
KEYWORDS = {'if', 'for', 'while', 'switch', 'catch', 'do', 'else', 'return', 'sizeof'}
SKIP_PLATFORM = re.compile(r'#\s*ifdef\b.*\b(WINDOWS_VERSION|_MSC_VER)\b'
                              r'|#\s*if\b.*\bdefined\b.*\b(WINDOWS_VERSION|_MSC_VER)\b'
                              r'|#\s*if\s+0\b')


class Finding(object):
    def __init__(self, category, path, line, message):
        self.category = category
        self.path = path
        self.line = line          # 1-based; 0 = file-level
        self.message = message

    def as_dict(self):
        return {'category': self.category, 'path': self.path,
                'line': self.line, 'message': self.message}

    def __str__(self):
        where = self.path if not self.line else '%s:%d' % (self.path, self.line)
        return '%s: [%s] %s' % (where, self.category, self.message)


# ---------------------------------------------------------------------------
# lexing helpers
# ---------------------------------------------------------------------------

def split_code(raw):
    """Return a copy of raw with every comment and string body blanked out.

    Columns and line breaks are preserved, so offsets map 1:1 onto the raw
    text.  This is the text the code-level checks read.
    """
    out = list(raw)
    n = len(raw)
    i = 0
    state = 'code'
    while i < n:
        c = raw[i]
        nxt = raw[i + 1] if i + 1 < n else ''
        if state == 'code':
            if c == '/' and nxt == '/':
                out[i] = out[i + 1] = ' '
                i += 2
                state = 'line'
                continue
            if c == '/' and nxt == '*':
                out[i] = out[i + 1] = ' '
                i += 2
                state = 'block'
                continue
            if c in '"\'':
                quote = c
                i += 1
                while i < n:
                    if raw[i] == '\\' and i + 1 < n:
                        out[i] = out[i + 1] = ' '
                        i += 2
                        continue
                    if raw[i] == quote:
                        i += 1
                        break
                    if raw[i] != '\n':
                        out[i] = ' '
                    i += 1
                continue
        elif state == 'line':
            if c == '\n':
                state = 'code'
            else:
                out[i] = ' '
            i += 1
            continue
        elif state == 'block':
            if c == '*' and nxt == '/':
                out[i] = out[i + 1] = ' '
                i += 2
                state = 'code'
                continue
            if c != '\n':
                out[i] = ' '
            i += 1
            continue
        i += 1
    return ''.join(out)


def directive_lines(lines):
    """0-based indexes of preprocessor directive lines (with continuations)."""
    out = set()
    cont = False
    for idx, line in enumerate(lines):
        if cont or line.lstrip().startswith('#'):
            out.add(idx)
            cont = line.rstrip().endswith('\\')
        else:
            cont = False
    return out


def platform_skipped(lines):
    """0-based indexes of lines inside a non-DOS platform block (#if 0 too).

    #ifdef WINDOWS_VERSION and #ifdef _MSC_VER hold the Windows-only code of
    the same upstream file; it is not compiled by the DOS gate and must not be
    judged against the DOS image.
    """
    skipped = set()
    stack = []            # list of [is_platform, currently_skipped]
    for idx, line in enumerate(lines):
        s = line.strip()
        if s.startswith('#'):
            if re.match(r'#\s*(?:if|ifdef|ifndef)\b', s):
                cond = bool(SKIP_PLATFORM.search(s))
                stack.append([cond, cond])
            elif re.match(r'#\s*(?:else|elif)\b', s):
                if stack:
                    stack[-1][1] = not stack[-1][1] if stack[-1][0] else False
            elif re.match(r'#\s*endif\b', s):
                if stack:
                    stack.pop()
        if any(frame[1] for frame in stack):
            skipped.add(idx)
    return skipped


def extract_comments(raw):
    """Return a copy of raw that keeps only the comments (code blanked).

    Same geometry as split_code(): line breaks and columns are preserved, so
    the n-th line of the result is the comment text of the n-th source line.
    A number is "documented" when its provenance is found HERE, never in the
    code token itself.
    """
    out = list(raw)
    n = len(raw)
    i = 0
    state = 'code'
    while i < n:
        c = raw[i]
        nxt = raw[i + 1] if i + 1 < n else ''
        if state == 'code':
            if c == '/' and nxt == '/':
                state = 'line'
                i += 2
                continue
            if c == '/' and nxt == '*':
                out[i] = out[i + 1] = ' '
                i += 2
                state = 'block'
                continue
            if c in '"\'':
                quote = c
                out[i] = ' '
                i += 1
                while i < n:
                    if raw[i] == '\\' and i + 1 < n:
                        out[i] = out[i + 1] = ' '
                        i += 2
                        continue
                    if raw[i] == quote:
                        out[i] = ' '
                        i += 1
                        break
                    if raw[i] != '\n':
                        out[i] = ' '
                    i += 1
                continue
            if c != '\n':
                out[i] = ' '
            i += 1
            continue
        elif state == 'line':
            if c == '\n':
                state = 'code'
            i += 1
            continue
        elif state == 'block':
            if c == '*' and nxt == '/':
                out[i] = out[i + 1] = ' '
                i += 2
                state = 'code'
                continue
            i += 1
            continue
        i += 1
    return ''.join(out)


def leading_comment_lines(lines):
    """Number of non-empty lines in the leading comment region of a file."""
    count = 0
    in_block = False
    for raw in lines:
        s = raw.strip()
        if in_block:
            if s:
                count += 1
            if '*/' in s:
                in_block = False
            continue
        if not s:
            continue
        if s.startswith('//'):
            count += 1
            continue
        if s.startswith('/*'):
            count += 1
            in_block = '*/' not in s
            continue
        break
    return count


# ---------------------------------------------------------------------------
# function finder
# ---------------------------------------------------------------------------

class Function(object):
    def __init__(self, name, name_line, sig_line, sig_text, body, body_raw,
                 is_method):
        self.name = name
        self.name_line = name_line        # 0-based line of the definition
        self.sig_line = sig_line
        self.sig_text = sig_text
        self.body = body                  # code, comments blanked
        self.body_raw = body_raw
        self.is_method = is_method


def find_functions(raw, code, lines):
    """Top-level function definitions with their bodies.

    Preprocessor directives (macro bodies contain braces) and non-DOS platform
    blocks are blanked before the brace walk.
    """
    directives = directive_lines(lines)
    skipped = platform_skipped(lines)
    keep = []
    for idx, text in enumerate(code.split('\n')):
        keep.append('' if (idx in directives or idx in skipped) else text)
    parse = '\n'.join(keep)

    line_starts = [0]
    for i, ch in enumerate(parse):
        if ch == '\n':
            line_starts.append(i + 1)

    def line_of(off):
        lo, hi = 0, len(line_starts) - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if line_starts[mid] <= off:
                lo = mid
            else:
                hi = mid - 1
        return lo

    out = []
    n = len(parse)
    i = 0
    depth = 0
    paren = 0
    seg_start = 0
    while i < n:
        ch = parse[i]
        if ch == '(':
            paren += 1
        elif ch == ')':
            paren = max(0, paren - 1)
        elif ch == '{':
            if depth == 0 and paren == 0:
                sig = parse[seg_start:i]
                head = sig.strip()
                # a brace that only opens a linkage block or a namespace holds
                # functions at what is textually depth 1: keep the walk at
                # depth 0 so they are found.
                if re.match(r'^(?:extern\s*"[^"]*"|namespace(?:\s+\w+)?)\s*$', head):
                    seg_start = i + 1
                    i += 1
                    continue
                # drop leading preprocessor-free noise and decide
                m = re.search(r'([A-Za-z_~][\w:]*)\s*\(', head)
                is_def = (m is not None and head.rstrip().endswith(')')
                          and not re.search(r'\b(struct|class|enum|union|namespace|typedef|extern)\b', head.split(m.group(1))[0])
                          and m.group(1) not in KEYWORDS
                          and '=' not in head.split('(')[0])
                if is_def:
                    name = m.group(1)
                    # body: match braces
                    j = i
                    d = 0
                    while j < n:
                        if parse[j] == '{':
                            d += 1
                        elif parse[j] == '}':
                            d -= 1
                            if d == 0:
                                break
                        j += 1
                    body = parse[i + 1:j]
                    body_raw = raw[line_starts[line_of(i)]:line_starts[line_of(j)]] if False else ''
                    # raw slice by offsets: rebuild offsets from line_starts
                    body_raw = raw[line_starts[line_of(i)]: (line_starts[line_of(j)] if line_of(j) + 1 >= len(line_starts) else line_starts[line_of(j) + 1])]
                    lead = len(sig) - len(sig.lstrip())
                    out.append(Function(
                        name=name,
                        name_line=line_of(seg_start + lead + m.start(1)),
                        sig_line=line_of(seg_start),
                        sig_text=' '.join(head.split()),
                        body=body, body_raw=body_raw,
                        is_method=('::' in name)))
                    seg_start = j + 1
                    i = j + 1
                    continue
                depth = 1
                seg_start = i + 1
                i += 1
                continue
            depth += 1
        elif ch == '}':
            depth = max(0, depth - 1)
            if depth == 0:
                seg_start = i + 1
        elif ch == ';' and depth == 0:
            seg_start = i + 1
        i += 1
    return out


def comment_block_above(raw_lines, code_lines, comment_lines, idx, limit=16):
    """The comment block immediately above line idx (one blank line allowed)."""
    out = []
    j = idx - 1
    blanks = 0
    while j >= 0 and len(out) < limit:
        if raw_lines[j].strip() == '':
            blanks += 1
            if blanks > 1:
                break
            j -= 1
            continue
        if code_lines[j].strip() == '':        # a comment-only line
            out.append(comment_lines[j])
            j -= 1
            continue
        break
    return '\n'.join(reversed(out))


def context_text(lines, idx, above=3):
    """Comment text of line idx and the 'above' lines before it."""
    lo = max(0, idx - above)
    return '\n'.join(lines[lo:idx + 1])


def has_provenance(comment_lines, idx, above=3, extra=''):
    """True when the comment text around idx cites the measured evidence."""
    return bool(PROVENANCE.search(context_text(comment_lines, idx, above) + '\n' + extra))


# ---------------------------------------------------------------------------
# the checks
# ---------------------------------------------------------------------------

def check_file(relpath, abspath, version_names, version_anchors, findings, macros):
    raw = open(abspath, 'r', errors='replace').read()
    raw = raw.replace('\r\n', '\n').replace('\r', '\n')
    lines = raw.split('\n')
    code = split_code(raw)
    code_lines = code.split('\n')
    comment = extract_comments(raw)
    comment_lines = comment.split('\n')
    skipped = platform_skipped(lines)
    is_header = abspath.endswith('.h')

    # --- file-header ------------------------------------------------------
    if leading_comment_lines(lines) < 2:
        findings.append(Finding(
            'file-header', relpath, 1,
            'no header comment: open the file with a block naming the file, '
            'its purpose, the version and the reference image (QUALITY C1)'))

    # --- naming-file ------------------------------------------------------
    base = os.path.basename(abspath)
    if not FILE_NAME_OK.match(base):
        findings.append(Finding(
            'naming-file', relpath, 0,
            'file name %r is not lowercase (QUALITY N5)' % base))

    # --- macros -----------------------------------------------------------
    # Only value-bearing constants are compared across files: an empty
    # feature flag (WGT2ALLEGRO_NOFUNCTIONS) legitimately lives in every
    # translation unit that needs it, a constant value must not drift.
    guard = []            # #ifndef names open on the current path
    for idx, line in enumerate(lines):
        if idx in skipped:
            continue
        stripped = line.strip()
        if stripped.startswith('#'):
            g = re.match(r'#\s*ifndef\s+(\w+)', stripped)
            if g:
                guard.append(g.group(1))
            elif re.match(r'#\s*if(?:def)?\b', stripped):
                guard.append(None)
            elif re.match(r'#\s*endif\b', stripped) and guard:
                guard.pop()
        m = DEFINE_RE.match(line)
        if not m:
            continue
        if any(g is not None for g in guard):
            continue      # a guarded fallback definition cannot conflict
        value = code_lines[idx][m.start(2):].strip()
        if not value:
            continue
        if not re.match(r"""^[-+]?[0-9A-Za-z_"']""", value):
            continue
        macros.setdefault(m.group(1), []).append((relpath, idx + 1))

    # --- line-level checks -------------------------------------------------
    for idx, line in enumerate(lines):
        if idx in skipped:
            continue
        cline = code_lines[idx]

        # tab-in-code
        if '\t' in cline:
            findings.append(Finding(
                'tab-in-code', relpath, idx + 1,
                'tab in code: indent with spaces (QUALITY F7)'))

        # todo-without-reference
        m = re.search(r'\b(TODO|FIXME|XXX|HACK)\b', line)
        if m:
            near = line + '\n' + (lines[idx + 1] if idx + 1 < len(lines) else '')
            if not TODO_REF.search(near):
                findings.append(Finding(
                    'todo-without-reference', relpath, idx + 1,
                    '%s without an issue reference (issues/NNN, TRAPS N or a '
                    'work/ report) (QUALITY C5)' % m.group(1)))

        # magic numbers / raw addresses
        ptr_cast = bool(PTR_CAST.search(cline))
        for hm in HEX_LITERAL.finditer(cline):
            tok = hm.group(0)
            try:
                value = int(tok, 16)
            except ValueError:
                continue
            if value < 0x100:
                continue
            digits = tok[2:].lower()
            if ('&' in cline or '|' in cline) and set(digits) <= {'0', 'f'}:
                continue                      # a bit mask
            # bound to an UPPER_SNAKE_CASE constant on this line?
            before = cline[max(0, hm.start() - 40):hm.start()]
            if re.search(r'\b[A-Z][A-Z0-9_]{2,}\s*=\s*$', before):
                continue
            if re.match(r'\s*#\s*define\s+[A-Z][A-Z0-9_]{2,}\s+$', before):
                continue
            if has_provenance(comment_lines, idx, above=3):
                continue
            if ptr_cast or value >= 0x10000:
                findings.append(Finding(
                    'raw-address', relpath, idx + 1,
                    'undocumented image address %s: cite the anchored symbol '
                    'or the instruction it comes from (QUALITY C3)' % tok))
            else:
                findings.append(Finding(
                    'magic-number', relpath, idx + 1,
                    'undocumented magic number %s: bind it to an '
                    'UPPER_SNAKE_CASE constant, or add provenance '
                    '(// spec: ..., // measured ..., // anchor: ...) (QUALITY C3)' % tok))

        # invented identifiers
        for rx, why in INVENTED:
            m = rx.search(cline)
            if m:
                findings.append(Finding(
                    'invented-identifier', relpath, idx + 1,
                    '%s (%s) is a draft placeholder (QUALITY F2)' % (m.group(0), why)))
        for m in HELPER_BY_ADDRESS.finditer(cline):
            hexaddr = m.group(1).lower()
            prefix = cline[:m.start()].strip()
            # only the definition carries the provenance; a call site inherits it
            is_def = (bool(re.search(r'#\s*define\s*$', cline[:m.start()]))
                      or (prefix != '' and prefix.endswith(
                          ('void', 'int', 'char', 'long', 'short', 'unsigned',
                           'signed', 'bool', 'block', 'static', 'extern', '*', '&'))))
            if not is_def:
                continue
            ctx = (comment_block_above(lines, code_lines, comment_lines, idx)
                   + '\n' + comment_lines[idx]).lower()
            if not re.search(r'0x' + hexaddr, ctx):
                findings.append(Finding(
                    'invented-identifier', relpath, idx + 1,
                    'helper_0x%s carries no comment citing 0x%s (QUALITY N1)'
                    % (hexaddr, hexaddr)))
        for m in UNKNOWN_FIELD.finditer(cline):
            if not is_header or '//' not in comment_lines[idx]:
                findings.append(Finding(
                    'invented-identifier', relpath, idx + 1,
                    '%s: filler fields are allowed only in headers, as a char '
                    'array, with an offset comment (QUALITY N3)' % m.group(0)))

    # --- function-level checks --------------------------------------------
    funcs = find_functions(raw, code, lines)
    bodies = collections.OrderedDict()
    for fn in funcs:
        if fn.is_method:
            continue
        name = fn.name

        # naming-function
        anchored = name in version_anchors.get(version_names[0], set())
        if not anchored and not FUNC_NAME_OK.match(name) \
                and not re.match(r'^helper_0x[0-9a-fA-F]+$', name):
            above_text = comment_block_above(lines, code_lines, comment_lines,
                                             fn.name_line)
            if not PROVENANCE.search(above_text):
                findings.append(Finding(
                    'naming-function', relpath, fn.name_line + 1,
                    'function %r is neither lower_snake_case nor anchored in '
                    'orig/ac_*; add the provenance comment or rename (QUALITY N1)'
                    % name))

        # untyped-declaration: implicit int (the signature starts with the name)
        head = fn.sig_text.split('(')[0].strip()
        if head == name and not fn.is_method:
            findings.append(Finding(
                'untyped-declaration', relpath, fn.name_line + 1,
                'function %r has no return type (implicit int) (QUALITY F3)' % name))

        # stub-without-evidence
        body_norm = ' '.join(fn.body.split())
        is_stub = (body_norm == '' or
                   re.match(r'^return\s+[-+]?[0-9a-fxX]+[uUlL]*\s*;$', body_norm))
        above_text = comment_block_above(lines, code_lines, comment_lines,
                                         fn.name_line)
        if is_stub and not PROVENANCE.search(above_text + '\n' +
                                             extract_comments(fn.body_raw)):
            findings.append(Finding(
                'stub-without-evidence', relpath, fn.name_line + 1,
                'function %r is a silent stub: state the measured or specified '
                'reason in a comment (QUALITY F1)' % name))

        # duplicate-helper
        if len(body_norm) >= 25:
            bodies.setdefault(body_norm, []).append(fn)

    for body_norm, group in bodies.items():
        if len(group) < 2:
            continue
        if all(g.name in version_anchors.get(version_names[0], set()) for g in group):
            continue
        first = group[0]
        for other in group[1:]:
            findings.append(Finding(
                'duplicate-helper', relpath, other.name_line + 1,
                'function %r has the same body as %r (%s:%d): keep one helper '
                '(QUALITY F6)' % (other.name, first.name, relpath, first.name_line + 1)))


def load_anchors(repo):
    """Union of every anchored symbol name known to the repository."""
    names = set()
    for ver in sorted(os.listdir(repo)):
        orig = os.path.join(repo, ver, 'orig')
        if not os.path.isdir(orig):
            continue
        for fn in sorted(os.listdir(orig)):
            if not re.match(r'ac_(symbols|exports|export_symbols).*\.txt$', fn):
                continue
            for line in open(os.path.join(orig, fn), errors='replace'):
                line = line.strip()
                if not line or line.startswith('#'):
                    continue
                names.add(line.split(';')[0].split()[0])
    return names


def version_of(path, repo):
    rel = os.path.relpath(path, repo)
    first = rel.split(os.sep)[0]
    if re.match(r'ags\d+$', first):
        return first
    return os.path.basename(os.path.dirname(os.path.abspath(path)))


def main():
    ap = argparse.ArgumentParser(
        description='Mechanical code-quality checks for the AGS 2.x trees '
                    '(the readable half of QUALITY.md). Never modifies files.')
    ap.add_argument('paths', nargs='*',
                    help='files or directories to check (default: every '
                         '<repo>/ags*/src)')
    ap.add_argument('--json', default=None, help='write the findings as JSON')
    ap.add_argument('--quiet', action='store_true', help='summary only')
    args = ap.parse_args()

    paths = args.paths or sorted(
        os.path.join(REPO, d, 'src') for d in os.listdir(REPO)
        if re.match(r'ags\d+$', d) and os.path.isdir(os.path.join(REPO, d, 'src')))
    files = []
    for p in paths:
        p = p if os.path.isabs(p) else os.path.join(os.getcwd(), p)
        if os.path.isdir(p):
            for name in sorted(os.listdir(p)):
                if name.endswith(('.cpp', '.h')):
                    files.append(os.path.join(p, name))
        elif os.path.isfile(p):
            files.append(p)
        else:
            print('quality_check: no such path: %s' % p, file=sys.stderr)
            return 2
    if not files:
        print('quality_check: nothing to check', file=sys.stderr)
        return 2

    names = load_anchors(REPO)
    findings = []
    macros = {}
    per_version_macros = None
    # macros must be compared per version: collect them first
    by_version_files = collections.OrderedDict()
    for f in files:
        abspath = os.path.abspath(f)
        rel = os.path.relpath(abspath, REPO)
        by_version_files.setdefault(version_of(abspath, REPO), []).append((rel, abspath))

    for version, entries in by_version_files.items():
        version_macros = {}
        for rel, abspath in entries:
            check_file(rel, abspath, (version,), {version: names}, findings,
                       version_macros)
        for macro, sites in sorted(version_macros.items()):
            files_seen = sorted({s[0] for s in sites})
            if len(files_seen) > 1:
                first_file, first_line = sites[0]
                for rel, line in sites[1:]:
                    if rel == first_file:
                        continue
                    findings.append(Finding(
                        'duplicate-macro', rel, line,
                        'macro %s is also defined at %s:%d: keep one definition '
                        '(shared header) (QUALITY F5)' % (macro, first_file, first_line)))

    findings.sort(key=lambda f: (f.path, f.line, f.category))
    if not args.quiet:
        for f in findings:
            print(f)
    counts = collections.Counter(f.category for f in findings)
    print('')
    print('%d file(s) checked, %d violation(s)' % (len(files), len(findings)))
    for cat in sorted(counts):
        print('  %-24s %d' % (cat, counts[cat]))
    if args.json:
        with open(args.json, 'w') as fh:
            json.dump({'files': len(files),
                       'violations': len(findings),
                       'by_category': dict(sorted(counts.items())),
                       'findings': [f.as_dict() for f in findings]},
                      fh, indent=1)
    return 1 if findings else 0


if __name__ == '__main__':
    sys.exit(main())
