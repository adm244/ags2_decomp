import os
import subprocess

WORK = '/workspace/doswork'
DOSBOX = ('/workspace/toolchain/dosbox/'
          'dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox')

lines = ['', '[autoexec]',
         'mount c /workspace/toolchain/djgpp',
         'mount d ' + WORK,
         'echo MOUNTOK > d:\\m1.txt',
         'd:',
         'echo AFTERD > m2.txt',
         'dir > m3.txt',
         'run.bat',
         'echo AUTODONE > m4.txt',
         'exit', '']

conf = open('/workspace/dosroot/dosbox.conf').read()
conf += '\r\n'.join(lines)
with open(WORK + '/dbg.conf', 'w', newline='') as fh:
    fh.write(conf)

for f in ('m1.txt', 'm2.txt', 'm3.txt', 'm4.txt', 'out.txt', 'done.txt'):
    p = os.path.join(WORK, f)
    if os.path.exists(p):
        os.remove(p)

env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
subprocess.run([DOSBOX, '-conf', WORK + '/dbg.conf'], env=env,
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
               timeout=120)

for f in ('m1.txt', 'm2.txt', 'm3.txt', 'm4.txt', 'out.txt', 'done.txt'):
    p = os.path.join(WORK, f)
    print('=== %s ===' % f)
    if os.path.exists(p):
        print(open(p, errors='replace').read()[:1500])
    else:
        print('(missing)')
