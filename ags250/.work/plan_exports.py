import json, re
chain=json.load(open('/workspace/research/export_chain.json'))
regs=chain['versions']['2.50']['registrations']
specials=chain['versions']['2.50']['out_of_cluster_specials']
regs_all={v['name'] for v in chain['versions']['2.06']['registrations']}
src=open('/workspace/ags2_decomp/ags250/src/ac.cpp',encoding='utf-8',errors='replace').read()
# current 2.06 registrations in source
m=re.search(r'void setup_script_exports\(\) \{(.*?)\n\}', src, re.S)
block=m.group(1)
cur={}
for mm in re.finditer(r'scAdd_External_Symbol\("([A-Za-z0-9_]+)",\s*(.*?)\);', block):
    cur[mm.group(1)]=mm.group(2)
print('2.06 source registrations:', len(cur))
# defined functions in all src files
tf=json.load(open('/workspace/ags2_decomp/ags250/.work/c_extract.json'))
defs=set()
for fn in ['ac.cpp','acdialog.cpp','acsetup.cpp','aclang.cpp','routefnd.cpp','scriptrt.cpp','mouse32.cpp','mouse32.cpp','compress.cpp','lzw.cpp','Clib32.cpp','cdrom32.cpp']:
    try: t=open('/workspace/ags2_decomp/ags250/src/'+fn,encoding='utf-8',errors='replace').read()
    except: continue
    for mm in re.finditer(r'(?m)^[A-Za-z_][A-Za-z0-9_ \*:\[\]]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)\s*\{', t):
        defs.add(mm.group(1))
new250=[v for v in regs if v['name'] not in regs_all]
print('2.50 regs',len(regs),'new-vs-2.06',len(new250))
plan=[]
cov={'250':0,'220':0,'207':0,'none':0}
for v in new250:
    n=v['name']; kind=v['kind']
    tr = '250' if n in tf['250'] else ('220' if n in tf['220'] else ('207' if n in tf['207'] else 'none'))
    if kind=='function': cov[tr]+=1
    plan.append({'name':n,'kind':kind,'addr':v['address'],'transcript':tr if kind=='function' else '-', 'defined': n in defs})
print('function transcript coverage:', cov)
missing=[p['name'] for p in plan if p['kind']=='function' and not p['defined']]
print('new functions with no definition yet:', len(missing))
print('of those with transcript:', sum(1 for p in plan if p['kind']=='function' and not p['defined'] and p['transcript']!='none'))
print('already defined (no new body needed):', [p['name'] for p in plan if p['kind']=='function' and p['defined']])
print('objects:', [p['name'] for p in plan if p['kind']=='object'])
json.dump({'plan':plan,'cur':cur}, open('/workspace/ags2_decomp/ags250/.work/plan.json','w'), indent=1)
# also which 2.06 names are removed in 2.50
names250={v['name'] for v in regs}
print('2.06 names not in 2.50:', sorted(set(cur)-names250-{'character','player'}))
print('specials:', [s['name'] for s in specials])