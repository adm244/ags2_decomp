#!/usr/bin/env python3
"""Render /workspace/research/export_chain.md from export_chain.json."""
import json
BT = chr(96)
PH = chr(0xA6)
FENCE = BT * 3

d = json.load(open('/workspace/research/export_chain.json'))
V = d['versions']
vers = ['2.05', '2.06', '2.07', '2.20', '2.50']
out = []
A = out.append

A('# AGS script-export registration chain: 2.05 -> 2.06 -> 2.07 -> 2.20 -> 2.50')
A('')
A('Authoritative, self-consistent chain derived **only from the five unpacked COFF images**. '
  'No existing DELTA report was used as an input; the three reports are compared against these '
  'measurements in section 7.')
A('')
A('## 0. Method, and what backs every number')
A('')
A('Each version builds its script export table in one routine (¦setup_script_exports¦) that emits, for every')
A('export, the same 15-byte instruction triple followed by ¦add esp, 8¦ (18-byte stride):')
A('')
A(FENCE + 'asm')
A('68 <address32>    push imm32   ; implementation address, or the .data address for an object export')
A('68 <name_vma32>   push imm32   ; pointer to the NUL-terminated name string')
A('e8 <rel32>        call rel32   ; scAdd_External_Symbol   (pc_of_push + 15 + rel32 == scAdd)')
A('83 c4 08          add esp, 8')
A(FENCE)
A('')
A('¦scAdd_External_Symbol¦ was located per image as the most frequent ¦push imm32; push imm32; call rel32¦')
A('target in ¦.text¦; every such triple calling it was decoded, and the contiguous run (uniform 0x12 stride) of')
A('the export setup routine was taken as the registration table. Every name is the decoded string at the pushed')
A('VMA, and was additionally byte-validated with a ¦name + 0x00¦ presence test in the same image')
A('(¦name_in_binary¦ is ¦true¦ for all 669 entries of the five tables in the JSON).')
A('')
A('Two exports in every version are **not** inside that contiguous run because their address is a computed')
A('pointer: ¦character¦ (the value of ¦game.chars¦) and ¦player¦ (¦&game.chars[game.playercharacter]¦). They are')
A('registered by the same routine through the same ¦scAdd¦ call a few instructions earlier, and are listed')
A('separately as object exports. All other ¦scAdd¦ call sites in each image are accounted for in section 5.')
A('')
A('Deliberately not used: ¦/workspace/tools/export_table.py¦ (it orders names by first byte occurrence, which is')
A('polluted where the name strings sit inside ¦.text¦, as they do in 2.05-2.07), and')
A('¦/workspace/ags2_decomp/ags207/orig/ac_symbols.txt¦ (misaligned for 2.07, as the 2.07 report already notes).')
A('')
A('Reproduce: ¦python3 /workspace/research/gen_export_chain.py¦ (writes _raw2.json), then ¦build_chain.py¦')
A('(writes export_chain.json), then ¦render_md1.py¦ + ¦render_md2.py¦ and cat the two parts. The JSON is the')
A('machine-readable twin of this document.')
A('')
A('| version | image | md5 | size | scAdd_External_Symbol | cluster (first..last push-site) | registrations in cluster | calls to scAdd in whole .text |')
A('|---|---|---|---|---|---|---|---|')
for v in vers:
    c = V[v]
    A('| %s | ¦%s¦ | %s | %d | %s | %s..%s | %d | %d |' % (
        v, c['image'], c['md5'], c['size'], c['scAdd_External_Symbol'],
        c['cluster']['start'], c['cluster']['end'], c['counts']['total'], c['counts']['calls_to_scAdd']))
A('')
A('## 1. Registration counts per version')
A('')
A('| version | in setup_script_exports cluster | functions (.text) | data exports (.data) | out-of-cluster character, player | total named registrations |')
A('|---|---|---|---|---|---|')
for v in vers:
    c = V[v]['counts']
    A('| %s | %d | %d | %d | %d | %d |' % (v, c['total'], c['functions'], c['objects'],
                                          c['special_registrations_outside_cluster'], c['all_registrations']))
A('')
A('The cluster column is the number the earlier reports counted inconsistently: 2.05 = 77, 2.06 = 84,')
A('2.07 = 100, 2.20 = 159, 2.50 = 249. The 2.07 report quoted its 100/84 pair with the function/object split')
A('(95+5 / 79+5), which is exactly what is measured here. The 2.20 report quoted 86 for "2.06 = 2.07", which is')
A('84 plus character and player - i.e. a 2.06 count, not a 2.07 count (2.07 = 102 with the same two).')
A('')
A('## 2. Chain diffs (added / removed relative to the previous version)')
A('')
A('| transition | added | added functions | added objects | removed | removed functions | removed objects | common names keep relative order |')
A('|---|---|---|---|---|---|---|---|')
for k in ['2.05->2.06', '2.06->2.07', '2.07->2.20', '2.20->2.50']:
    x = d['diffs'][k]
    A('| %s | %d | %d | %d | %d | %d | %d | %s |' % (
        k.replace('->', ' -> '), x['added'], x['added_functions'], x['added_objects'], x['removed'],
        x['removed_functions'], x['removed_objects'], 'yes' if x['common_order_identical'] else 'NO'))
A('')
A('For a **removed** name the JSON records the address it had in the version where it was last registered')
A('(the earlier side of the transition).')
A('')
A('## 3. Data (object) exports, per version')
A('')
A('An entry is an object export when the registered address is a ¦.data¦/¦.bss¦ address instead of a function in')
A('¦.text¦. For the two computed exports (¦character¦, ¦player¦) the table gives the static global holding the')
A('pointer, because the registered address only exists at runtime.')
A('')
for v in vers:
    c = V[v]
    A('### %s' % v)
    A('')
    A('| name | registered address | registration site | notes |')
    A('|---|---|---|---|')
    for r in c['data_exports']:
        A('| %s | %s | %s | object (.data) |' % (r['name'], r['address'], r['site']))
    for s in c['out_of_cluster_specials']:
        A('| %s | (runtime pointer) | %s | computed: mov eax, ds:%s |' % (s['name'], s['site'], s['pointer_source_global']))
    A('')
A('Data-export sets: 2.05/2.06/2.07 = 5 in cluster + 2 computed = 7; 2.20 = 6 + 2 = 8 (¦palette¦ is added);')
A('2.50 = 6 + 2 = 8 (¦interface¦ is removed, ¦savegameindex¦ is added, ¦palette¦ persists).')
A('')
A('| version | character site | character pointer source | player site | player pointer source |')
A('|---|---|---|---|---|')
for v in vers:
    sp = {s['name']: s for s in V[v]['out_of_cluster_specials']}
    A('| %s | %s | ds:%s | %s | ds:%s |' % (v, sp['character']['site'], sp['character']['pointer_source_global'],
                                          sp['player']['site'], sp['player']['pointer_source_global']))
A('')
A('## 4. Per-version ordered registration list, count and added/removed sets')
A('')
for i, v in enumerate(vers):
    c = V[v]
    spnames = ', '.join(s['name'] for s in c['out_of_cluster_specials'])
    A('### %s - %d in the cluster (%d functions + %d data objects) + %d computed (%s)' % (
        v, c['counts']['total'], c['counts']['functions'], c['counts']['objects'],
        c['counts']['special_registrations_outside_cluster'], spnames))
    A('')
    if i == 0:
        A('Added/removed relative to the previous version: **n/a** (2.05 is the start of the chain).')
        A('')
    else:
        k = '%s->%s' % (vers[i - 1], v)
        x = d['diffs'][k]
        A('Added relative to %s: **%d** (%d functions, %d objects). Removed relative to %s: **%d** (%d functions, %d objects).'
          % (vers[i - 1], x['added'], x['added_functions'], x['added_objects'],
             vers[i - 1], x['removed'], x['removed_functions'], x['removed_objects']))
        A('')
        if x['added_set']:
            A('| added name | kind | address |')
            A('|---|---|---|')
            for r in x['added_set']:
                A('| %s | %s | %s |' % (r['name'], r['kind'], r['address']))
            A('')
        else:
            A('(no additions)')
            A('')
        if x['removed_set']:
            A('| removed name | kind | address in %s |' % vers[i - 1])
            A('|---|---|---|')
            for r in x['removed_set']:
                A('| %s | %s | %s |' % (r['name'], r['kind'], r['address']))
            A('')
        else:
            A('(no removals)')
            A('')
    A('Ordered registration list (index = position in the registration stream; site = address of the push-address'
      ' instruction of the triple):')
    A('')
    A('| idx | name | implementation address | kind | site |')
    A('|---|---|---|---|---|')
    for r in c['registrations']:
        A('| %d | %s | %s | %s | %s |' % (r['index'], r['name'], r['address'], r['kind'], r['site']))
    A('')

open('/workspace/research/_md_part1.md', 'w').write('\n'.join(out).replace(PH, BT))
print('part1 lines', len(out))

