import sys, os
sys.path.insert(0, "/workspace/research"); sys.path.insert(0, "/workspace/research/spec")
import build_version_deltas as B
errs = []
def chk(arch, quote, block):
    try:
        B.cite(arch, quote, block)
    except AssertionError as ex:
        errs.append(str(ex))
for sp in B.SPECS:
    arch = sp["archive"]; block = sp["block"]
    for item in sp.get("added", []):
        q = item[1] if isinstance(item, tuple) else item; chk(arch, q, block)
    for item in sp.get("modified", []):
        q = item[1] if isinstance(item, tuple) else item; chk(arch, q, block)
    for item in sp.get("removed", []):
        q = item[1] if isinstance(item, tuple) else item; chk(arch, q, block)
    for change, q in sp.get("format", []):
        chk(arch, q, block)
    for nm, ssp in sp.get("sub_releases", {}).items():
        sa = ssp.get("archive", arch); sb = ssp["block"]
        for item in ssp.get("added", []):
            q = item[1] if isinstance(item, tuple) else item; chk(sa, q, sb)
        for item in ssp.get("modified", []):
            q = item[1] if isinstance(item, tuple) else item; chk(sa, q, sb)
        for change, q in ssp.get("format", []):
            chk(sa, q, sb)
print(len(errs), "failures")
for e in errs: print("-", e)
