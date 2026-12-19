import subprocess
d = open('/workspace/unpacked/ags-206/ac.coff', 'rb').read()
out = subprocess.run(['objdump', '-h', '/workspace/unpacked/ags-206/ac.coff'],
                     capture_output=True, text=True).stdout
secs = {}
for line in out.splitlines():
    p = line.split()
    if len(p) >= 7 and p[0].isdigit():
        secs[p[1]] = (int(p[2], 16), int(p[3], 16), int(p[5], 16))
for name, (size, vma, off) in secs.items():
    print('%-10s size=0x%x vma=0x%x off=0x%x' % (name, size, vma, off))

def cstr(vma):
    for name, (size, svma, off) in secs.items():
        if svma <= vma < svma + size:
            i = off + (vma - svma)
            j = d.index(b'\x00', i)
            return d[i:j].decode('latin-1')
    return None

for a in (0x13d7a, 0x13ddb, 0x13e3e, 0x10460, 0x1048c):
    print('0x%x: %r' % (a, cstr(a)))
