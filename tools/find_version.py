import subprocess
d = open('/workspace/unpacked/ags-206/ac.coff', 'rb').read()
out = subprocess.run(['objdump', '-h', '/workspace/unpacked/ags-206/ac.coff'],
                     capture_output=True, text=True).stdout
secs = {}
for line in out.splitlines():
    p = line.split()
    if len(p) >= 7 and p[0].isdigit():
        secs[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))

import re
for name, (size, vma, off) in secs.items():
    if name not in ('.data', '.text'):
        continue
    blob = d[off:off + size]
    for m in re.finditer(rb'2\.0[67][.\x20][^\x00]{0,12}\x00', blob):
        s = m.group(0)[:-1]
        print('%-8s vma=0x%x  %r' % (name, vma + m.start(), s))
    for m in re.finditer(rb'Adventure Creator v[^\x00]{0,30}\x00', blob):
        print('%-8s vma=0x%x  %r' % (name, vma + m.start(), m.group(0)[:-1]))
