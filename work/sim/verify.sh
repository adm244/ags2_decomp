python3 - <<'PY'
import os, sys
root = os.environ['GITHUB_WORKSPACE']
work = os.path.join(root, 'doswork')
src = os.path.join(work, 'ags', 'src')
names = ['ac.o', 'acdialog.o', 'aclang.o', 'acsetup.o', 'cdrom32.o', 'clib32.o', 'lzw.o', 'mouse32.o', 'routefnd.o', 'scriptrt.o']
on = {f.lower(): f for f in os.listdir(src)}
missing = [n for n in names if n not in on]
for n in names:
    if n in on:
        p = os.path.join(src, on[n])
        print('%-12s %d bytes' % (on[n], os.path.getsize(p)))
log = ''
for f in os.listdir(work):
    if f.lower() == 'm_eng.log':
        log = open(os.path.join(work, f), errors='replace').read()
print('--- m_eng.log (%d bytes) ---' % len(log))
print(log[-4000:])
if missing:
    sys.exit('missing objects after make: %s' % ', '.join(missing))
PY
