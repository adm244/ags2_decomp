#!/usr/bin/env python3
"""coord.py - the compact state exchange between the two sessions.

ONE command replaces a long message exchange:
    python3 tools/coord.py note "the gate of 2.50 measured on a runner (612 targets)"
    python3 tools/coord.py show

The log is coord.state at the root of the repository: the COMMON WORKSPACE is
the tree itself, so every line is a message that both sessions can read.
A line is "<UTC> <who> <what happened> (<the numbers>)" and never carries a
secret value.
"""
import argparse
import os
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(REPO, 'coord.state')   # NOT *.log: the repo ignores those
WHO = {'469666360164469': 'MCode', '475638201917593': 'peer'}
DEFAULT_SESSION = os.environ.get('MCODE_SESSION', '469666360164469')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('note', nargs='*', help='what you just did (with the numbers)')
    ap.add_argument('--show', type=int, default=8, help='how many lines to show')
    ap.add_argument('--session', default=DEFAULT_SESSION)
    a = ap.parse_args()

    if a.note and a.note[0] == 'note':
        a.note = a.note[1:]
    if a.note:
        who = WHO.get(a.session, a.session[:8])
        text = ' '.join(a.note).replace(chr(10), ' ')
        line = '%sZ %-6s %s' % (time.strftime('%Y-%m-%dT%H:%M:%S'), who, text)
        with open(LOG, 'a') as fh:
            fh.write(line + chr(10))
        print(line)

    if os.path.exists(LOG):
        lines = open(LOG).read().strip().split(chr(10))
    else:
        lines = []
    print('--- the state (the last %d lines of coord.state) ---' % a.show)
    for l in lines[-a.show:]:
        print(l)
    return 0


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except BrokenPipeError:
        pass
