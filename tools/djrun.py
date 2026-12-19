#!/usr/bin/env python3
"""Run one DOS command inside DOSBox with the DJGPP 2.8.1 toolchain mounted.

Paths are flags or env vars (defaults = today's local paths):
  --dosbox     AGS_DOSBOX     dosbox-staging executable
  --toolchain  AGS_TOOLCHAIN  DJGPP tree (/workspace/toolchain/djgpp) -> c:\djgpp
  --work       AGS_DOSWORK    DOSBox work dir mounted as d: (output is d:\out.txt)
  --dos-conf   AGS_DOS_CONF   base dosbox.conf
  DJRUN_TIMEOUT               seconds (default 600)

Usage: python3 tools/djrun.py [flags] <dos command...>
"""
import argparse
import glob
import os
import subprocess
import sys
import time

DEFAULT_DOSBOX = '/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox'
DEFAULT_TOOLCHAIN = '/workspace/toolchain/djgpp'
DEFAULT_WORK = '/workspace/doswork'
DEFAULT_DOS_CONF = '/workspace/dosroot/dosbox.conf'
CRLF = chr(13) + chr(10)
BS = chr(92)
TIMEOUT = float(os.environ.get('DJRUN_TIMEOUT', '600'))

DOSBOX = os.environ.get('AGS_DOSBOX') or os.environ.get('DOSBOX_PATH') or DEFAULT_DOSBOX
TOOLCHAIN = os.environ.get('AGS_TOOLCHAIN', DEFAULT_TOOLCHAIN)
WORK = os.environ.get('AGS_DOSWORK', DEFAULT_WORK)
DOS_CONF = os.environ.get('AGS_DOS_CONF', DEFAULT_DOS_CONF)


def read_ci(name):
    for p in glob.glob(os.path.join(WORK, '*')):
        if os.path.basename(p).lower() == name.lower():
            return open(p, errors='replace').read()
    return None


def c_root_for(toolchain):
    tc = toolchain.rstrip('/')
    return os.path.dirname(tc) if os.path.basename(tc) == 'djgpp' else tc


def main():
    ap = argparse.ArgumentParser(add_help=True)
    ap.add_argument('--dosbox', default=None, help='DOSBox executable (env AGS_DOSBOX)')
    ap.add_argument('--toolchain', default=None, help='DJGPP tree, e.g. /workspace/toolchain/djgpp (env AGS_TOOLCHAIN)')
    ap.add_argument('--work', default=None, help='DOS work dir, mounted as d: (env AGS_DOSWORK)')
    ap.add_argument('--dos-conf', default=None, help='base dosbox.conf (env AGS_DOS_CONF)')
    ap.add_argument('cmd', nargs=argparse.REMAINDER, help='DOS command to run')
    args = ap.parse_args()

    dosbox = args.dosbox or DOSBOX
    toolchain = args.toolchain or TOOLCHAIN
    work = args.work or WORK
    dos_conf = args.dos_conf or DOS_CONF
    cmd = ' '.join(args.cmd).strip()
    if not cmd:
        ap.error('no DOS command given')

    os.makedirs(work + '/tmp', exist_ok=True)
    for p in glob.glob(os.path.join(work, '*')):
        if os.path.basename(p).lower() in ('out.txt', 'done.txt'):
            os.remove(p)

    bat = CRLF.join([
        '@echo off',
        'set PATH=c:' + BS + 'djgpp' + BS + 'bin;%PATH%',
        'set DJGPP=c:' + BS + 'djgpp' + BS + 'djgpp.env',
        'set TMPDIR=d:' + BS + 'tmp',
        'd:',
        cmd + ' > out.txt',
        'echo done > done.txt',
        'exit',
        '',
    ])
    open(work + '/run.bat', 'w', newline='').write(bat)

    base = open(dos_conf).read() if os.path.exists(dos_conf) else ''
    conf = base + CRLF.join([
        '', '[autoexec]',
        'mount c ' + c_root_for(toolchain),
        'mount d ' + work,
        'mount e /workspace',
        'd:',
        'run.bat',
        '',
    ])
    open(work + '/run.conf', 'w', newline='').write(conf)

    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    p = subprocess.Popen([dosbox, '-conf', work + '/run.conf'], env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    t0 = time.time()
    while time.time() - t0 < TIMEOUT:
        if read_ci('done.txt') is not None or p.poll() is not None:
            break
        time.sleep(0.4)
    if p.poll() is None:
        p.kill()
    p.wait()

    t = read_ci('out.txt')
    sys.stdout.write(t if t is not None else '(no output produced)')
    sys.stdout.write(chr(10) + '[djrun %.1fs]' % (time.time() - t0) + chr(10))


if __name__ == '__main__':
    main()
