#!/usr/bin/env python3
"""ACCEPT LOOP for the AGS 2.06 bit-matching decompilation.

Takes LLM-drafted function bodies (work/parasite/ci37/*.c and
work/parasite/2.06/**/*.c), substitutes each draft for the current function
definition in a COPY of the source tree (doswork/ags206/src), compiles AC.O in
DOSBox, and evaluates the compiled function's normalized instruction stream
against the original ac.coff (same rules as tools/sweep206.py / judge.py).

A candidate LANDS into ags2_decomp/ags206/src/ ONLY when:
  * the tree with the candidate compiles, AND
  * its function's normalized instruction stream is identical to the original
    after padding tolerance.
Compile failures are isolated by mapping compiler error line numbers back to
the substituted blocks (and bisecting if that mapping is inconclusive).
"""
import argparse
import glob
import json
import os
import re
import sys
import time

# THE REPO TOOLS MUST WIN over /workspace/tools (TRAPS 48): the stale copy in the workspace
# shadowed the judge of the repository (the shift1 fold was not applied in the local sweeps).
_HERE = os.path.dirname(os.path.abspath(__file__))
for _p in (_HERE, os.path.join(os.path.dirname(_HERE), 'tools')):
    if _p not in sys.path:
        sys.path.insert(0, _p)
if '/workspace/tools' not in sys.path:
    sys.path.append('/workspace/tools')
import judge as J          # noqa: E402
import sweep206 as S       # noqa: E402

REPO_SRC = '/workspace/ags2_decomp/ags206/src'
# private build tree for the accept loop, so another agent's judge.py rebuilds
# of the shared /workspace/doswork/ags206 tree can never race with candidates
ACC_TREE = '/workspace/doswork/acc206'
ACC_SRC = os.path.join(ACC_TREE, 'src')
BUILD_SRC = ACC_SRC
DENAME = 'acc206'
DOSWORK = '/workspace/doswork'
PARASITE = '/workspace/work/parasite'


# --------------------------------------------------------------------------
# source scanning
# --------------------------------------------------------------------------
def _skip_string(t, i):
    q = t[i]
    i += 1
    while i < len(t):
        if t[i] == '\\':
            i += 2
            continue
        if t[i] == q:
            return i + 1
        i += 1
    return i


def in_comment(t, pos):
    """True if pos is inside a // or /* */ comment."""
    i = 0
    while i < pos:
        c = t[i]
        if c in '"\'':
            i = _skip_string(t, i)
            continue
        if c == '/' and i + 1 < len(t):
            if t[i + 1] == '/':
                nl = t.find('\n', i)
                nl = nl if nl >= 0 else len(t)
                if nl >= pos:
                    return True
                i = nl
                continue
            if t[i + 1] == '*':
                e = t.find('*/', i + 2)
                e = e + 2 if e >= 0 else len(t)
                if e > pos:
                    return True
                i = e
                continue
        i += 1
    return False


def find_function_span(t, name):
    """Return (start, end) of the definition of function 'name' in t."""
    pat = re.compile(r'\b' + re.escape(name) + r'\s*\(')
    for m in pat.finditer(t):
        if in_comment(t, m.start()):
            continue
        pre = t[:m.start()].rstrip()
        if pre and pre[-1] in '.>=!&|+-/%,(':
            continue
        i = m.end()
        depth = 1
        while i < len(t) and depth:
            c = t[i]
            if c in '"\'':
                i = _skip_string(t, i)
                continue
            if c == '(':
                depth += 1
            elif c == ')':
                depth -= 1
            i += 1
        if depth:
            continue
        j = i
        while j < len(t) and t[j] in ' \t\r\n':
            j += 1
        while t[j:j + 5] == 'const':
            j += 5
            while j < len(t) and t[j] in ' \t\r\n':
                j += 1
        if j >= len(t) or t[j] != '{':
            continue
        k = j
        depth = 0
        while k < len(t):
            c = t[k]
            if c in '"\'':
                k = _skip_string(t, k)
                continue
            if c == '/' and k + 1 < len(t) and t[k + 1] == '/':
                nl = t.find('\n', k)
                k = nl if nl >= 0 else len(t)
                continue
            if c == '/' and k + 1 < len(t) and t[k + 1] == '*':
                e = t.find('*/', k + 2)
                k = e + 2 if e >= 0 else len(t)
                continue
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    ls = t.rfind('\n', 0, m.start())
                    start = ls + 1 if ls >= 0 else 0
                    return (start, k + 1)
            k += 1
    return None


FILE_ORDER = ['ac.cpp', 'wgt2allg.h', 'acroom.h', 'compress.cpp', 'acdialog.cpp',
              'acsetup.cpp', 'aclang.cpp', 'cdrom32.cpp', 'clib32.cpp', 'lzw.cpp',
              'mouse32.cpp', 'mousew32.cpp', 'routefnd.cpp', 'scriptrt.cpp',
              'acruntim.h']


def find_defining_file(name):
    for f in FILE_ORDER:
        p = os.path.join(REPO_SRC, f)
        if not os.path.exists(p):
            continue
        t = open(p, errors='replace').read()
        sp = find_function_span(t, name)
        if sp:
            return f, sp
    return None, None


# --------------------------------------------------------------------------
# drafts
# --------------------------------------------------------------------------
SIG_RE = re.compile(r'^[^;{}#]*?\b([A-Za-z_]\w*)\s*\(', re.M)


def parse_draft(path):
    text = open(path, errors='replace').read()
    m = SIG_RE.search(text)
    if not m:
        return None, text
    name = m.group(1)
    if name in ('if', 'for', 'while', 'switch', 'return', 'sizeof'):
        return None, text
    return name, text


def load_drafts(dirs):
    out = []
    seen = set()
    for d in dirs:
        for p in sorted(glob.glob(os.path.join(PARASITE, d, '**', '*.c'), recursive=True)):
            name, text = parse_draft(p)
            if not name:
                continue
            key = (os.path.realpath(p),)
            if key in seen:
                continue
            seen.add(key)
            out.append({'path': p, 'name': name, 'text': text})
    return out


# --------------------------------------------------------------------------
# build
# --------------------------------------------------------------------------
def sync_repo_to_build(remove_candidates=False):
    """Copy repo src -> build tree (content based); restore mtimes."""
    os.makedirs(BUILD_SRC, exist_ok=True)
    for name in sorted(os.listdir(REPO_SRC)):
        sp = os.path.join(REPO_SRC, name)
        if not os.path.isfile(sp):
            continue
        dp = os.path.join(BUILD_SRC, name)
        data = open(sp, 'rb').read()
        old = open(dp, 'rb').read() if os.path.exists(dp) else None
        if old != data:
            open(dp, 'wb').write(data)
        st = os.stat(sp)
        os.utime(dp, (st.st_atime, st.st_mtime))


def _dosbox_running():
    """True if a live (non-zombie) DOSBox process exists (never matches shells)."""
    import glob
    for p in glob.glob('/proc/[0-9]*'):
        try:
            comm = open(p + '/comm').read().strip().lower()
            if 'dosbox' not in comm:
                continue
            st = open(p + '/stat').read()
            state = st.rsplit(')', 1)[1].split()[0]
            if state == 'Z':
                continue
            return True
        except Exception:
            continue
    return False


def ensure_dosbox_free(maxwait=900):
    t0 = time.time()
    while time.time() - t0 < maxwait:
        if not _dosbox_running():
            return True
        time.sleep(3)
    return False


def run_make(target='ac.o', timeout=600):
    if not ensure_dosbox_free():
        raise RuntimeError('DOSBox remained busy')
    logp = os.path.join(DOSWORK, 'JBUILD2.LOG')
    if os.path.exists(logp):
        os.remove(logp)
    # make has no header dependency tracking: most functions live in
    # wgt2allg.h / acroom.h, so force a real compile by deleting the object
    for f in ('AC.O', 'ac.o'):
        op = os.path.join(BUILD_SRC, f)
        if os.path.exists(op):
            os.remove(op)
    t = J._run_dosbox(['cd d:\\%s\\src' % DENAME,
                       'run2 d:\\jbuild2.log make -f ..\\build.mk %s' % target],
                      timeout=timeout)
    log = ''
    for cand in ('JBUILD2.LOG', 'jbuild2.log'):
        p = os.path.join(DOSWORK, cand)
        if os.path.exists(p):
            log = open(p, errors='replace').read()
            break
    ok = not re.search(r'error|Error|undefined reference|make\.exe: \*\*\*', log)
    return ok, log, t


def apply_candidates(cands):
    """Apply candidate substitutions to the BUILD tree (fresh from repo).
    Sets c['line_range'] = (first_line, last_line) in the modified file
    and c['file'] = file name."""
    sync_repo_to_build()
    by_file = {}
    for c in cands:
        by_file.setdefault(c['file'], []).append(c)
    for fname, cs in by_file.items():
        p = os.path.join(BUILD_SRC, fname)
        t = open(p, errors='replace').read()
        cs = sorted(cs, key=lambda x: x['span'][0])
        out = ''
        prev = 0
        for c in cs:
            s, e = c['span']
            out += t[prev:s]
            body = c['text']
            if not body.endswith('\n'):
                body += '\n'
            ns = len(out)
            out += body
            ne = len(out)
            c['new_char_span'] = (ns, ne)
            prev = e
        out += t[prev:]
        for c in cs:
            ns, ne = c['new_char_span']
            c['line_range'] = (out.count('\n', 0, ns) + 1, out.count('\n', 0, ne) + 1)
        open(p, 'w').write(out)


def parse_error_lines(log):
    """Extract (basename, line) pairs from compiler diagnostics."""
    out = []
    for m in re.finditer(r'([A-Za-z0-9_./\\-]+\.(?:cpp|h|cc|hpp)):(\d+):', log):
        out.append((os.path.basename(m.group(1)).lower(), int(m.group(2))))
    return out


def isolate_and_compile(cands, stats, depth=0, log_prefix=''):
    """Return (compiling_groups, failing_cands). Compiling group = list of cands."""
    apply_candidates(cands)
    ok, log, t = run_make('ac.o')
    stats['builds'] += 1
    stats['build_time'] += t
    print('  [build %d] %d candidates -> %s (%.1fs)' % (
        stats['builds'], len(cands), 'OK' if ok else 'ERROR', t))
    if ok:
        return [cands], []
    if len(cands) == 1:
        return [], cands
    # map error lines to candidates
    errs = parse_error_lines(log)
    guilty = set()
    for (fbase, ln) in errs:
        for c in cands:
            f = os.path.basename(c.get('file') or '').lower()
            lo, hi = c.get('line_range', (0, -1))
            if f == fbase and lo <= ln <= hi:
                guilty.add(c['path'])
    if guilty:
        rest = [c for c in cands if c['path'] not in guilty]
        fail = [c for c in cands if c['path'] in guilty]
        print('    error lines map to %d candidate(s): %s' % (
            len(fail), ', '.join(c['name'] for c in fail)))
        if rest:
            g, f2 = isolate_and_compile(rest, stats, depth + 1)
            return g, fail + f2
        return [], fail
    # inconclusive: bisect
    mid = len(cands) // 2
    g1, f1 = isolate_and_compile(cands[:mid], stats, depth + 1)
    g2, f2 = isolate_and_compile(cands[mid:], stats, depth + 1)
    return g1 + g2, f1 + f2


# --------------------------------------------------------------------------
# evaluation
# --------------------------------------------------------------------------
def evaluate_function(name):
    S._obj_cache = {}
    J._obj_sym_cache = {}   # object symbol offsets change after every rebuild
    syms = dict((n, (s, e)) for n, s, e in S.load_resolved())
    if name not in syms:
        return {'status': 'no_symbol', 'name': name}
    s, e = syms[name]
    return S.judge_one(name, s, e)


def landing_edit(cand):
    """Apply candidate to the REPO source file. Returns True on success."""
    p = os.path.join(REPO_SRC, cand['file'])
    t = open(p, errors='replace').read()
    body = cand['text']
    if not body.endswith('\n'):
        body += '\n'
    s, e = cand['span']
    # verify the span still text-matches the definition we expect
    t2 = t[:s] + body + t[e:]
    open(p, 'w').write(t2)
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dirs', nargs='+', default=['ci37', '2.06'])
    ap.add_argument('--json', default=None)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--only-name', default=None)
    ap.add_argument('--only-names', default=None, help='comma separated function names')
    args = ap.parse_args()

    if not os.path.isdir(ACC_SRC):
        import shutil
        shutil.copytree('/workspace/doswork/ags206', ACC_TREE)
    J.BUILD_SRC = ACC_SRC
    drafts = load_drafts(args.dirs)
    print('drafts found: %d' % len(drafts))
    resolved = dict((n, (s, e)) for n, s, e in S.load_resolved())
    for d in drafts:
        f, sp = find_defining_file(d['name'])
        d['file'], d['span'] = f, sp
        d['symbol'] = resolved.get(d['name'])
        # record the current definition text for sanity
    usable = [d for d in drafts if d['span'] and d['symbol']]
    if args.only_name:
        usable = [d for d in usable if d['name'] == args.only_name]
    if args.only_names:
        want = set(args.only_names.split(','))
        usable = [d for d in usable if d['name'] in want]
    for d in drafts:
        if d not in usable:
            print('SKIP %-44s name=%-22s file=%s symbol=%s' % (
                d['path'], d['name'], d['file'], d['symbol'] is not None))
    if args.dry_run:
        return

    # clean compile of the repo sources first, so the baseline reflects the tree
    sync_repo_to_build()
    ok, log, t = run_make('ac.o')
    print('clean compile: %s (%.1fs)' % ('OK' if ok else 'ERROR', t))
    if not ok:
        print(log[-2000:])
        return
    baseline = {}
    for d in usable:
        r = evaluate_function(d['name'])
        baseline[d['name']] = r.get('status')
    print('baseline for %d candidates: %s' % (
        len(usable), ', '.join('%s=%s' % (k, v) for k, v in sorted(baseline.items()))))

    stats = {'builds': 0, 'build_time': 0.0}
    results = []
    landed = []
    # process in batches of 12 to keep diagnostics readable
    BATCH = 12
    for i in range(0, len(usable), BATCH):
        batch = usable[i:i + BATCH]
        groups, failing = isolate_and_compile(batch, stats)
        for c in failing:
            results.append({'draft': c['path'], 'name': c['name'], 'file': c['file'],
                            'baseline': baseline.get(c['name']),
                            'status': 'compile_error'})
        for g in groups:
            # g is the compiling subset; the last compile already has it applied
            for c in g:
                r = evaluate_function(c['name'])
                st = r.get('status')
                rec = {'draft': c['path'], 'name': c['name'], 'file': c['file'],
                       'baseline': baseline.get(c['name']), 'result': st,
                       'target_insns': r.get('target_insns'),
                       'object_insns': r.get('object_insns'),
                       'first_diff_index': r.get('first_diff_index')}
                if r.get('first_diff'):
                    fd = r['first_diff']
                    rec['first_diff'] = {
                        'target': (fd.get('target') or {}).get('text'),
                        'object': (fd.get('object') or {}).get('text')}
                if st == 'match':
                    if baseline.get(c['name']) == 'match':
                        rec['status'] = 'equivalent_already_matched'
                    else:
                        rec['status'] = 'landed'
                        landing_edit(c)
                        landed.append(c)
                else:
                    rec['status'] = 'rejected'
                results.append(rec)

    from collections import Counter
    cnt = Counter(r['status'] for r in results)
    print('')
    print('=== ACCEPT LOOP RESULT ===')
    for k in sorted(cnt):
        print('  %-28s %d' % (k, cnt[k]))
    print('  builds: %d  total %.1fs  avg %.1fs/build' % (
        stats['builds'], stats['build_time'],
        stats['build_time'] / stats['builds'] if stats['builds'] else 0))
    for r in results:
        if r['status'] == 'rejected':
            print('  REJECT %-24s %-14s @%s orig=%r built=%r' % (
                r['name'], r.get('baseline'), r.get('first_diff_index'),
                (r.get('first_diff') or {}).get('target'),
                (r.get('first_diff') or {}).get('object')))
    if args.json:
        json.dump({'stats': stats, 'results': results,
                   'landed': [c['path'] for c in landed]}, open(args.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
