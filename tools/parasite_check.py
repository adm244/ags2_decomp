import json
import os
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
import parasite

COFF = '/workspace/unpacked/ags-206/ac.coff'
OUT = '/workspace/work/parasite_check'
os.makedirs(OUT, exist_ok=True)

# Functions I derived BY HAND from the 2.06 binary - the ground truth.
CASES = [
    ('SetGlobalInt',        0x13d98, 0x13ddb),
    ('GetGlobalInt',        0x13df8, 0x13e3d),
    ('SetBackgroundFrame',  0x13e74, 0x13ecb),
    ('Wait',                0x108ac, 0x108c7),
    ('DisableInterface',    0x12e4c, 0x12e64),
    ('save_room_data_segment', 0x7820, 0x797f),
    ('process_event',       0x9294, 0x942f),
]

t0 = time.time()
for name, s, e in CASES:
    c, dt, code, strs = parasite.draft(COFF, name, s, e, parasite.MODEL)
    print('=== %s  http=%s t=%.2fs strings=%d' % (name, code, dt, len(strs)))
    if c:
        open(os.path.join(OUT, name + '.c'), 'w').write(c + '\n')
        print(c)
    print()
print('total %.1fs' % (time.time() - t0))
