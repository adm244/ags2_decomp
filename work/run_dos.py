#!/usr/bin/env python3
"""Run an arbitrary batch script inside DOSBox with DJGPP on c:, doswork on d:."""
import os, subprocess, sys, time, glob

DOSBOX = '/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox'
WORK = '/workspace/doswork'
CONF = '/workspace/dosroot/dosbox.conf'

def read_ci(name):
    for p in glob.glob(os.path.join(WORK, '*')):
        if os.path.basename(p).lower() == name.lower():
            return open(p, errors='replace').read()
    return None

def run_bat(lines, timeout=300.0, outname='dout.txt'):
    # lines: list of DOS commands (strings) executed from d: with DJGPP PATH set
    bat = '\r\n'.join(['@echo off',
        'set PATH=d:\\;c:\\djgpp\\bin;%PATH%',
        'set DJGPP=c:\\djgpp\\djgpp.env',
        'set TMPDIR=d:\\tmp',
        'd:'] + lines + ['echo done > d:\\done2.txt', 'exit', ''])
    open(WORK + '/a.bat', 'w', newline='').write(bat)
    conf = open(CONF).read() + '\r\n'.join(['', '[autoexec]',
        'mount c /workspace/toolchain', 'mount d ' + WORK, 'mount e /workspace',
        'd:', 'a.bat', ''])
    open(WORK + '/a.conf', 'w', newline='').write(conf)
    for p in glob.glob(os.path.join(WORK, '*')):
        if os.path.basename(p).lower() == 'done2.txt':
            os.remove(p)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    t0 = time.time()
    p = subprocess.Popen([DOSBOX, '-conf', WORK + '/a.conf'], env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    while time.time() - t0 < timeout:
        if read_ci('done2.txt') is not None or p.poll() is not None:
            break
        time.sleep(0.3)
    if p.poll() is None:
        p.kill()
    p.wait()
    return time.time() - t0

if __name__ == '__main__':
    # usage: run_dos.py <batfile-with-commands, one per line>
    lines = [l.rstrip('\n') for l in open(sys.argv[1]) if l.strip()]
    t = run_bat(lines, timeout=float(os.environ.get('DJRUN_TIMEOUT', '300')))
    print('[run_dos %.1fs]' % t)
