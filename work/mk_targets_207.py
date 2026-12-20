
import json
sw=json.load(open('/workspace/work/sweep_207.json'))
res=sw['results']
rows=[l.split('\t') for l in open('/workspace/work/sweep_207.tsv').read().splitlines()[1:]]
note207={
 'printchar':'SYMBOL-BOUNDARY: 8064 is a 6-insn setter (wtextbackground wtexttransparent); real printchar at 8080 (0x1f90, 180 insns)',
 'DisplaySpeech':'SYMBOL-BOUNDARY: 63140 is the 20-insn __sc_displayspeech wrapper (matches built __sc_displayspeech); real DisplaySpeech at 61164 (0xeeec, 494 insns) not in table',
}
targets=[]
for r in rows:
    if r[1]!='mismatch': continue
    name=r[0]
    j=[x for x in res if x['name']==name][0]
    targets.append({
      'name': name,
      'target_insns': r[2],
      'object_insns': r[3],
      'first_diff': r[4],
      'note': note207.get(name,''),
      'start': str(j['start']),
      'end': str(j['end']),
    })
out={
 'version':'2.07',
 'generated_from':'work/sweep_207.tsv',
 'engine_functions': sw['engine_functions'],
 'matched': sw['counts'].get('match',0),
 'mismatched': sw['counts'].get('mismatch',0),
 'insn_total': sw['insn_total'],
 'insn_matched': sw['insn_matched'],
 'targets': targets,
}
json.dump(out, open('/workspace/ags2_decomp/research/targets_207.json','w'), indent=1)
print(json.dumps({k:v for k,v in out.items() if k!='targets'}, indent=1))
print('targets:', len(targets))
# sanity: tsv columns identical to 206
h206=open('/workspace/work/sweep_baseline.tsv').readline()
h207=open('/workspace/work/sweep_207.tsv').readline()
print('tsv header same:', h206==h207, repr(h207))
j206=json.load(open('/workspace/work/sweep_baseline.json'))
print('json top keys 206:', list(j206.keys()))
print('json top keys 207:', list(sw.keys()))
print('result keys 206 sample:', list(j206['results'][0].keys()))
print('result keys 207 sample:', list(sw['results'][0].keys()))
