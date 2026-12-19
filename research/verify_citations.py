import json, os, re
ROOT="/workspace/ref/re-notes/ags-archives"
d=json.load(open("/workspace/research/version_deltas.json"))
bad=[]; n=0
def check(section, obj, key):
    global n
    if "quote" not in obj: return
    n+=1
    rel, ln = obj["citation"].rsplit(":",1); ln=int(ln)
    p=os.path.join(ROOT, rel)
    lines=open(p, encoding="latin-1").read().split("\n")
    if obj["quote"] not in lines[ln-1]:
        bad.append((section,key,obj["name"] if "name" in obj else obj.get("change"),obj["citation"],obj["quote"]))
for k,v in d.items():
    for fld in ("functions_added","functions_modified","functions_removed","format_changes"):
        for o in v.get(fld,[]): check(k,o,fld)
    for sk,sv in v.get("sub_releases",{}).items():
        for fld in ("functions_added","functions_modified","functions_removed","format_changes"):
            for o in sv.get(fld,[]): check(sk+"|"+k,o,fld)
print("checked",n,"citations; bad:",len(bad))
for b in bad[:10]: print(b)
print("sizes:", os.path.getsize("/workspace/research/version_deltas.json"), os.path.getsize("/workspace/research/version_deltas.md"))
