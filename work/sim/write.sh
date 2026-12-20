set -euo pipefail
mkdir -p ci_tools
cat > ci_tools/judge.py <<'JUDGE_PY'
#!/usr/bin/env python3
"""Acceptance oracle for the AGS 2.06 instruction-matching decompilation.

Given a function name (internal name as in orig/ac_symbols.txt, or a script
export name, or a mangled name) and optionally an address range, the judge:

  1. makes sure the 2.06 engine is compiled with the real toolchain
     (DJGPP GCC 2.8.1 + binutils 2.7 inside DOSBox, tree /workspace/doswork/ags206)
     rebuilding only when a source is newer than the object (or --rebuild);
  2. extracts the function's instructions from the original linked COFF image
     (/workspace/ags2_decomp/ags206/orig/ac.coff) and from the built object
     (/workspace/doswork/ags206/src/*.O);
  3. normalizes both sides:
       - a branch/call target inside .text        -> T
       - an address (immediate/data ref) inside .text -> T
       - an address to .data/.bss/.rdata/.eh_fram  -> G
       - any other immediate (below 0x1000, or outside the image) is kept
         verbatim;
     on the object side the classification is driven by the COFF relocations
     (section of the relocation symbol), not by the raw number, because the
     relocatable object's offsets collide with small constants;
  4. compares the two instruction streams, treating alignment padding as
     separate from real code:
       - padding (nop, lea r,[r+0x0], mov r,r) is reported on its own, with
         its encoding (the 2-byte pad is 89 f6 "mov esi,esi" in the original
         and 8d 36 "lea esi,[esi]" with binutils 2.7);
       - if the streams differ only in padding encoding -> MATCH (padding
         difference reported separately);
       - otherwise -> MISMATCH with the first differing instructions and a
         diff.

Exit code: 0 = match, 1 = mismatch, 2 = error (build/symbol/range).

Examples:
    python3 /workspace/tools/judge.py is_valid_object
    python3 /workspace/tools/judge.py run_animation_stage
    python3 /workspace/tools/judge.py newmusic --range 0x12898-0x12af6
    python3 /workspace/tools/judge.py mainloop --rebuild --json
"""

import argparse
import difflib
import json
import os
import re
import subprocess
import sys
import time

REPO = os.environ.get('AGS_REPO', '/workspace/ags2_decomp')
VER = os.environ.get('AGS_VER', 'ags206')
SRC_REPO = os.path.join(REPO, VER, 'src')
ORIG = os.environ.get('AGS_ORIG', os.path.join(REPO, VER, 'orig', 'ac.coff'))
SYMBOLS = os.environ.get('AGS_SYMBOLS', os.path.join(REPO, VER, 'orig', 'ac_symbols.txt'))
EXPORT_CHAIN = os.path.join(REPO, 'research', 'export_chain.json')
EXTRA_SYMBOLS = os.environ.get('AGS_EXTRA_SYMBOLS', '')

DOSWORK = os.environ.get('AGS_DOSWORK', '/workspace/doswork')
BUILD_TREE = os.environ.get('AGS_BUILD_TREE', os.path.join(DOSWORK, 'ags206'))
BUILD_SRC = os.path.join(BUILD_TREE, 'src')
DOSBOX = os.environ.get('AGS_DOSBOX', '')
DOS_CONF = os.environ.get('AGS_DOS_CONF', '')

# Engine object order of build.mk, used to map source -> object name.
OBJ_FOR_SRC = {'.cpp': '.O'}


# --------------------------------------------------------------------------
# small shell helper
# --------------------------------------------------------------------------
def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


# --------------------------------------------------------------------------
# build (DOSBox + DJGPP)
# --------------------------------------------------------------------------
def _sync_sources(verbose=False):
    """Copy repo ags206/src into the DOS build tree (preserving mtime so make
    only rebuilds what actually changed)."""
    os.makedirs(BUILD_SRC, exist_ok=True)
    changed = []
    for name in sorted(os.listdir(SRC_REPO)):
        sp = os.path.join(SRC_REPO, name)
        if not os.path.isfile(sp):
            continue
        dp = os.path.join(BUILD_SRC, name)
        st = os.stat(sp)
        if (not os.path.exists(dp)) or os.stat(dp).st_size != st.st_size or \
           int(os.stat(dp).st_mtime) != int(st.st_mtime):
            data = open(sp, 'rb').read()
            old = open(dp, 'rb').read() if os.path.exists(dp) else None
            if old != data:
                open(dp, 'wb').write(data)
                os.utime(dp, (st.st_atime, st.st_mtime))
                changed.append(name)
    return changed


def _build_sources():
    """Source files that build.mk actually compiles (from its OBJS list)."""
    mk = os.path.join(BUILD_TREE, 'build.mk')
    objs = ['ac.o', 'acdialog.o', 'aclang.o', 'acsetup.o', 'cdrom32.o', 'clib32.o',
            'lzw.o', 'mouse32.o', 'routefnd.o', 'scriptrt.o']
    try:
        txt = open(mk, errors='replace').read()
        m = re.search(r'^\s*OBJS\s*=(.*)$', txt, re.M)
        if m:
            objs = m.group(1).split()
    except Exception:
        pass
    srcs = {}
    for n in os.listdir(SRC_REPO):
        if n.lower().endswith('.cpp'):
            srcs[os.path.splitext(n)[0].lower()] = n
    out = []
    for o in objs:
        stem = os.path.splitext(o)[0].lower()
        if stem in srcs:
            out.append(srcs[stem])
    return sorted(out)


def _build_state():
    """Return (stale, missing): whether a built source is newer than its .O."""
    stale = []
    missing = []
    on_disk = {}
    if os.path.isdir(BUILD_SRC):
        for f in os.listdir(BUILD_SRC):
            on_disk[f.lower()] = f
    for name in _build_sources():
        sp = os.path.join(SRC_REPO, name)
        op = os.path.splitext(name)[0].lower() + '.o'
        cand = on_disk.get(op)
        if cand is None:
            missing.append(name)
        else:
            cand = os.path.join(BUILD_SRC, cand)
            if os.stat(cand).st_mtime + 1 < os.stat(sp).st_mtime:
                stale.append(name)
    return stale, missing


def _run_dosbox(lines, log_name='judge_build.log', timeout=600.0):
    crlf = '\r\n'
    bat = crlf.join(['@echo off',
                     'set PATH=d:\\;c:\\djgpp\\bin;%PATH%',
                     'set DJGPP=c:\\djgpp\\djgpp.env',
                     'set TMPDIR=d:\\tmp',
                     'd:'] + lines + ['echo done > d:\\jdone.txt', 'exit', ''])
    open(DOSWORK + '/judge.bat', 'w', newline='').write(bat)
    conf = open(DOS_CONF).read() + crlf.join(['', '[autoexec]',
        'mount c /workspace/toolchain', 'mount d ' + DOSWORK, 'mount e /workspace',
        'd:', 'judge.bat', ''])
    open(DOSWORK + '/judge.conf', 'w', newline='').write(conf)
    done = DOSWORK + '/jdone.txt'
    if os.path.exists(done):
        os.remove(done)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    t0 = time.time()
    p = subprocess.Popen([DOSBOX, '-conf', DOSWORK + '/judge.conf'], env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    while time.time() - t0 < timeout:
        if os.path.exists(done) or p.poll() is not None:
            break
        time.sleep(0.3)
    if p.poll() is None:
        p.kill()
    p.wait()
    return time.time() - t0


def repo_dirty_note():
    """Warn when ags206/src has uncommitted edits (the repo is shared)."""
    try:
        r = run(['git', '-C', REPO, 'status', '--porcelain', '--', VER + '/src'])
        lines = [l for l in r.stdout.splitlines() if l.strip()]
        if lines:
            return '%d uncommitted change(s) in %s/src at build time: %s' % (
                len(lines), VER, '; '.join(lines[:5]))
    except Exception:
        pass
    return None


def build_engine(force=False, verbose=False):
    """Sync sources and run make in DOSBox when needed. Returns (ran, log)."""
    _sync_sources()
    if force:
        # a forced rebuild removes the objects (build.mk has no clean target)
        for f in os.listdir(BUILD_SRC):
            if f.lower().endswith('.o'):
                os.remove(os.path.join(BUILD_SRC, f))
    stale, missing = _build_state()
    if not force and not stale and not missing:
        return False, ''
    note = repo_dirty_note()
    if note:
        sys.stderr.write('[judge] NOTE: ' + note + '\n')
    logp = os.path.join(DOSWORK, 'JBUILD.LOG')
    if os.path.exists(logp):
        os.remove(logp)
    t = _run_dosbox(['cd d:\\ags206\\src', 'run2 d:\\jbuild.log make -f ..\\build.mk'],
                    timeout=900.0)
    log = ''
    for cand in ('JBUILD.LOG', 'jbuild.log'):
        p = os.path.join(DOSWORK, cand)
        if os.path.exists(p):
            log = open(p, errors='replace').read()
            break
    if verbose:
        sys.stderr.write('[build %.1fs, log %d bytes]\n' % (t, len(log)))
    return True, log


# --------------------------------------------------------------------------
# original image: sections, symbol tables, disassembly
# --------------------------------------------------------------------------
_sections = None


def image_sections():
    global _sections
    if _sections is not None:
        return _sections
    out = run(['objdump', '-h', ORIG]).stdout
    secs = []
    for line in out.splitlines():
        m = re.match(r'\s*(\d+)\s+(\.\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)', line)
        if m:
            name = m.group(2)
            size = int(m.group(3), 16)
            vma = int(m.group(4), 16)
            secs.append({'idx': int(m.group(1)), 'name': name, 'size': size, 'vma': vma})
    _sections = secs
    return secs


def classify_orig_addr(v):
    """T if v lies in .text, G if in another loaded section, else None."""
    for s in image_sections():
        if s['vma'] <= v < s['vma'] + s['size']:
            return 'T' if s['name'] == '.text' else 'G'
    return None


def load_orig_symbols():
    syms = {}
    if os.path.exists(SYMBOLS):
        for line in open(SYMBOLS):
            line = line.strip()
            if not line or ';' not in line:
                continue
            n, s, e = line.split(';')
            syms[n] = (int(s), int(e))
    return syms


def load_extra_symbols():
    """Address ranges from judge_symbols_206.json (flat or under "symbols")."""
    if os.path.exists(EXTRA_SYMBOLS):
        try:
            d = json.load(open(EXTRA_SYMBOLS))
        except Exception:
            return {}
        out = {}
        src = d.get('symbols', d) if isinstance(d, dict) else {}
        for k, v in src.items():
            if k.startswith('_'):
                continue
            if isinstance(v, (list, tuple)) and len(v) == 2:
                out[k] = (int(str(v[0]), 0), int(str(v[1]), 0))
        return out
    return {}


def load_aliases():
    """export name -> internal function name (for object symbol lookup)."""
    if os.path.exists(EXTRA_SYMBOLS):
        try:
            d = json.load(open(EXTRA_SYMBOLS))
            a = d.get('aliases', {})
            if isinstance(a, dict):
                return a
        except Exception:
            pass
    return {}


def load_export_starts():
    """name -> start address (VMA) of 2.06 script-export functions."""
    out = {}
    try:
        ec = json.load(open(EXPORT_CHAIN))
        regs = ec['versions']['2.06']['registrations']
        for r in regs:
            if r.get('kind') == 'function':
                out[r['name']] = int(r['address'], 16)
    except Exception:
        pass
    return out


# --------------------------------------------------------------------------
# object side: symbol tables, relocations, disassembly
# --------------------------------------------------------------------------
def list_objects():
    d = BUILD_SRC
    if not os.path.isdir(d):
        return []
    return sorted(os.path.join(d, f) for f in os.listdir(d)
                  if f.lower().endswith('.o'))


_obj_sym_cache = {}


def object_symbol_table(path):
    """dict symbol -> (section_index, offset) for defined symbols of one object."""
    if path in _obj_sym_cache:
        return _obj_sym_cache[path]
    out = run(['objdump', '-t', path]).stdout
    syms = {}
    rx = re.compile(r'^\[\s*\d+\]\(sec\s+(-?\d+)\)\(fl\s+0x[0-9a-f]+\)\(ty\s+\d+\)\(scl\s+(\d+)\)\s*\(nx\s+\d+\)\s+0x([0-9a-fA-F]+)\s+(\S+)\s*$')
    for line in out.splitlines():
        m = rx.match(line)
        if not m:
            continue
        sec = int(m.group(1))
        scl = int(m.group(2))
        off = int(m.group(3), 16)
        name = m.group(4)
        if scl == 3:      # section symbol
            continue
        if sec <= 0:
            continue
        syms.setdefault(name, (sec, off))
    _obj_sym_cache[path] = syms
    return syms


def symbol_matches(sym, want):
    if sym == want or sym == '_' + want:
        return True
    for p in (want, '_' + want):
        if sym.startswith(p + '__'):
            return True
    return False


def find_object_symbol(name):
    """Return list of (objpath, sym, sec, offset) candidates."""
    cands = []
    for path in list_objects():
        for sym, (sec, off) in object_symbol_table(path).items():
            if symbol_matches(sym, name):
                cands.append((path, sym, sec, off))
    # prefer .text (sec 1)
    cands.sort(key=lambda c: (c[2] != 1, len(c[1])))
    return cands


def text_symbol_offsets(objpath):
    offs = sorted({off for (sec, off) in object_symbol_table(objpath).values() if sec == 1})
    return offs


def find_obj_end(objpath, offset):
    offs = text_symbol_offsets(objpath)
    for o in offs:
        if o > offset:
            return o
    return None


def parse_objdump_insns(out):
    """Parse objdump -d / -dr output.

    Returns list of dicts: addr, bytes(hex string), text, relocs [(addr, type, rest)]."""
    insns = []
    cur = None
    rx_insn = re.compile(r'^\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)$')
    rx_cont = re.compile(r'^\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*$')
    rx_rel = re.compile(r'^\t\t\t\s*([0-9a-f]+):\s+(\S+)\s+(.*)$')
    for line in out.splitlines():
        m = rx_insn.match(line)
        if m:
            cur = {'addr': int(m.group(1), 16), 'bytes': m.group(2).replace(' ', ''),
                   'text': m.group(3).strip(), 'relocs': []}
            insns.append(cur)
            continue
        m = rx_cont.match(line)
        if m and cur is not None:
            # objdump splits instructions longer than 7 bytes over several
            # lines; the continuation carries only the remaining raw bytes
            cur['bytes'] += m.group(2).replace(' ', '')
            continue
        m = rx_rel.match(line)
        if m and cur is not None:
            cur['relocs'].append((int(m.group(1), 16), m.group(2), m.group(3).strip()))
    return insns


# --------------------------------------------------------------------------
# symbol kind resolution for object relocations
# --------------------------------------------------------------------------
_archives = None
_archive_syms = None


def archive_paths():
    global _archives
    if _archives is not None:
        return _archives
    cands = []
    for sub in ('allegro', 'libamp', 'jgmod', 'seer'):
        for d in ('LIB', 'lib'):
            p = os.path.join(BUILD_TREE, 'deps', sub, d)
            if os.path.isdir(p):
                for f in os.listdir(p):
                    if f.lower().endswith('.a'):
                        cands.append(os.path.join(p, f))
    for f in ('libc.a', 'libm.a', 'libgcc.a', 'libstdcxx.a', 'libgpp.a', 'libdbg.a'):
        for base in ('/workspace/toolchain/djgpp/lib', '/workspace/toolchain/djgpp/lib/gcc-lib/djgpp/2.81'):
            p = os.path.join(base, f)
            if os.path.exists(p):
                cands.append(p)
    _archives = cands
    return cands


ARCHIVE_CACHE = os.environ.get('AGS_ARCHIVE_CACHE', '/workspace/doswork/judge_archive_syms.json')


def _archive_cache_key():
    parts = []
    for a in archive_paths():
        st = os.stat(a)
        parts.append('%s:%d:%d' % (a, st.st_size, int(st.st_mtime)))
    return '|'.join(parts)


def archive_symbol_kind(sym):
    """T/G from nm over the dependency archives, or None (cached on disk)."""
    global _archive_syms
    if _archive_syms is None:
        key = _archive_cache_key()
        cached = None
        try:
            cached = json.load(open(ARCHIVE_CACHE))
        except Exception:
            cached = None
        if cached and cached.get('key') == key:
            _archive_syms = cached.get('syms', {})
        else:
            _archive_syms = {}
            rx = re.compile(r'^[0-9a-fA-F]+\s+([A-Za-z])\s+(\S+)\s*$')
            for a in archive_paths():
                out = run(['nm', a]).stdout
                for line in out.splitlines():
                    m = rx.match(line)
                    if not m:
                        continue
                    kind = m.group(1)
                    nm = m.group(2)
                    if nm in _archive_syms:
                        continue
                    if kind in ('T', 't', 'W'):
                        _archive_syms[nm] = 'T'
                    elif kind in ('D', 'd', 'B', 'b', 'R', 'r', 'C', 'G', 'S', 's', 'V', 'v'):
                        _archive_syms[nm] = 'G'
            try:
                json.dump({'key': key, 'syms': _archive_syms}, open(ARCHIVE_CACHE, 'w'))
            except Exception:
                pass
    return _archive_syms.get(sym)


def reloc_kind(rel_sym, own_obj):
    """Classify a relocation's target as T (code) or G (data)."""
    s = rel_sym.strip()
    # objdump prints "symbol+addend" / "symbol-0xaddend" / ".data-0x...".
    base = re.split(r'[+\-]', s, 1)[0]
    if base.startswith('.text') or base == '.text':
        return 'T'
    if base.startswith('.'):
        return 'G'
    # defined in the same object?
    tab = object_symbol_table(own_obj)
    if base in tab:
        sec = tab[base][0]
        return 'T' if sec == 1 else 'G'
    # defined in another engine object?
    for path in list_objects():
        t = object_symbol_table(path)
        if base in t:
            return 'T' if t[base][0] == 1 else 'G'
    k = archive_symbol_kind(base)
    if k:
        return k
    return None


# --------------------------------------------------------------------------
# normalization
# --------------------------------------------------------------------------
HEX = re.compile(r'0x[0-9a-fA-F]+')
BRANCH = re.compile(r'^(j\w+|call)\s+(.*)$')
PAD_LEA = re.compile(r'^lea\s+(\w+),\[(\w+)(\+0x0)?\]$')
PAD_MOV = re.compile(r'^mov\s+(\w+),(\w+)$')


def collapse(s):
    return re.sub(r'\s+', ' ', s.strip())


def pad_kind(text):
    t = text.strip()
    if t == 'nop':
        return 'nop'
    m = PAD_LEA.match(t)
    if m and m.group(1) == m.group(2):
        return 'lea'
    m = PAD_MOV.match(t)
    if m and m.group(1) == m.group(2):
        return 'mov'
    return None


def classify_value_tokens(s):
    """Value-based classification of immediates (the project's normalization).

    - an address inside .text               -> T
    - an address inside another image section -> G
    - anything else (below 0x1000, outside the image, negative displacement,
      or a constant displacement inside a [...] memory operand) -> verbatim.

    The original image never uses absolute [0x...] addressing (measured: 0
    occurrences in its .text), so a token inside brackets is a displacement.
    """
    def sub(mo):
        if mo.start() > 0 and s[mo.start() - 1] == '-':
            return mo.group(0)
        pre = s[:mo.start()]
        if pre.count('[') > pre.count(']'):
            return mo.group(0)
        v = int(mo.group(0), 16)
        c = classify_orig_addr(v)
        return c if c else mo.group(0)
    return HEX.sub(sub, s)


def normalize_target_text(text):
    s = collapse(text)
    m = BRANCH.match(s)
    if m:
        op = m.group(2).strip()
        if re.match(r'^0x[0-9a-fA-F]+$', op):
            return m.group(1) + ' T'
        return s
    return classify_value_tokens(s)


def normalize_object_text(text, insn, own_obj, notes):
    s = collapse(text)
    m = BRANCH.match(s)
    if m:
        op = m.group(2).strip()
        if re.match(r'^(0x)?[0-9a-fA-F]+(\s*<[^>]*>)?$', op):
            return m.group(1) + ' T'
        return s
    if not insn['relocs']:
        return classify_value_tokens(s)
    raw = bytes.fromhex(insn['bytes']) if insn['bytes'] else b''
    for (raddr, rtype, rsym) in insn['relocs']:
        off = raddr - insn['addr']
        val = None
        if 0 <= off and off + 4 <= len(raw):
            val = int.from_bytes(raw[off:off + 4], 'little')
        kind = reloc_kind(rsym, own_obj)
        if kind is None:
            kind = 'T' if m else 'G'
            notes.append('unresolved relocation symbol %r -> guessed %s' % (rsym, kind))
        tokens = list(HEX.finditer(s))      # recompute: s changes every round
        hit = None
        if val is not None:
            want = '0x%x' % val
            cands = [t for t in tokens if t.group(0).lower() == want]
            if cands:
                # if the patched dword is the last 4 bytes of the instruction
                # it is the trailing immediate; otherwise it is the first
                # operand (e.g. the address in "mov DWORD PTR ds:A,0").
                at_end = (off >= 0 and off + 4 == len(raw))
                hit = cands[-1] if at_end else cands[0]
            else:
                notes.append('reloc %s (%s): stored value %s not found in %r'
                             % (rsym, rtype, want, s))
        if hit is None:
            # fallback: a >= 0x1000 token (the relocated address)
            big = [t for t in tokens if int(t.group(0), 16) >= 0x1000]
            hit = big[-1] if big else None
        if hit is None:
            notes.append('reloc %s (%s): no immediate token to replace in %r' % (rsym, rtype, s))
            continue
        s = s[:hit.start()] + kind + s[hit.end():]
    # remaining (non-relocated) immediates follow the same value-based rule as
    # the original side, so a constant that happens to fall in the .text VMA
    # range normalizes the same way on both sides
    return classify_value_tokens(s)


def make_item(addr, bytes_hex, text, normalized):
    pk = pad_kind(normalized)
    return {'addr': addr, 'bytes': bytes_hex, 'text': text,
            'norm': normalized, 'pad': pk is not None, 'pad_kind': pk,
            'nbytes': len(bytes_hex) // 2 if bytes_hex else 0}


# --------------------------------------------------------------------------
# extraction
# --------------------------------------------------------------------------
def target_text_bounds():
    for s in image_sections():
        if s['name'] == '.text':
            return s['vma'], s['vma'] + s['size']
    raise SystemExit('no .text section in ' + ORIG)


def measure_target_end(start, hint=0):
    """Disassemble forward from 'start' and return the reachable code end.

    The ranges in orig/ac_symbols.txt were transferred from 2.05 and several
    ends are off by a few bytes (measured: stopmusic, update_music_volume,
    mainloop).  The original image has no indirect jumps or jump tables
    (measured: 0 in the whole .text), so a reachability walk from the entry
    gives the exact end of the function.
    """
    tvma, tend = target_text_bounds()
    window = max(0x2000, (hint or 0) * 2 + 0x200)
    end = None
    insns = []
    for _ in range(7):
        stop = min(tend, start + window)
        out = run(['objdump', '-d', '--disassembler-options=intel', '--section=.text',
                   '--start-address=%d' % start, '--stop-address=%d' % stop, ORIG]).stdout
        insns = parse_objdump_insns(out)
        end = object_code_end(insns, start)
        if end is None:
            return None, insns
        if end < stop - 16 or stop >= tend:
            break
        window *= 2
    return end, insns


def extract_target(start, end, insns=None):
    if insns is None:
        out = run(['objdump', '-d', '--disassembler-options=intel', '--section=.text',
                   '--start-address=%d' % start, '--stop-address=%d' % (end + 1), ORIG]).stdout
        insns = parse_objdump_insns(out)
    else:
        insns = [i for i in insns if start <= i['addr'] <= end]
    items = []
    for i in insns:
        items.append(make_item(i['addr'], i['bytes'], i['text'],
                               normalize_target_text(i['text'])))
    return items


JCC = re.compile(r'^j(?!mp$)\w+$')
TARGET_RE = re.compile(r'^(?:0x)?([0-9a-fA-F]+)\b')


def object_code_end(insns, entry):
    """End address of the function by reachability from its entry point.

    DJGPP keeps string literals in .text right after the function code, and a
    COFF object carries no function size, so a linear disassembly runs into
    that data.  The engine object has no indirect jumps/jump tables (measured),
    so a simple reachability walk from the entry gives the exact code end.
    """
    idx_by_addr = {}
    for k, i in enumerate(insns):
        idx_by_addr.setdefault(i['addr'], k)
    if entry not in idx_by_addr:
        return None
    seen = set()
    stack = [idx_by_addr[entry]]
    end = entry
    while stack:
        k = stack.pop()
        if k in seen or k >= len(insns):
            continue
        seen.add(k)
        it = insns[k]
        nbytes = len(it['bytes']) // 2
        end = max(end, it['addr'] + nbytes)
        text = collapse(it['text'])
        parts = text.split(None, 1)
        mn = parts[0] if parts else ''
        operand = parts[1] if len(parts) > 1 else ''
        if mn in ('ret', 'retn', 'retf', 'hlt', 'int3', 'ud2'):
            continue
        if mn == 'call':
            stack.append(k + 1)
            continue
        if mn == 'jmp':
            m = TARGET_RE.match(operand)
            if m:
                t = int(m.group(1), 16)
                if t in idx_by_addr:
                    stack.append(idx_by_addr[t])
            continue
        if JCC.match(mn):
            m = TARGET_RE.match(operand)
            if m:
                t = int(m.group(1), 16)
                if t in idx_by_addr:
                    stack.append(idx_by_addr[t])
            stack.append(k + 1)
            continue
        stack.append(k + 1)
    return end


def extract_object(objpath, sym, start, end):
    out = run(['objdump', '-dr', '--disassembler-options=intel', '--section=.text',
               '--start-address=%d' % start, '--stop-address=%d' % end, objpath]).stdout
    insns = parse_objdump_insns(out)
    notes = []
    # trim the disassembly to the function's real code extent (reachability)
    code_end = object_code_end(insns, start)
    if code_end is not None:
        dropped = [i for i in insns if i['addr'] >= code_end]
        if dropped:
            notes.append('%d trailing non-code instructions (data after the function) ignored'
                         % len(dropped))
        insns = [i for i in insns if i['addr'] < code_end]
    items = []
    for i in insns:
        items.append(make_item(i['addr'], i['bytes'], i['text'],
                               normalize_object_text(i['text'], i, objpath, notes)))
    return items, notes


def trim_pads(items):
    """Return (leading_pads, body, trailing_pads)."""
    a = 0
    while a < len(items) and items[a]['pad']:
        a += 1
    b = len(items)
    while b > a and items[b - 1]['pad']:
        b -= 1
    return items[:a], items[a:b], items[b:]


def pad_summary(items):
    d = {}
    for it in items:
        if it['pad']:
            k = '%s [%dB]' % (collapse(it['text']), it['nbytes'])
            d[k] = d.get(k, 0) + 1
    return dict(sorted(d.items()))


def strip_pads(body):
    strict = []
    for idx, it in enumerate(body):
        if not it['pad']:
            strict.append((idx, it))
    return strict


# --------------------------------------------------------------------------
# main
# --------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function', help='function name (internal, export or mangled symbol)')
    ap.add_argument('--range', dest='range', default=None,
                    help='target address range START-END (hex with 0x, or decimal), inclusive')
    ap.add_argument('--rebuild', action='store_true', help='force a rebuild of the engine')
    ap.add_argument('--no-build', action='store_true', help='never run the compiler')
    ap.add_argument('--json', action='store_true', help='emit a JSON result')
    ap.add_argument('--context', type=int, default=2, help='context instructions around a mismatch')
    ap.add_argument('--quiet', action='store_true', help='only print the verdict line')
    args = ap.parse_args()
    res = {'function': args.function, 'verdict': 'error', 'notes': []}
    out_json = lambda: print(json.dumps(res, indent=2)) if args.json else None

    def fail(msg):
        res['verdict'] = 'error'
        res['error'] = msg
        if args.json:
            out_json()
        else:
            print('ERROR: ' + msg, file=sys.stderr)
        sys.exit(2)

    # 1. build -------------------------------------------------------------
    if not args.no_build:
        if args.rebuild or not os.path.isdir(BUILD_SRC):
            try:
                ran, log = build_engine(force=args.rebuild)
            except Exception as e:
                fail('build failed to start: %s' % e)
            for line in log.splitlines():
                if re.search(r'\berror\b|\bError\b|undefined reference|warning:', line):
                    res['notes'].append('compiler: ' + line)
            res['build_ran'] = ran
            if ran and re.search(r'\berror\b|undefined reference', log):
                fail('compile error:\n' + log[-4000:])
        else:
            # incremental: rebuild only if sources are newer than objects
            try:
                _sync_sources()
                stale, missing = _build_state()
                if stale or missing:
                    ran, log = build_engine(force=False)
                    res['build_ran'] = ran
                    for line in log.splitlines():
                        if re.search(r'\berror\b|\bError\b|undefined reference|warning:', line):
                            res['notes'].append('compiler: ' + line)
                    if ran and re.search(r'\berror\b|undefined reference', log):
                        fail('compile error:\n' + log[-4000:])
            except Exception as e:
                fail('build step failed: %s' % e)

    # 2. object symbol -----------------------------------------------------
    cands = find_object_symbol(args.function)
    lookup_name = args.function
    if not cands:
        alias = load_aliases().get(args.function)
        if alias:
            cands = find_object_symbol(alias)
            if cands:
                lookup_name = alias
                res['notes'].append('object symbol looked up via alias %s -> %s'
                                    % (args.function, alias))
    if not cands:
        if args.function in load_extra_symbols().get('__never__', []):
            pass
        hint = ''
        al = load_export_starts()
        if args.function in al:
            hint = (' (%s is a 2.06 script-export name; its implementation is in '
                    'aclient code such as acdialog.cpp or the C library, not in the engine object)'
                    % args.function)
        fail('function %r not found in any built object under %s (not compiled? static inlined?%s)'
             % (args.function, BUILD_SRC, hint))
    if len(cands) > 1 and [c[1] for c in cands].count(cands[0][1]) == len(cands):
        pass
    objpath, sym, sec, off = cands[0]
    if len(cands) > 1:
        res['notes'].append('multiple object symbols matched: ' +
                            ', '.join('%s@%s' % (c[1], os.path.basename(c[0])) for c in cands[:6]))
    res['object'] = objpath
    res['object_symbol'] = sym
    res['object_offset'] = hex(off)

    obj_end = find_obj_end(objpath, off)
    if obj_end is None:
        # no following symbol: use a generous window
        obj_end = off + 0x8000

    # 3. target range ------------------------------------------------------
    t_insns = None
    table_end = None
    if args.range:
        m = re.match(r'^\s*(0x[0-9a-fA-F]+|\d+)\s*[-:]\s*(0x[0-9a-fA-F]+|\d+)\s*$', args.range)
        if not m:
            fail('bad --range %r (want START-END, e.g. 0x8cde-0x90c4)' % args.range)
        t_start, t_end = int(m.group(1), 0), int(m.group(2), 0)
        range_src = 'explicit --range'
    else:
        syms = load_orig_symbols()
        extra = load_extra_symbols()
        if args.function in extra:
            t_start, table_end = extra[args.function]
            range_src = 'judge_symbols_206.json'
        elif args.function in syms:
            t_start, table_end = syms[args.function]
            range_src = 'orig/ac_symbols.txt'
        else:
            starts = load_export_starts()
            if args.function in starts:
                t_start = starts[args.function]
                range_src = 'export_chain.json'
            else:
                fail('no address range for %r: not in ac_symbols.txt, not in %s, '
                     'not an export, and no --range given' % (args.function, EXTRA_SYMBOLS))
        hint = (table_end - t_start) if table_end is not None else (obj_end - off)
        meas_end, t_insns = measure_target_end(t_start, hint)
        if meas_end is None:
            if table_end is None:
                table_end = min(t_start + (obj_end - off) - 1,
                                target_text_bounds()[1] - 1)
                res['notes'].append('target end inferred from object size')
            t_end = table_end
            t_insns = None
            range_src += ' (end from table, reachability failed)'
        else:
            t_end = meas_end - 1
            if table_end is not None and table_end != t_end:
                res['notes'].append('end in %s was 0x%x, corrected to 0x%x '
                                    '(code end measured on the original)' % (range_src, table_end, t_end))
                range_src += ' (end measured)'
            elif table_end is None:
                range_src += ' + code end measured'
            if t_insns:
                first = collapse(t_insns[0]['text'])
                if first != 'push ebp' and pad_kind(first) is None:
                    res['notes'].append('target entry %s does not look like a function prologue: %r'
                                        % (hex(t_start), first))
    res['target_range'] = [hex(t_start), hex(t_end)]
    res['range_source'] = range_src

    # 4. extract -----------------------------------------------------------
    tgt = extract_target(t_start, t_end, t_insns)
    if any(i['text'].startswith('.byte') for i in tgt):
        res['notes'].append('target range ends/cuts inside an instruction (.byte) -- '
                            'use --range to pin the range if this looks wrong')
    obj, obj_notes = extract_object(objpath, sym, off, obj_end)
    res['notes'].extend(obj_notes)
    if not tgt:
        fail('no instructions disassembled for target range %s' % res['target_range'])
    if not obj:
        fail('no instructions disassembled for object %s at %#x' % (objpath, off))

    # 5. trim padding ------------------------------------------------------
    t_lead, t_body, t_trail = trim_pads(tgt)
    o_lead, o_body, o_trail = trim_pads(obj)
    t_strict = strip_pads(t_body)
    o_strict = strip_pads(o_body)

    res['target_insns'] = len(t_strict)
    res['object_insns'] = len(o_strict)
    res['target_bytes'] = sum(i['nbytes'] for i in tgt)
    res['object_bytes'] = sum(i['nbytes'] for i in obj)

    # padding report
    pad = {
        'target': pad_summary(t_body),
        'object': pad_summary(o_body),
        'target_all': pad_summary(tgt),
        'object_all': pad_summary(obj),
        'target_leading': sum(i['nbytes'] for i in t_lead),
        'target_trailing': sum(i['nbytes'] for i in t_trail),
        'object_leading': sum(i['nbytes'] for i in o_lead),
        'object_trailing': sum(i['nbytes'] for i in o_trail),
        'target_body_pads': sum(1 for i in t_body if i['pad']),
        'object_body_pads': sum(1 for i in o_body if i['pad']),
    }
    pad['encoding_differs'] = (pad['target'] != pad['object'])
    # do the pads sit in the same gaps between strict instructions?
    def pad_gaps(body):
        gaps = {}
        si = 0
        for it in body:
            if it['pad']:
                gaps[si] = gaps.get(si, 0) + it['nbytes']
            else:
                si += 1
        return gaps
    tg, og = pad_gaps(t_body), pad_gaps(o_body)
    pad['gap_layout_same'] = (tg == og)
    if tg != og:
        diffs = []
        for k in sorted(set(tg) | set(og)):
            if tg.get(k, 0) != og.get(k, 0):
                diffs.append({'after_insn': k, 'target_pad_bytes': tg.get(k, 0),
                              'object_pad_bytes': og.get(k, 0)})
        pad['gap_diffs'] = diffs
    res['padding'] = pad

    # 6. compare -----------------------------------------------------------
    t_norms = [(it, idx) for idx, (_, it) in enumerate(t_strict)]
    o_norms = [(it, idx) for idx, (_, it) in enumerate(o_strict)]

    first_diff = None
    n = min(len(t_strict), len(o_strict))
    for k in range(n):
        if t_strict[k][1]['norm'] != o_strict[k][1]['norm']:
            first_diff = k
            break
    if first_diff is None and len(t_strict) != len(o_strict):
        first_diff = n

    if first_diff is None:
        res['verdict'] = 'match'
        if args.json:
            out_json()
        elif args.quiet:
            print('MATCH %s (%d insns)' % (args.function, len(t_strict)))
        else:
            print('MATCH  %s' % args.function)
            print('  target : %s  %s..%s  %d insns  (%d bytes)' % (
                range_src, hex(t_start), hex(t_end), len(t_strict),
                sum(i['nbytes'] for i in tgt)))
            print('  object : %s  %s  %d insns  (%d bytes)' % (
                os.path.basename(objpath), sym, len(o_strict),
                sum(i['nbytes'] for i in obj)))
            print('  normalized instruction streams identical (%d insns)' % len(t_strict))
            _print_padding(pad)
            if res['notes']:
                print('  notes  : ' + '; '.join(res['notes']))
        sys.exit(0)

    # mismatch
    res['verdict'] = 'mismatch'
    res['first_diff_index'] = first_diff
    if first_diff < len(t_strict) and first_diff < len(o_strict):
        t_idx, ti = t_strict[first_diff]
        o_idx, oi = o_strict[first_diff]
        res['first_diff'] = {
            'index': first_diff,
            'target': {'addr': hex(ti['addr']), 'text': ti['text'], 'norm': ti['norm']},
            'object': {'addr': hex(oi['addr']), 'text': oi['text'], 'norm': oi['norm']},
        }
    else:
        if first_diff < len(t_strict):
            t_idx, ti = t_strict[first_diff]
            res['first_diff'] = {'index': first_diff,
                                 'target': {'addr': hex(ti['addr']), 'text': ti['text'], 'norm': ti['norm']},
                                 'object': None, 'note': 'target has more instructions'}
        else:
            o_idx, oi = o_strict[first_diff]
            res['first_diff'] = {'index': first_diff,
                                 'target': None,
                                 'object': {'addr': hex(oi['addr']), 'text': oi['text'], 'norm': oi['norm']},
                                 'note': 'object has more instructions'}

    # full diff for the report
    a = [it['norm'] for _, it in t_strict]
    b = [it['norm'] for _, it in o_strict]
    diff_lines = list(difflib.unified_diff(
        a, b, fromfile='original:%s' % args.function,
        tofile='built:%s' % sym, lineterm='', n=args.context))

    # compact list of differing regions (target instruction index / address)
    regions = []
    if True:
        sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == 'equal':
                continue
            r = {'kind': tag, 'target_insns': [i1, i2], 'built_insns': [j1, j2]}
            if i1 < len(t_strict):
                r['target_from'] = hex(t_strict[i1][1]['addr'])
            if i2 > i1 and i2 - 1 < len(t_strict):
                r['target_to'] = hex(t_strict[i2 - 1][1]['addr'])
            if j1 < len(o_strict):
                r['built_from'] = hex(o_strict[j1][1]['addr'])
            regions.append(r)
    res['differing_regions'] = regions

    if args.json:
        res['diff'] = diff_lines[:200]
        out_json()
    else:
        print('MISMATCH  %s' % args.function)
        print('  target : %s  %s..%s  %d insns  (%d bytes)' % (
            range_src, hex(t_start), hex(t_end), len(t_strict),
            sum(i['nbytes'] for i in tgt)))
        print('  object : %s  %s  %d insns  (%d bytes)' % (
            os.path.basename(objpath), sym, len(o_strict),
            sum(i['nbytes'] for i in obj)))
        print('  first difference at normalized instruction #%d' % first_diff)
        lo = max(0, first_diff - args.context)
        hi = min(max(len(t_strict), len(o_strict)), first_diff + args.context + 1)
        print('  %-5s %-10s %-34s | %-10s %s' % ('#', 'orig@', 'original', 'built@', 'built'))
        for k in range(lo, hi):
            ta = ('%s' % hex(t_strict[k][1]['addr'])) if k < len(t_strict) else '-'
            tt = t_strict[k][1]['text'] if k < len(t_strict) else '-'
            oa = ('%s' % hex(o_strict[k][1]['addr'])) if k < len(o_strict) else '-'
            ot = o_strict[k][1]['text'] if k < len(o_strict) else '-'
            mark = '>>' if k == first_diff else '  '
            print('%s %-4d %-10s %-34s | %-10s %s' % (mark, k, ta, tt[:34], oa, ot))
        if len(t_strict) != len(o_strict):
            print('  length differs: target %d insns, object %d insns'
                  % (len(t_strict), len(o_strict)))
        print('  differing regions: %d' % len(regions))
        for r in regions[:6]:
            print('    %-8s target insns %d..%d (%s..%s)  built insns %d..%d'
                  % (r['kind'], r['target_insns'][0], r['target_insns'][1],
                     r.get('target_from', '-'), r.get('target_to', '-'),
                     r['built_insns'][0], r['built_insns'][1]))
        if len(regions) > 6:
            print('    ... (%d more regions)' % (len(regions) - 6))
        _print_padding(pad)
        if res['notes']:
            print('  notes  : ' + '; '.join(res['notes']))
        print('  normalized diff (padding excluded, %d lines):' % len(diff_lines))
        for line in diff_lines[:80]:
            print('    ' + line)
        if len(diff_lines) > 80:
            print('    ... (%d more lines)' % (len(diff_lines) - 80))
    sys.exit(1)


def _print_padding(pad):
    def fmt(d):
        return ', '.join('%s x%d' % (k, v) for k, v in sorted(d.items())) or 'none'
    print('  padding (in-function): target %s | object %s'
          % (fmt(pad['target']), fmt(pad['object'])))
    print('  padding (outside):     target leading %dB trailing %dB | object leading %dB trailing %dB'
          % (pad['target_leading'], pad['target_trailing'],
             pad['object_leading'], pad['object_trailing']))
    if pad['target'] == pad['object']:
        print('  padding: same encoding and placement on both sides')
    else:
        print('  padding: differs (reported separately, not counted as a code mismatch)')
        if not pad.get('gap_layout_same', True):
            for d in pad.get('gap_diffs', [])[:8]:
                print('           after insn %d: target %d pad bytes, object %d pad bytes'
                      % (d['after_insn'], d['target_pad_bytes'], d['object_pad_bytes']))


if __name__ == '__main__':
    main()
JUDGE_PY
cat > ci_tools/sweep.py <<'SWEEP_PY'
#!/usr/bin/env python3
"""FULL-TREE MATCH SWEEP for AGS 2.06 (branch pre250).

For every symbol in ags206/orig/ac_symbols_resolved.txt (name;start;end, VMA
in ac.coff) compares the compiled function in /workspace/doswork/ags206/src/*.O
against the original ac.coff, using the same extraction / normalization /
padding rules as /workspace/tools/judge.py.

Both sides are disassembled FROM THE FUNCTION START ADDRESS (a linear full
.text disassembly goes out of sync at inline string literals).
Names that exist in several objects (static functions in different files) are
evaluated against EVERY object candidate; the best verdict wins.

Output: summary on stdout, optional --json / --tsv reports.
"""
import argparse
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import judge as J  # noqa: E402

RESOLVED = os.environ['AGS_SYMBOLS']


def load_resolved():
    out = []
    for line in open(RESOLVED):
        line = line.strip()
        if not line or ';' not in line:
            continue
        p = line.split(';')
        if len(p) < 3:
            continue
        try:
            out.append((p[0], int(p[1]), int(p[2])))
        except ValueError:
            continue
    return out


TVMA, TEND = J.target_text_bounds()

# ---- target side: disassembly from the function start (cached per start) ----
_tgt_cache = {}


def orig_from(start, hint=0):
    """Disassemble the original from start; return (insns, end)."""
    if start in _tgt_cache:
        insns, end = _tgt_cache[start]
        if end is not None:
            return insns, end
    window = max(0x2000, (hint or 0) * 2 + 0x200)
    insns = []
    end = None
    for _ in range(7):
        stop = min(TEND, start + window)
        out = J.run(['objdump', '-d', '--disassembler-options=intel',
                     '--section=.text', '--start-address=%d' % start,
                     '--stop-address=%d' % stop, J.ORIG]).stdout
        insns = J.parse_objdump_insns(out)
        end = J.object_code_end(insns, start)
        if end is None:
            break
        if end < stop - 16 or stop >= TEND:
            break
        window *= 2
    _tgt_cache[start] = (insns, end)
    return insns, end


def extract_target(start, end):
    insns, _ = orig_from(start, end - start)
    sub = [i for i in insns if start <= i['addr'] <= end]
    return [J.make_item(i['addr'], i['bytes'], i['text'],
                        J.normalize_target_text(i['text'])) for i in sub]


# ---- object side: disassembly from the symbol offset (cached) ----
_obj_cache = {}


def extract_object(objpath, off, end):
    key = (objpath, off, end)
    if key not in _obj_cache:
        out = J.run(['objdump', '-dr', '--disassembler-options=intel',
                     '--section=.text', '--start-address=%d' % off,
                     '--stop-address=%d' % end, objpath]).stdout
        insns = J.parse_objdump_insns(out)
        notes = []
        code_end = J.object_code_end(insns, off)
        if code_end is not None:
            dropped = [i for i in insns if i['addr'] >= code_end]
            if dropped:
                notes.append('%d trailing non-code instructions ignored' % len(dropped))
            insns = [i for i in insns if i['addr'] < code_end]
        items = [J.make_item(i['addr'], i['bytes'], i['text'],
                             J.normalize_object_text(i['text'], i, objpath, notes))
                 for i in insns]
        _obj_cache[key] = (items, notes)
    return _obj_cache[key]


def compare_one(name, start, end, cand):
    """Compare against one object candidate. Returns result dict."""
    objpath, sym, sec, off = cand
    res = {'object': os.path.basename(objpath), 'object_symbol': sym,
           'object_offset': off}
    obj_end = J.find_obj_end(objpath, off)
    if obj_end is None:
        obj_end = off + 0x8000
    obj, notes = extract_object(objpath, off, obj_end)
    if notes:
        res['obj_notes'] = notes
    tgt = extract_target(start, end)
    if not tgt:
        res.update(status='error', error='no target instructions')
        return res
    if not obj:
        res.update(status='error', error='no object instructions')
        return res

    t_lead, t_body, t_trail = J.trim_pads(tgt)
    o_lead, o_body, o_trail = J.trim_pads(obj)
    t_strict = J.strip_pads(t_body)
    o_strict = J.strip_pads(o_body)

    res['target_insns'] = len(t_strict)
    res['object_insns'] = len(o_strict)
    res['target_bytes'] = sum(i['nbytes'] for i in tgt)
    res['object_bytes'] = sum(i['nbytes'] for i in obj)
    def _pk(k):
        return k if isinstance(k, str) else ('%s/%dB' % k)
    pad = {
        'target_infn': {_pk(k): v for k, v in J.pad_summary(t_body).items()},
        'object_infn': {_pk(k): v for k, v in J.pad_summary(o_body).items()},
        'target_leading': sum(i['nbytes'] for i in t_lead),
        'object_leading': sum(i['nbytes'] for i in o_lead),
        'target_trailing': sum(i['nbytes'] for i in t_trail),
        'object_trailing': sum(i['nbytes'] for i in o_trail),
    }
    pad['encoding_differs'] = (pad['target_infn'] != pad['object_infn'])

    def pad_gaps(body):
        gaps = {}
        si = 0
        for it in body:
            if it['pad']:
                gaps[si] = gaps.get(si, 0) + it['nbytes']
            else:
                si += 1
        return gaps
    tg, og = pad_gaps(t_body), pad_gaps(o_body)
    pad['gap_layout_same'] = (tg == og)
    res['padding'] = pad

    first_diff = None
    n = min(len(t_strict), len(o_strict))
    for k in range(n):
        if t_strict[k][1]['norm'] != o_strict[k][1]['norm']:
            first_diff = k
            break
    if first_diff is None and len(t_strict) != len(o_strict):
        first_diff = n

    if first_diff is None:
        res['status'] = 'match'
        res['padding_diff'] = (not pad['gap_layout_same']) or pad['encoding_differs']
        return res

    res['status'] = 'mismatch'
    res['first_diff_index'] = first_diff
    if first_diff < len(t_strict) and first_diff < len(o_strict):
        ti = t_strict[first_diff][1]
        oi = o_strict[first_diff][1]
        res['first_diff'] = {
            'target': {'addr': ti['addr'], 'text': ti['text'], 'norm': ti['norm']},
            'object': {'addr': oi['addr'], 'text': oi['text'], 'norm': oi['norm']},
        }
    elif first_diff < len(t_strict):
        ti = t_strict[first_diff][1]
        res['first_diff'] = {'target': {'addr': ti['addr'], 'text': ti['text'], 'norm': ti['norm']},
                             'object': None,
                             'note': 'original has more instructions (%d vs %d)' % (len(t_strict), len(o_strict))}
    else:
        oi = o_strict[first_diff][1]
        res['first_diff'] = {'target': None,
                             'object': {'addr': oi['addr'], 'text': oi['text'], 'norm': oi['norm']},
                             'note': 'built has more instructions (%d vs %d)' % (len(t_strict), len(o_strict))}
    return res


def judge_one(name, start, end):
    res = {'name': name, 'start': start, 'end': end}
    cands = J.find_object_symbol(name)
    if not cands:
        res['status'] = 'not_in_objects'
        return res
    # measure target end by reachability (like judge.py)
    insns, meas = orig_from(start, end - start)
    if meas is not None and meas != end + 1:
        res['table_end'] = end
        res['measured_end'] = meas - 1
        end = meas - 1
    best = None
    tried = []
    for cand in cands:
        r = compare_one(name, start, end, cand)
        tried.append({'object': r.get('object'), 'status': r.get('status')})
        if best is None:
            best = r
        else:
            def rank(x):
                return (0 if x.get('status') == 'match' else 1,
                        x.get('first_diff_index', 10 ** 9),
                        x.get('object', ''))
            if rank(r) < rank(best):
                best = r
        if best.get('status') == 'match':
            break
    res.update(best)
    res['name'] = name
    res['start'] = start
    res['end'] = end
    if len(cands) > 1:
        res['object_candidates'] = tried
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=None)
    ap.add_argument('--tsv', default=None)
    ap.add_argument('--only', default=None)
    ap.add_argument('--quiet', action='store_true')
    args = ap.parse_args()

    syms = load_resolved()
    if args.only:
        syms = [s for s in syms if s[0] == args.only]
    t0 = time.time()
    results = []
    for (name, s, e) in syms:
        try:
            r = judge_one(name, s, e)
        except Exception as ex:
            r = {'name': name, 'start': s, 'end': e, 'status': 'error',
                 'error': '%s: %s' % (type(ex).__name__, ex)}
        results.append(r)
        if not args.quiet and r['status'] != 'match':
            st = r['status']
            if st == 'mismatch':
                fd = r.get('first_diff') or {}
                print('MISMATCH %-28s @%-4s T:%s | O:%s' % (
                    name, r.get('first_diff_index'),
                    ((fd.get('target') or {}).get('text') or '-')[:36],
                    ((fd.get('object') or {}).get('text') or '-')[:36]))
            else:
                print('%-14s %s %s' % (st, name, r.get('error', '')))
    elapsed = time.time() - t0

    from collections import Counter
    cnt = Counter(r['status'] for r in results)
    total = len(results)
    n_match = cnt.get('match', 0)
    insn_t = sum(r.get('target_insns', 0) for r in results if r['status'] in ('match', 'mismatch'))
    insn_m = sum(r.get('target_insns', 0) for r in results if r['status'] == 'match')
    n_eng = cnt.get('match', 0) + cnt.get('mismatch', 0)
    print('')
    print('=== SWEEP RESULT (%d symbols, %.1fs) ===' % (total, elapsed))
    for k in sorted(cnt):
        print('  %-16s %d' % (k, cnt[k]))
    print('  engine functions (in objects): %d' % n_eng)
    print('  functions matched: %d/%d = %.2f%%' % (n_match, n_eng, 100.0 * n_match / n_eng if n_eng else 0))
    if insn_t:
        print('  instructions in matched functions: %d/%d = %.2f%%'
              % (insn_m, insn_t, 100.0 * insn_m / insn_t))

    if args.json:
        json.dump({'generated': time.strftime('%Y-%m-%d %H:%M:%S'),
                   'total': total, 'counts': dict(cnt),
                   'engine_functions': n_eng,
                   'functions_matched': n_match,
                   'insn_total': insn_t, 'insn_matched': insn_m,
                   'results': results}, open(args.json, 'w'), indent=1)
    if args.tsv:
        with open(args.tsv, 'w') as fh:
            fh.write('name\tstatus\ttarget_insns\tobject_insns\tfirst_diff\ttarget_text\tobject_text\tnote\n')
            for r in results:
                fd = r.get('first_diff') or {}
                tt = (fd.get('target') or {}).get('text', '')
                ot = (fd.get('object') or {}).get('text', '')
                note = fd.get('note', '') or r.get('error', '')
                fh.write('%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                    r['name'], r['status'], r.get('target_insns', ''),
                    r.get('object_insns', ''), r.get('first_diff_index', ''),
                    tt.replace('\t', ' '), ot.replace('\t', ' '), note.replace('\t', ' ')))


if __name__ == '__main__':
    main()
SWEEP_PY
cat > ci_tools/dosrun.py <<'DOSRUN_PY'
#!/usr/bin/env python3
"""Run a .bat inside headless DOSBox-Staging and wait for its done marker.

usage: dosrun.py <doswork> <toolchain_root> <bat> <done> [timeout_seconds]

<toolchain_root>/djgpp is mounted as C: (djgpp.env derives DJDIR from a
directory literally named DJGPP), <doswork> as D:.  DOS uppercases every name
it creates on the Linux host, so the done marker is looked up
case-insensitively (TRAPS #12).
"""
import os
import subprocess
import sys
import time

BASE_CONF = """[sdl]
output=surface
autolock=false
waitonerror=false

[dosbox]
memsize=64
machine=svga_s3

[cpu]
core=normal
cputype=486_slow
cycles=fixed 30000

[sblaster]
sbtype=none

[render]
scaler=none
"""


def find_ci(dirpath, name):
    want = name.lower()
    try:
        for f in os.listdir(dirpath):
            if f.lower() == want:
                return os.path.join(dirpath, f)
    except OSError:
        pass
    return None


def main():
    if len(sys.argv) < 5:
        sys.exit('usage: dosrun.py <doswork> <toolchain_root> <bat> <done> [timeout]')
    doswork, tc, bat, done = sys.argv[1:5]
    timeout = float(sys.argv[5]) if len(sys.argv) > 5 else 900.0
    dosbox = os.path.join(tc, 'dosbox', 'dosbox')
    libdir = os.path.join(tc, 'dosbox', 'lib')
    if not os.path.exists(dosbox):
        sys.exit('DOSBox binary not found: ' + dosbox)
    conf = os.path.join(doswork, 'run.conf')
    with open(conf, 'w', newline='') as fh:
        fh.write(BASE_CONF.replace('\n', '\r\n'))
        fh.write('\r\n[autoexec]\r\n')
        fh.write('mount c %s\r\n' % tc)
        fh.write('mount d %s\r\n' % doswork)
        fh.write('d:\r\n')
        fh.write(bat + '\r\n')
        fh.write('exit\r\n')
    old = find_ci(doswork, done)
    if old:
        os.remove(old)
    outlog = os.path.join(doswork, 'dosbox_out.log')
    env = dict(os.environ)
    env['SDL_VIDEODRIVER'] = 'dummy'
    env['SDL_AUDIODRIVER'] = 'dummy'
    env['LD_LIBRARY_PATH'] = libdir + ':' + env.get('LD_LIBRARY_PATH', '')
    t0 = time.time()
    with open(outlog, 'wb') as lf:
        p = subprocess.Popen([dosbox, '-conf', conf], env=env, cwd=doswork,
                             stdout=lf, stderr=subprocess.STDOUT)
        while time.time() - t0 < timeout:
            if find_ci(doswork, done) or p.poll() is not None:
                break
            time.sleep(0.3)
        if p.poll() is None:
            p.kill()
        p.wait()
    elapsed = time.time() - t0
    hit = find_ci(doswork, done)
    print('dosbox: %s -> done=%s in %.1fs (exit=%s)' % (bat, bool(hit), elapsed, p.returncode))
    if not hit:
        try:
            tail = open(outlog, 'rb').read()[-3000:].decode('utf-8', 'replace')
            print('--- dosbox_out.log tail ---')
            print(tail)
        except OSError:
            pass
        sys.exit('DOSBox did not finish %s within %.0fs' % (bat, timeout))


if __name__ == '__main__':
    main()
DOSRUN_PY
python3 -m py_compile ci_tools/judge.py ci_tools/sweep.py ci_tools/dosrun.py
wc -l ci_tools/*.py
