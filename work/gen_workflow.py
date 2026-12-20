#!/usr/bin/env python3
"""Compose ags-sweep.yml from the measured scripts + the verified manifest."""
import json
import os

TPL = '/workspace/work/ags-sweep.template.yml'
OUT = '/workspace/megadaemon_files/.github/workflows/ags-sweep.yml'
TOOLS = '/workspace/work/ci_verify/ci_tools'
MAN = '/workspace/work/ci_tc2/manifest.json'


def indent(text, spaces=10):
    pad = ' ' * spaces
    out = []
    for line in text.rstrip('\n').split('\n'):
        out.append(pad + line if line.strip() else '')
    return '\n'.join(out)


def main():
    tpl = open(TPL).read()
    judge = open(os.path.join(TOOLS, 'judge.py')).read()
    sweep = open(os.path.join(TOOLS, 'sweep.py')).read()
    dosrun = open(os.path.join(TOOLS, 'dosrun.py')).read()
    man = json.load(open(MAN))
    rows = []
    for m in sorted(man, key=lambda x: x['path']):
        rows.append('%s\t%s\t%s' % (m['path'], m['src'], m['md5']))
    manifest = '\n'.join(rows)
    assert '\t' in manifest
    for key, val in (('@@JUDGE@@', judge), ('@@SWEEP@@', sweep),
                     ('@@DOSRUN@@', dosrun), ('@@MANIFEST@@', manifest)):
        assert tpl.count(key) == 1, (key, tpl.count(key))
        tpl = tpl.replace(key, indent(val))
    assert '@@' not in tpl
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, 'w').write(tpl)
    print('wrote', OUT, len(tpl), 'bytes,', tpl.count('\n') + 1, 'lines')


if __name__ == '__main__':
    main()
