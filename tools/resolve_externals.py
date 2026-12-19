#!/usr/bin/env python3
"""Resolve external / unknown call targets in a stripped DJGPP COFF engine image.

The engine images (ags-2xx/ac.coff) are stripped DJGPP COFF with no relocation
information, so a direct `call` has only a raw address and data references have
no names.  This tool resolves such call targets DETERMINISTICALLY by matching
normalised instruction signatures against candidate object files / archives
(the recompiled engine objects and the engine's library dependencies).

Usage
-----
  resolve_externals.py --image <engine.coff> --symbols <known_symbols.txt>
      --candidate <object.o|archive.a> [--candidate ...]
      [--type-archive <archive.a>]... [--report report.json]
      [--out-symbols added_symbols.txt] [--min-score 0.55]
      [--max-window-insns 4096] [--quiet]

Inputs
------
  --image          stripped engine COFF image (e.g. ags-206/ac.coff)
  --symbols        known symbol list, one `name;start_decimal;end_decimal` per line
                   (the repository's ac_symbols.txt format)
  --candidate      relocatable COFF object (.o) or archive (.a) holding candidate
                   functions (recompiled engine TUs, dependency libraries)
  --type-archive   archive(s) used only to classify undefined symbols as code vs
                   data (default: the DJGPP libc/libm/libgpp/libstdcxx in the
                   toolchain if present).  Never used as match candidates.

How a call site is resolved
---------------------------
1.  The engine .text is disassembled with objdump (intel syntax, no raw insn)
    and every direct `call <numeric>` site is collected.  Sites whose target
    lies inside a known symbol's range are skipped ("already known").
2.  The engine side is normalised EXACTLY like tools/symtransfer.py does
    (symtransfer.normalise: address inside .text -> T, other address -> G,
    immediates below 0x1000 kept verbatim).  NOP-equivalent padding spellings
    are canonicalised and removed, and the function's trailing padding is
    dropped at the last `ret`.
3.  Candidate objects are patched: every COFF relocation in .text is replaced
    by a sentinel address (a relocation whose target is code -> TGT inside the
    image's .text range; a relocation whose target is data -> GSENT outside the
    image's .text range) and the patched copy is disassembled.  Both sides are
    then normalised with the SAME symtransfer.normalise() call and the same
    text_vma/text_size, so `call T` / `mov ds:G` tokens are directly comparable.
    The candidate's function body is its symbol range truncated at the last
    `ret`; the engine's window starts at the call target (no end is known).
4.  A target is matched when a candidate's whole normalised body equals the
    engine window prefix (EXACT) or, failing that, when a 3-gram vote + difflib
    similarity finds a close candidate (MODIFIED, residual differences listed).

The output is a JSON report:
  * `targets`    one entry per distinct unresolved target: resolved name, raw
                  mangled symbol, confidence score, status and evidence
                  (matched instruction count, residual differences, alternates)
  * `call_sites` the same resolution keyed by every call-site address
  * `stats`      counts and timings
No name is ever emitted without a score.

Scoring
-------
  quality   = 1.0 for an exact full-body match, else the token similarity ratio
  support   = min(1.0, candidate_instruction_count / 4.0)
  uniqueness= 1.0 / number of distinct candidate names tied at the best quality
  confidence= round(quality * support * uniqueness, 3)
A resolution is ACCEPTED when confidence >= --min-score and (EXACT or
quality >= 0.80).  Lower-scoring identifications are reported as `candidate`.

Only standard library + objdump/ar.  Reads candidates read-only; writes only
into the report/out-symbols paths and the cache dir under /workspace/work/.
"""
import argparse
import bisect
import collections
import difflib
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symtransfer  # reuse the project's exact normalisation rules

CACHE_DIR = os.environ.get("RESOLVE_CACHE", "/workspace/work/resolve_cache")
COFF_MACHINE_I386 = 0x14C
PSEUDO_SYMBOLS = {".text", "gcc2_compiled.", "___gnu_compiled_cplusplus",
                  "___gnu_compiled_c"}
RELOC_PC32 = 0x14   # IMAGE_REL_I386_REL32 / DISP32 (PC-relative call/jmp)
RELOC_DIR32 = 0x06  # IMAGE_REL_I386_DIR32 (absolute address)
MAX_WINDOW_BYTES = 32768

CALL_RE = re.compile(r"^call\s+(?:0x)?([0-9a-f]+)$")
DIRECT_BRANCH_RE = re.compile(r"^(call|jmp|j[a-z]+|loop[a-z]*)\s+(?:0x)?([0-9a-f]+)$")


# --------------------------------------------------------------------------
# small helpers
# --------------------------------------------------------------------------
def run_objdump(args):
    p = subprocess.run(["objdump"] + args, capture_output=True, text=True)
    return p.stdout


def disassemble(path, section=".text", start=None, stop=None):
    """Disassemble a COFF file with objdump, returning [(addr, text)]."""
    cmd = ["-d", "--no-show-raw-insn", "--disassembler-options=intel"]
    if section:
        cmd.append("--section=" + section)
    if start is not None:
        cmd.append("--start-address=%d" % start)
    if stop is not None:
        cmd.append("--stop-address=%d" % stop)
    cmd.append(path)
    out = run_objdump(cmd)
    ins = []
    for line in out.splitlines():
        m = symtransfer.INSTR_RE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        text = re.sub(r"<[^>]*>", "", m.group(2))
        text = re.sub(r"\s+", " ", text).strip()
        if text:
            ins.append((addr, text))
    return ins


_NOP_MOV_RE = re.compile(r"^(?:mov|xchg)\s+(e?[a-z]{2}),(e?[a-z]{2})$")
_NOP_LEA_RE = re.compile(r"^lea\s+(e?[a-z]{2}),\[(e?[a-z]{2})(?:\+0x0)?\]$")


def is_nop(tok):
    """True for every 1..4-byte alignment/NOP spelling GCC 2.8.1 emits."""
    if tok == "nop" or tok.startswith("nop "):
        return True
    m = _NOP_MOV_RE.match(tok)
    if m is not None and m.group(1) == m.group(2):
        return True
    m = _NOP_LEA_RE.match(tok)
    if m is not None and m.group(1) == m.group(2):
        return True
    return False


def display_name(symbol):
    """Readable name from a DJGPP/GCC 2.x mangled symbol.

    _vga256                 -> vga256
    _DisplaySpeech__FPcii   -> DisplaySpeech
    __sc_strcat__FPcT0      -> _sc_strcat
    ___sc_displayspeech__FiPc -> __sc_displayspeech
    _set__15InterfaceButtoniiiii -> set
    """
    s = symbol[1:] if symbol.startswith("_") else symbol
    i = s.find("__", 1)
    if i > 0:
        s = s[:i]
    # C++ ctor/dtor cfront mangling: __<len><Name>  ->  Name
    m = re.match(r"^__(\d+)(.+)$", s)
    if m and len(m.group(2)) == int(m.group(1)):
        s = m.group(2)
    return s


# --------------------------------------------------------------------------
# COFF parsing / patching
# --------------------------------------------------------------------------
def parse_coff(data):
    """Parse a DJGPP i386 COFF object/executable.  Returns (sections, symbols)."""
    if len(data) < 20:
        return None
    machine, nscns, timdat, symptr, nsyms, optsz, flags = struct.unpack_from("<HHIIIHH", data, 0)
    if machine != COFF_MACHINE_I386:
        return None
    secs = []
    off = 20 + optsz
    for i in range(nscns):
        if off + (i + 1) * 40 > len(data):
            break
        s = data[off + i * 40: off + (i + 1) * 40]
        name = s[:8].split(b"\0")[0].decode("latin1", "replace")
        paddr, vaddr, size, scnptr, relptr, lnnoptr = struct.unpack_from("<IIIIII", s, 8)
        nreloc, nlnno = struct.unpack_from("<HH", s, 32)
        secs.append(dict(name=name, vaddr=vaddr, size=size, scnptr=scnptr,
                         relptr=relptr, nreloc=nreloc))
    syms = [None] * nsyms
    strbase = symptr + nsyms * 18
    i = 0
    while i < nsyms:
        eoff = symptr + i * 18
        if eoff + 18 > len(data):
            break
        e = data[eoff:eoff + 18]
        raw = e[:8]
        val, scn, ty = struct.unpack_from("<IHH", e, 8)
        scl, naux = e[16], e[17]
        if raw[:4] == b"\0\0\0\0":
            so = struct.unpack_from("<I", raw, 4)[0]
            nm = data[strbase + so:].split(b"\0")[0].decode("latin1", "replace") if strbase + so < len(data) else ""
        else:
            nm = raw.split(b"\0")[0].decode("latin1", "replace")
        syms[i] = dict(name=nm, value=val, sec=scn, type=ty, scl=scl, naux=naux)
        i += 1 + naux
    return secs, syms


def iter_archive(path):
    """Yield (member_name, bytes) from a COFF/Unix ar archive."""
    data = open(path, "rb").read()
    if not data.startswith(b"!<arch>\n"):
        return
    pos = 8
    longnames = b""
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        pos += 60
        if hdr[58:60] != b"`\n":
            break
        raw_name = hdr[:16].decode("latin1").rstrip()
        try:
            size = int(hdr[48:58].decode("latin1").strip() or "0")
        except ValueError:
            break
        body = data[pos:pos + size]
        pos += size + (size & 1)
        if raw_name == "//":
            longnames = body
            continue
        if raw_name in ("/", "/ ", "__.SYMDEF", "__.SYMDEF SORTED"):
            continue
        if raw_name.startswith("/") and raw_name[1:].isdigit():
            off = int(raw_name[1:])
            nm = longnames[off:].split(b"/\n")[0].split(b"\0")[0].decode("latin1", "replace")
        else:
            nm = raw_name.rstrip("/")
        yield nm, body


def iter_objects(path):
    """Yield (label, bytes) for a .o file or every COFF member of an archive."""
    data = open(path, "rb").read()
    if data.startswith(b"!<arch>\n"):
        base = os.path.basename(path)
        for nm, body in iter_archive(path):
            if len(body) >= 20 and struct.unpack_from("<H", body, 0)[0] == COFF_MACHINE_I386:
                yield "%s:%s" % (base, nm), body
    else:
        yield os.path.basename(path), data


def load_type_db(paths, quell):
    """Collect defined symbol names -> 'code' / 'data' from archives/objects."""
    code, data = set(), set()
    for p in paths:
        if not p or not os.path.exists(p):
            continue
        st = os.stat(p)
        key = hashlib.sha1(("%s|%d|%d" % (p, st.st_size, st.st_mtime_ns)).encode()).hexdigest()[:16]
        os.makedirs(CACHE_DIR, exist_ok=True)
        cp = os.path.join(CACHE_DIR, "typedb_%s.json" % key)
        if os.path.exists(cp):
            try:
                d = json.load(open(cp))
                code.update(d.get("code", []))
                data.update(d.get("data", []))
                continue
            except Exception:
                pass
        before = len(code)
        for _label, body in iter_objects(p):
            parsed = parse_coff(body)
            if not parsed:
                continue
            secs, syms = parsed
            for s in syms:
                if not s or s["sec"] == 0 or s["scl"] not in (1, 2):
                    continue
                if s["sec"] > len(secs):
                    continue
                sname = secs[s["sec"] - 1]["name"]
                if ".text" in sname:
                    code.add(s["name"])
                elif sname not in (".eh_fram", ".ctor", ".dtor"):
                    data.add(s["name"])
        try:
            json.dump({"code": sorted(code), "data": sorted(data)}, open(cp, "w"))
        except Exception:
            pass
    quell("type-db: %d code symbols, %d data symbols" % (len(code), len(data)))
    return code, data


def patch_object(data, secs, syms, params, code_syms, data_syms, stats):
    """Return patched bytes with every .text reloc field replaced by a sentinel.

    Code relocation  -> TGT  (an address inside the image .text range  -> T)
    Data relocation  -> GSENT (an address outside the image .text range -> G)
    PC-relative call/jmp -> displacement to TGT.
    """
    buf = bytearray(data)
    text_idx = None
    for i, s in enumerate(secs, 1):
        if s["name"] == ".text":
            text_idx = i
            break
    if text_idx is None:
        return None
    tgt = params["TGT"]
    gsent = params["GSENT"]
    for s in secs:
        if s["name"] != ".text":
            continue
        for j in range(s["nreloc"]):
            roff = s["relptr"] + j * 10
            if roff + 10 > len(data):
                break
            va, idx, ty = struct.unpack_from("<IIH", data, roff)
            stats["relocs"] += 1
            if ty == RELOC_PC32:
                val = tgt - (va + 4)
            elif ty == RELOC_DIR32:
                sym = syms[idx] if idx < len(syms) else None
                is_code = False
                if sym is not None:
                    if sym["sec"] == text_idx:
                        is_code = True
                    elif sym["sec"] == 0:
                        is_code = (sym["name"] in code_syms) and (sym["name"] not in data_syms)
                val = tgt if is_code else gsent
            else:
                stats["unknown_relocs"][ty] += 1
                continue
            foff = s["scnptr"] + va
            if foff + 4 <= len(buf):
                struct.pack_into("<I", buf, foff, val & 0xFFFFFFFF)
    return buf


# --------------------------------------------------------------------------
# candidate database
# --------------------------------------------------------------------------
class CandidateDB:
    def __init__(self):
        self.cands = []            # dict(symbol, name, source, addr, tokens)
        self.prefix = collections.defaultdict(list)
        self.shingle = collections.defaultdict(list)
        self.shingles_built = False

    def add(self, symbol, source, addr, tokens):
        if not tokens:
            return
        cid = len(self.cands)
        self.cands.append(dict(symbol=symbol, name=display_name(symbol),
                               source=source, addr=addr, tokens=tokens))
        k = min(4, len(tokens))
        self.prefix[tuple(tokens[:k])].append(cid)

    def build_shingles(self):
        if self.shingles_built:
            return
        for cid, c in enumerate(self.cands):
            toks = c["tokens"]
            if len(toks) < 3:
                continue
            seen = set()
            for i in range(len(toks) - 2):
                sh = (toks[i], toks[i + 1], toks[i + 2])
                if sh not in seen:
                    seen.add(sh)
                    self.shingle[sh].append(cid)
        self.shingles_built = True


_CANON_CACHE = {}


def canon_token(text, params, side, obj_text_size=None):
    """Normalise one instruction exactly as symtransfer does, plus the object-side
    bridge for direct branches (bare small targets are layout-relative).

    The result depends only on the instruction text (and the fixed image
    parameters), so it is memoised: a 700 KB .text has far fewer distinct
    instruction strings than instructions.
    """
    key = (side, obj_text_size, text)
    got = _CANON_CACHE.get(key)
    if got is not None:
        return got
    raw = text
    if side == "obj":
        m = DIRECT_BRANCH_RE.match(raw)
        if m:
            try:
                v = int(m.group(2), 16)
            except ValueError:
                v = None
            if v is not None and 0 <= v < obj_text_size:
                raw = "%s 0x%x" % (m.group(1), params["TGT"])
    out = symtransfer.normalise(raw, params["text_vma"], params["text_size"])
    _CANON_CACHE[key] = out
    return out


def obj_canon_stream(ins, params, obj_text_size):
    toks = [canon_token(t, params, "obj", obj_text_size) for _a, t in ins]
    # truncate at the function's last `ret`, then drop NOP padding
    lastret = -1
    for i, t in enumerate(toks):
        if t == "ret" or t.startswith("ret "):
            lastret = i
    if lastret >= 0:
        toks = toks[:lastret + 1]
    return [t for t in toks if not is_nop(t)]


def engine_canon_window(ins, params):
    toks, addrs = [], []
    for a, t in ins:
        s = canon_token(t, params, "eng")
        if is_nop(s):
            continue
        toks.append(s)
        addrs.append(a)
    return toks, addrs


def add_candidate_object(db, label, body, params, code_syms, data_syms, stats, quell):
    parsed = parse_coff(body)
    if not parsed:
        return
    secs, syms = parsed
    text_idx = None
    for i, s in enumerate(secs, 1):
        if s["name"] == ".text":
            text_idx = i
            text = s
            break
    if text_idx is None or text["size"] == 0:
        return
    patched = patch_object(body, secs, syms, params, code_syms, data_syms, stats)
    if patched is None:
        return
    os.makedirs(CACHE_DIR, exist_ok=True)
    key = hashlib.sha1(bytes(patched)).hexdigest()[:16]
    ppath = os.path.join(CACHE_DIR, "patched_%s_%s.o" % (
        re.sub(r"[^A-Za-z0-9_.-]", "_", label), key))
    if not os.path.exists(ppath):
        open(ppath, "wb").write(patched)
    ins = disassemble(ppath, section=".text")
    index = {a: i for i, (a, _t) in enumerate(ins)}
    obj_text_size = text["size"]
    starts = {}
    # pass 1: external/static symbols; pass 2: COFF C_LABEL (scl 6) symbols.
    # GCC 2.8.1 emits deferred inline functions and global-object constructors
    # (`___10GameStruct`, `_is_valid_object__Fi`) as C_LABEL symbols, so they
    # are real candidate functions even though their storage class is 6.
    for allowed in ((2, 3), (6,)):
        for s in syms:
            if not s or s["sec"] is None:
                continue
            if s["sec"] != text_idx:
                continue
            if s["scl"] not in allowed:
                continue
            nm = s["name"]
            if nm in PSEUDO_SYMBOLS or nm.startswith(".") or "compiled" in nm:
                continue
            if allowed == (6,):
                # C_LABEL may be a deferred-inline/ctor function (_putpixel,
                # ___10GameStruct) or an inner code label (L49, LC0, .L..).
                # Only underscore-prefixed names are function-like.
                if not nm.startswith("_"):
                    continue
            if s["value"] >= obj_text_size:
                continue
            starts.setdefault(s["value"], nm)
    ordered = sorted(starts)
    for k, st in enumerate(ordered):
        en = ordered[k + 1] if k + 1 < len(ordered) else obj_text_size
        if st in index:
            i0 = index[st]
            rng = [(a, t) for a, t in ins[i0:] if a < en]
        else:
            rng = disassemble(ppath, section=".text", start=text["vaddr"] + st,
                              stop=text["vaddr"] + en)
        toks = obj_canon_stream(rng, params, obj_text_size)
        db.add(starts[st], label, st, toks)
        stats["candidate_functions"] += 1
        stats["candidate_insns"] += len(toks)


# --------------------------------------------------------------------------
# matching
# --------------------------------------------------------------------------
def resolve_window(W, db, min_ratio=0.80):
    """Return (list of scored candidates, mode).  Each item: dict(cid, quality, exact)."""
    if not W:
        return [], None
    exact = []
    seen = set()
    for k in (1, 2, 3, 4):
        if len(W) < k:
            break
        for cid in db.prefix.get(tuple(W[:k]), ()):
            if cid in seen:
                continue
            seen.add(cid)
            C = db.cands[cid]["tokens"]
            if not (len(C) == k or (k == 4 and len(C) >= 4)):
                continue
            if len(C) <= len(W) and W[:len(C)] == C:
                exact.append(dict(cid=cid, quality=1.0, exact=True))
    if exact:
        return exact, "exact"

    # fuzzy: vote with 3-grams from the start of the engine window
    if not db.shingles_built:
        db.build_shingles()
    Wt = W[:min(len(W), 80)]
    votes = collections.Counter()
    for i in range(len(Wt) - 2):
        for cid in db.shingle.get((Wt[i], Wt[i + 1], Wt[i + 2]), ()):
            votes[cid] += 1
    # short candidates (<=2 tokens) via 2-token prefix, and candidates whose
    # first 4 instructions are identical (a strong opening even when a later
    # switch jump table decodes differently on the two sides)
    if len(Wt) >= 2:
        for cid in db.prefix.get(tuple(Wt[:2]), ()):
            if len(db.cands[cid]["tokens"]) <= 2:
                votes[cid] = max(votes[cid], 1)
    if len(Wt) >= 4:
        for cid in db.prefix.get(tuple(Wt[:4]), ())[:20]:
            votes[cid] = max(votes[cid], 3)
    top = [cid for cid, _v in votes.most_common(10)]
    scored = []
    best_q = -1.0
    for cid in top:
        C = db.cands[cid]["tokens"]
        if len(C) > len(W):
            Wf = W
        else:
            Wf = W[:len(C)]
        # cheap upper bound of the similarity ratio before the expensive matcher
        if len(C) * 2 < len(Wf) or len(Wf) * 2 < len(C):
            continue
        cc, cw = collections.Counter(C), collections.Counter(Wf)
        common = sum(min(cc[t], cw[t]) for t in cc)
        if common == 0:
            continue
        qbound = 2.0 * common / (len(C) + len(Wf))
        # a fuzzy match is only accepted at ratio >= min_ratio (0.80)
        if qbound < 0.82 or qbound < best_q - 0.05:
            continue
        if abs(len(C) - len(Wf)) > max(8, 0.20 * len(C)):
            continue
        r = difflib.SequenceMatcher(None, C, Wf, autojunk=False).ratio()
        scored.append(dict(cid=cid, quality=round(r, 4), exact=False))
        if r > best_q:
            best_q = r
    scored.sort(key=lambda x: -x["quality"])
    return scored[:6], "fuzzy"


def evaluate(W, Waddrs, scored, mode, min_score):
    """Turn scored candidates into the report entry with score + evidence."""
    if not scored:
        return None
    best_q = scored[0]["quality"]
    tied = [s for s in scored if abs(s["quality"] - best_q) <= 0.01]
    names = {db_name(s["cid"]) for s in tied}
    top = scored[0]
    c = CAND_DB.cands[top["cid"]]
    C = c["tokens"]
    Wf = W[:len(C)] if len(C) <= len(W) else W
    sm = difflib.SequenceMatcher(None, C, Wf, autojunk=False)
    matched = sum(b.size for b in sm.get_matching_blocks())
    residuals = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        residuals.append(dict(op=tag, candidate=list(C[i1:i2])[:8], engine=list(Wf[j1:j2])[:8]))
    support = min(1.0, len(C) / 4.0)
    uniqueness = 1.0 / max(1, len(names))
    conf = round(top["quality"] * support * uniqueness, 3)
    accepted = conf >= min_score and (top["exact"] or top["quality"] >= 0.80)
    exact_end = Waddrs[len(C) - 1] if (top["exact"] and len(C) <= len(Waddrs)) else None
    return dict(
        cid=top["cid"],
        name=c["name"],
        symbol=c["symbol"],
        source=c["source"],
        candidate_addr=c["addr"],
        confidence=conf,
        quality=top["quality"],
        mode=mode,
        status="resolved" if accepted else "candidate",
        matched_insns=matched,
        candidate_insns=len(C),
        residual_count=len(residuals),
        residuals=residuals[:5],
        alternates=[dict(name=CAND_DB.cands[s["cid"]]["name"],
                         symbol=CAND_DB.cands[s["cid"]]["symbol"],
                         source=CAND_DB.cands[s["cid"]]["source"],
                         score=round(s["quality"], 4))
                    for s in scored if s["cid"] != top["cid"]][:4],
        end_addr=exact_end,
    )


def db_name(cid):
    return CAND_DB.cands[cid]["name"]


# --------------------------------------------------------------------------
# engine side
# --------------------------------------------------------------------------
def load_symbols(path):
    syms = []
    for line in open(path):
        line = line.strip()
        if not line or ";" not in line:
            continue
        p = line.split(";")
        try:
            syms.append((p[0], int(p[1]), int(p[2])))
        except (ValueError, IndexError):
            continue
    syms.sort(key=lambda x: x[1])
    return syms


class Coverage:
    def __init__(self, syms):
        self.syms = sorted(syms, key=lambda x: x[1])
        self.starts = [s for _n, s, _e in self.syms]

    def lookup(self, addr):
        """Return (name, is_exact_start) if addr is inside/at a known symbol."""
        i = bisect.bisect_right(self.starts, addr) - 1
        j = i
        found = None
        while j >= 0 and j >= i - 8:
            name, s, e = self.syms[j]
            if s <= addr <= e:
                if addr == s:
                    return name, True
                if found is None:
                    found = (name, False)
            j -= 1
        return found if found else (None, False)


def main():
    global CAND_DB
    ap = argparse.ArgumentParser(description=__doc__.split("Usage")[0].strip())
    ap.add_argument("--image", required=True, help="stripped engine COFF image")
    ap.add_argument("--symbols", required=True, help="known symbol list (name;start;end)")
    ap.add_argument("--candidate", action="append", default=[],
                    help="candidate object (.o) or archive (.a); repeatable")
    ap.add_argument("--type-archive", action="append", default=[],
                    help="archive(s) used only to classify external symbols as code/data")
    ap.add_argument("--report", help="write JSON report here")
    ap.add_argument("--out-symbols", help="write accepted exact symbols (name;start;end)")
    ap.add_argument("--min-score", type=float, default=0.55)
    ap.add_argument("--max-window-insns", type=int, default=4096)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    t0 = time.time()
    log = (lambda *a: None) if args.quiet else (lambda *a: print(*a, file=sys.stderr))

    # ---- engine image parameters ----------------------------------------
    secs = symtransfer.sections(args.image)
    if ".text" not in secs:
        sys.exit("no .text section in " + args.image)
    tsize, tvma, _toff = secs[".text"]
    params = dict(
        text_vma=tvma,
        text_size=tsize,
        TGT=tvma + min(0x4000, tsize // 2),
        GSENT=tvma + tsize + 0x1000,
    )
    if params["TGT"] < 0x1000:
        params["TGT"] = 0x8000
    log("image .text: vma=0x%x size=0x%x  (TGT=0x%x GSENT=0x%x)"
        % (tvma, tsize, params["TGT"], params["GSENT"]))

    # ---- known symbols ---------------------------------------------------
    known = load_symbols(args.symbols)
    cov = Coverage(known)
    log("known symbols: %d" % len(known))

    # ---- type database ---------------------------------------------------
    type_paths = list(args.type_archive)
    if not type_paths:
        for cand in ("/workspace/toolchain/djgpp/lib/libc.a",
                     "/workspace/toolchain/djgpp/lib/libm.a",
                     "/workspace/toolchain/djgpp/lib/libgpp.a"):
            if os.path.exists(cand):
                type_paths.append(cand)
    type_paths += [p for p in args.candidate if os.path.exists(p)]
    code_syms, data_syms = load_type_db(type_paths, log)

    # ---- candidate objects ----------------------------------------------
    global CAND_DB
    CAND_DB = CandidateDB()
    stats = dict(relocs=0, unknown_relocs=collections.Counter(),
                 candidate_functions=0, candidate_insns=0)
    for path in args.candidate:
        if not os.path.exists(path):
            log("WARNING: candidate missing: " + path)
            continue
        for label, body in iter_objects(path):
            add_candidate_object(CAND_DB, label, body, params, code_syms, data_syms, stats, log)
    log("candidates: %d functions, %d instructions, %d relocs patched"
        % (stats["candidate_functions"], stats["candidate_insns"], stats["relocs"]))
    if stats["unknown_relocs"]:
        log("WARNING: unpatched reloc types: %s"
            % {hex(k): v for k, v in stats["unknown_relocs"].items()})
    if not CAND_DB.cands:
        sys.exit("no candidate functions found (no --candidate objects with .text symbols)")

    # ---- engine disassembly / call sites --------------------------------
    t1 = time.time()
    eng_ins = disassemble(args.image, section=".text")
    eng_index = {a: i for i, (a, _t) in enumerate(eng_ins)}
    log("engine disassembled: %d instructions in %.1fs" % (len(eng_ins), time.time() - t1))

    calls = []
    for a, t in eng_ins:
        m = CALL_RE.match(t)
        if m:
            calls.append((a, int(m.group(1), 16)))
    # supplement ranges of known symbols that the linear sweep mis-decoded
    extra = []
    for name, s, e in known:
        if s in eng_index:
            continue
        stop = min(tvma + tsize, s + MAX_WINDOW_BYTES)
        for a, t in disassemble(args.image, section=".text", start=s, stop=stop):
            m = CALL_RE.match(t)
            if m:
                extra.append((a, int(m.group(1), 16)))
    calls.extend(extra)
    calls = sorted(set(calls))

    known_sites = 0
    target_sites = collections.defaultdict(list)
    out_of_text = 0
    for site, tgt in calls:
        if cov.lookup(tgt)[0] is not None:
            known_sites += 1
            continue
        if not (tvma <= tgt < tvma + tsize):
            out_of_text += 1
            continue
        target_sites[tgt].append(site)
    log("call sites: %d total (%d already under known symbols, %d out-of-text), "
        "%d unresolved targets" % (len(calls), known_sites, out_of_text, len(target_sites)))

    # ---- resolve each unresolved target ---------------------------------
    known_names = {}
    for name, s, e in known:
        known_names.setdefault(name, set()).add(s)

    t2 = time.time()
    per_range = 0
    target_results = []
    site_rows = []
    max_cand = max(len(c["tokens"]) for c in CAND_DB.cands)
    win_insns = min(args.max_window_insns, max_cand + 128)
    for tgt in sorted(target_sites):
        if tgt in eng_index:
            i = eng_index[tgt]
            raw = eng_ins[i:i + win_insns]
        else:
            per_range += 1
            stop = min(tvma + tsize, tgt + MAX_WINDOW_BYTES)
            raw = disassemble(args.image, section=".text", start=tgt, stop=stop)[:win_insns * 2]
        W, Waddrs = engine_canon_window(raw[:win_insns], params)
        scored, mode = resolve_window(W, CAND_DB)
        res = evaluate(W, Waddrs, scored, mode, args.min_score) if scored else None
        entry = dict(target=tgt, call_sites=target_sites[tgt], resolved_name=None,
                     confidence=None, status="unresolved", evidence=None)
        if res:
            entry.update(
                resolved_name=res["name"], raw_symbol=res["symbol"],
                candidate_source=res["source"], confidence=res["confidence"],
                status=res["status"], evidence=dict(
                    mode=res["mode"], quality=res["quality"],
                    matched_insns=res["matched_insns"],
                    candidate_insns=res["candidate_insns"],
                    residual_count=res["residual_count"],
                    residuals=res["residuals"],
                    alternates=res["alternates"],
                    end_addr=res["end_addr"],
                ))
            starts = known_names.get(res["name"])
            if starts and tgt not in starts:
                entry["name_collides_with_known"] = sorted(starts)
        target_results.append(entry)
        for site in target_sites[tgt]:
            site_rows.append(dict(
                call_site=site, target=tgt,
                resolved_name=entry["resolved_name"],
                confidence=entry["confidence"],
                status=entry["status"],
                evidence=entry["evidence"],
            ))
    log("resolved in %.1fs (%d targets needed per-range disassembly)"
        % (time.time() - t2, per_range))

    # ---- stats -----------------------------------------------------------
    dist = collections.Counter(r["status"] for r in target_results)
    accepted = [r for r in target_results if r["status"] == "resolved"]
    accepted_exact = [r for r in accepted if r["evidence"]["mode"] == "exact"]
    accepted_fuzzy = [r for r in accepted if r["evidence"]["mode"] != "exact"]
    collisions = []
    for r in accepted:
        starts = known_names.get(r["resolved_name"])
        if starts and r["target"] not in starts:
            collisions.append(r["target"])
    summary = dict(
        image=args.image,
        image_text_vma=tvma, image_text_size=tsize,
        known_symbols=len(known),
        candidates=args.candidate,
        candidate_functions=stats["candidate_functions"],
        candidate_instructions=stats["candidate_insns"],
        call_sites_total=len(calls),
        call_sites_already_known=known_sites,
        call_sites_out_of_text=out_of_text,
        unresolved_targets=len(target_sites),
        resolved_targets=dist.get("resolved", 0),
        resolved_targets_exact=len(accepted_exact),
        resolved_targets_fuzzy=len(accepted_fuzzy),
        candidate_only_targets=dist.get("candidate", 0),
        unresolved_target_no_match=dist.get("unresolved", 0),
        accepted_names_colliding_with_known=len(collisions),
        min_score=args.min_score,
        elapsed_s=round(time.time() - t0, 1),
    )
    report = dict(stats=summary, targets=target_results, call_sites=site_rows)
    if args.report:
        with open(args.report, "w") as fh:
            json.dump(report, fh, indent=1)
    if args.out_symbols:
        lines = []
        for r in accepted:
            ev = r["evidence"]
            if ev["mode"] == "exact" and ev["end_addr"] is not None:
                lines.append("%s;%d;%d" % (r["resolved_name"], r["target"], ev["end_addr"]))
        with open(args.out_symbols, "w") as fh:
            fh.write("\n".join(lines) + ("\n" if lines else ""))
        log("wrote %d symbols -> %s" % (len(lines), args.out_symbols))

    print("image: %s" % args.image)
    print("known symbols: %d   candidate functions: %d   candidate insns: %d"
          % (len(known), stats["candidate_functions"], stats["candidate_insns"]))
    print("call sites: %d total, %d already known, %d out-of-text"
          % (len(calls), known_sites, out_of_text))
    print("unresolved targets: %d" % len(target_sites))
    print("  resolved (score >= %.2f): %d  (exact %d, modified/fuzzy %d)"
          % (args.min_score, dist.get("resolved", 0), len(accepted_exact), len(accepted_fuzzy)))
    print("  candidate only (below score / low quality): %d" % dist.get("candidate", 0))
    print("  unresolved (no match): %d" % dist.get("unresolved", 0))
    print("  accepted names colliding with a different known address: %d" % len(collisions))
    print("elapsed: %.1fs" % (time.time() - t0))


if __name__ == "__main__":
    main()
