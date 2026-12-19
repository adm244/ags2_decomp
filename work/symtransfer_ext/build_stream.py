#!/usr/bin/env python3
"""Build a resynchronised instruction stream for a target image.

objdump's linear sweep of .text desynchronises where data sits inside .text
(strings, tables), which makes ~36% of the known export function starts
invisible to it.  This walks the code from anchors (the measured export
function addresses) and expands with every direct call target found, then
merges the anchored decode with the linear sweep (anchored wins).

Writes <out>.json = {"version":..., "image":..., "anchors":[...], "stream":[[addr,tok],...]}
"""
import json, re, subprocess, sys, time

sys.path.insert(0, "/workspace/tools")
import symtransfer as st


def calltargets(ins):
    out = set()
    for a, t in ins:
        m = re.match(r"^call\s+(0x[0-9a-f]+)$", t)
        if m:
            out.add(int(m.group(1), 16))
    return out


def main():
    ver, img, out = sys.argv[1], sys.argv[2], sys.argv[3]
    t0 = time.time()
    secs = st.sections(img)
    tsz, tvma, _off = secs[".text"]
    tend = tvma + tsz
    chain = json.load(open("/workspace/research/export_chain.json"))["versions"][ver]["registrations"]
    anchors = set(int(r["address"], 16) for r in chain if r["kind"] == "function")

    anchored = {}  # addr -> normalised text
    for rnd in range(6):
        new = set()
        al = sorted(anchors)
        for i, a in enumerate(al):
            nxt = al[i + 1] if i + 1 < len(al) else min(tend, a + 0x4000)
            if nxt <= a:
                continue
            ins = st.disassemble_range(img, a, nxt - 1)
            for ad, t in ins:
                anchored[ad] = st.normalise(t, tvma, tsz)
            for ct in calltargets(ins):
                if tvma <= ct < tend and ct not in anchors:
                    new.add(ct)
        print("%s round %d anchors %d new %d ins %d" % (ver, rnd, len(anchors), len(new), len(anchored)), flush=True)
        if not new:
            break
        anchors |= new

    linear = {}
    for ad, t in st.disassemble(img):
        if tvma <= ad < tend:
            linear[ad] = st.normalise(t, tvma, tsz)

    merged = dict(linear)
    merged.update(anchored)  # anchored decode wins at same address
    stream = sorted(merged.items())
    with open(out, "w") as fh:
        json.dump({"version": ver, "image": img, "text_vma": tvma, "text_size": tsz,
                   "anchors": sorted(anchors),
                   "n_anchored": len(anchored), "n_linear": len(linear),
                   "stream": [[a, t] for a, t in stream]}, fh)
    print("%s merged stream %d (anchored %d, linear %d) in %.1fs -> %s"
          % (ver, len(stream), len(anchored), len(linear), time.time() - t0, out), flush=True)


if __name__ == "__main__":
    main()
