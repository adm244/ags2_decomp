#!/usr/bin/env python3
import glob, os, subprocess, sys, time

DOSBOX = '/workspace/toolchain/dosbox/dosbox-staging-linux-x86_64-0.83.1-8888e/dosbox'
WORK = '/workspace/doswork'
CRLF = chr(13) + chr(10)
BS = chr(92)
TIMEOUT = float(os.environ.get('DJRUN_TIMEOUT', '600'))


def read_ci(name):
    for p in glob.glob(os.path.join(WORK, '*')):
        if os.path.basename(p).lower() == name.lower():
            return open(p, errors='replace').read()
    return None


def main():
    os.makedirs(WORK + '/tmp', exist_ok=True)
    cmd = ' '.join(sys.argv[1:])
    for p in glob.glob(os.path.join(WORK, '*')):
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
    open(WORK + '/run.bat', 'w', newline='').write(bat)

    conf = open('/workspace/dosroot/dosbox.conf').read()
    conf += CRLF.join([
        '', '[autoexec]',
        'mount c /workspace/toolchain',
        'mount d ' + WORK,
        'mount e /workspace',
        'd:',
        'run.bat',
        '',
    ])
    open(WORK + '/run.conf', 'w', newline='').write(conf)

    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    p = subprocess.Popen([DOSBOX, '-conf', WORK + '/run.conf'], env=env,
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


main()
