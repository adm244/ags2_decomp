#!/usr/bin/env python3
import re, struct, subprocess, sys, difflib, collections

HEX_RE = re.compile(r"\b(0x)?([0-9a-f]{2,8})\b")
INSTR_RE = re.compile(r"^\s*([0-9a-f]+):\s+(.*)$")
BRANCH_RE = re.compile(r"^(call|jmp|j[a-z]+|loop\w*)\s+(0x[0-9a-f]+)$")


def sections(path):
    out = subprocess.run(["objdump", "-h", path], capture_output=True, text=True).stdout
    res = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            res[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
    return res


def normalise(text, text_vma, text_size):
    def repl(m):
        raw = m.group(2)
        try:
            val = int(raw, 16)
        except ValueError:
            return m.group(0)
        if len(raw) < 4 and not m.group(1):
            return m.group(0)
        if val < 0x1000:
            return m.group(0)
        if text_vma <= val < text_vma + text_size:
            return "T"
        return "G"
    return HEX_RE.sub(repl, text)


def parse_coff(path):
    d = open(path, "rb").read()
    machine, nscns, timdat, symptr, nsyms, optsz, flags = struct.unpack_from("<HHIIIHH", d, 0)
    secs = []
    off = 20 + optsz
    for i in range(nscns):
        s = d[off + i * 40: off + (i + 1) * 40]
        name = s[:8].split(b"\0")[0].decode(errors="replace")
        paddr, vaddr, size, scnptr, relptr, lnnoptr = struct.unpack_from("<IIIIII", s, 8)
        nreloc, nlnno = struct.unpack_from("<HH", s, 32)
        secs.append(dict(name=name, vaddr=vaddr, size=size, scnptr=scnptr, relptr=relptr, nreloc=nreloc))
    syms = [None] * nsyms
    i = 0
    while i < nsyms:
        e = d[symptr + i * 18: symptr + (i + 1) * 18]
        raw = e[:8]
        val, scn, ty = struct.unpack_from("<IHH", e, 8)
        scl, naux = e[16], e[17]
        if raw[:4] == b"\0\0\0\0":
            so = struct.unpack_from("<I", raw, 4)[0]
            strtab_off = symptr + nsyms * 18 + so
            nm = d[strtab_off:].split(b"\0")[0].decode(errors="replace")
        else:
            nm = raw.split(b"\0")[0].decode(errors="replace")
        syms[i] = dict(name=nm, value=val, sec=scn, type=ty, scl=scl, naux=naux)
        i += 1 + naux
    return d, secs, syms


def patch_object(src, dst):
    d, secs, syms = parse_coff(src)
    buf = bytearray(d)
    text = [s for s in secs if s["name"] == ".text"][0]
    tsize = text["size"]
    data_vma = None
    for s in secs:
        if s["name"] == ".data":
            data_vma = s["vaddr"]
    if data_vma is None:
        data_vma = tsize
    TGT = min(0x8000, max(0x1000, tsize // 2))
    if TGT >= tsize:
        TGT = tsize - 8
    GSENT = data_vma + 0x1000
    for si, s in enumerate(secs):
        if s["name"] != ".text":
            continue
        for j in range(s["nreloc"]):
            va, idx, ty = struct.unpack_from("<IIH", d, s["relptr"] + j * 10)
            sym = syms[idx]
            if sym is None:
                continue
            if ty == 0x14:  # PC-relative (call/jmp)
                val = TGT - (va + 4)
            elif ty == 0x6:  # absolute dir32
                if sym["sec"] == 1:  # defined in .text
                    val = TGT
                else:
                    val = GSENT
            else:
                continue
            struct.pack_into("<I", buf, s["scnptr"] + va, val & 0xffffffff)
    open(dst, "wb").write(buf)
    return dict(tsize=tsize, TGT=TGT, GSENT=GSENT)


def disassemble(path, section=".text"):
    out = subprocess.run(["objdump", "-d", "--no-show-raw-insn", "--disassembler-options=intel",
                          "--section=" + section, path], capture_output=True, text=True).stdout
    ins = []
    for line in out.splitlines():
        m = INSTR_RE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        text = re.sub(r"<[^>]*>", "", m.group(2))
        text = re.sub(r"\s+", " ", text).strip()
        if text:
            ins.append((addr, text))
    return ins


def norm_stream(ins, tvma, tsize, object_side=False):
    res = []
    for a, t in ins:
        n = normalise(t, tvma, tsize)
        if object_side:
            m = BRANCH_RE.match(n)
            if m:
                # direct branch/call with numeric target in text range -> T
                v = int(m.group(2), 16)
                if 0 <= v < tsize:
                    n = m.group(1) + " T"
        res.append(n)
    return res


def main():
    img = "/workspace/ags2_decomp/ags205/orig/ac.coff"
    obj = "/workspace/work/ags205/obj/AC.O"
    patched = "/workspace/work/AC_patched.o"
    info = patch_object(obj, patched)
    print("patch info", info)
    isecs = sections(img)
    tsize, tvma, _ = isecs[".text"]
    obj_ins = disassemble(patched)
    print("object insns", len(obj_ins))
    obj_norm = norm_stream(obj_ins, 0, info["tsize"], object_side=True)
    obj_index = {a: i for i, (a, _) in enumerate(obj_ins)}

    # candidates from object symbols in .text
    d, secs, syms = parse_coff(obj)
    funcs = sorted([(s["value"], s["name"]) for s in syms if s and s["sec"] == 1 and s["scl"] in (2, 3) and s["value"] < info["tsize"]])
    print("first funcs:", funcs[:6], "count", len(funcs))
    names = {}
    for v, n in funcs:
        names.setdefault(v, n)
    starts = sorted(names)
    cand = {}
    for k, st in enumerate(starts):
        en = starts[k + 1] if k + 1 < len(starts) else info["tsize"]
        if st not in obj_index:
            continue
        i = obj_index[st]
        seq = []
        while i < len(obj_norm) and obj_ins[i][0] < en:
            seq.append(obj_norm[i]); i += 1
        cand[st] = (names[st], seq)

    # map 2.05 symbols via offset 0x15a0
    known = []
    for l in open("/workspace/ags2_decomp/ags205/orig/ac_symbols.txt"):
        l = l.strip()
        if l and ";" in l:
            n, s, e = l.split(";")[:3]
            known.append((n, int(s), int(e)))
    base = known[0][1] - dict((n, v) for v, n in funcs)["_vga256"]
    print("offset base", hex(base))
    ok = 0; bad = []; noobj = []
    for n, s, e in known:
        o = s - base
        if o not in cand:
            noobj.append(n); continue
        onm, seq = cand[o]
        # engine linear stream
        eng_range = subprocess.run(["objdump", "-d", "--no-show-raw-insn", "--disassembler-options=intel",
            "--section=.text", "--start-address=%d" % s, "--stop-address=%d" % (e + 1), img],
            capture_output=True, text=True).stdout
        eins = []
        for line in eng_range.splitlines():
            m = INSTR_RE.match(line)
            if m:
                t = re.sub(r"<[^>]*>", "", m.group(2))
                t = re.sub(r"\s+", " ", t).strip()
                if t: eins.append(t)
        enorm = norm_stream([(0, t) for t in eins], tvma, tsize)
        # compare engine against candidate prefix of same length
        n_min = min(len(enorm), len(seq))
        mism = sum(1 for i in range(n_min) if enorm[i] != seq[i])
        if len(enorm) == len(seq) and mism == 0:
            ok += 1
        else:
            bad.append((n, len(enorm), len(seq), mism, enorm[:4], seq[:4]))
    print("matched exactly:", ok, "of", ok + len(bad), "with obj sym; missing in obj:", len(noobj))
    for b in bad[:15]:
        print("  BAD", b[0], "eng", b[1], "obj", b[2], "mism", b[3])
        print("      eng:", b[4])
        print("      obj:", b[5])


if __name__ == "__main__":
    main()
