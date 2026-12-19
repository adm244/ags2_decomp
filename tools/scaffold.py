#!/usr/bin/env python3
# Scaffold the missing version directories inside the ags2_decomp clone.
import json
import os
import shutil
import subprocess

REPO = '/workspace/ags2_decomp'
BASE = os.path.join(REPO, 'ags205')

VERSIONS = [
    dict(dir='ags206', src='ags-206', coff='ac.coff', win=None,
         date='March 2000', engine='DOS only (DJGPP, GCC 2.8.1 era)',
         script='SeeR 0.94a'),
    dict(dir='ags207', src='ags-207', coff='ac.coff', win=None,
         date='April 2000', engine='DOS only (Windows engine withdrawn in 2.07)',
         script='SeeR 0.94a'),
    dict(dir='ags220', src='ags-22', coff='acdos.coff', win='bin/ags-22/ACWIN.EXE',
         date='May 2001', engine='DOS + Windows',
         script='AGSScript / SCOM3 (replaces SeeR)'),
    dict(dir='ags250', src='ags-25', coff='acdos.coff', win='bin/ags-25/acwin.exe',
         date='September 2002', engine='DOS + Windows',
         script='AGSScript / SCOM3'),
]

COPY_FILES = ['Makefile', 'Makefile.dj', 'Makefile.vc', 'diff_symbol.sh']
COPY_DIRS = ['deps', 'src']


def sh(*args):
    return subprocess.run(args, capture_output=True, text=True).stdout


def main():
    stats = {}
    for v in VERSIONS:
        d = os.path.join(REPO, v['dir'])
        if os.path.exists(d):
            shutil.rmtree(d)
        os.makedirs(d)
        for f in COPY_FILES:
            shutil.copy2(os.path.join(BASE, f), os.path.join(d, f))
        for sub in COPY_DIRS:
            shutil.copytree(os.path.join(BASE, sub), os.path.join(d, sub))

        orig = os.path.join(d, 'orig')
        os.makedirs(orig)
        coff_src = os.path.join('/workspace/unpacked', v['src'], v['coff'])
        shutil.copy2(coff_src, os.path.join(orig, 'ac.coff'))
        sym_src = os.path.join('/workspace/work/sym', v['src'] + '_symbols.txt')
        n_syms = 0
        if os.path.exists(sym_src):
            shutil.copy2(sym_src, os.path.join(orig, 'ac_symbols.txt'))
            n_syms = sum(1 for line in open(sym_src) if line.strip())
        with open(os.path.join(orig, '.gitignore'), 'w') as fh:
            fh.write('# exclude original acwin.exe from ignore\n!acwin.exe\n')
        win_note = 'none shipped'
        if v['win']:
            wsrc = os.path.join('/workspace', v['win'])
            if os.path.exists(wsrc):
                shutil.copy2(wsrc, os.path.join(orig, 'acwin.exe'))
                win_note = os.path.basename(v['win'])

        rep = os.path.join('/workspace/work/sym', v['src'] + '_report.json')
        counts = {}
        if os.path.exists(rep):
            for r in json.load(open(rep)):
                counts[r['status']] = counts.get(r['status'], 0) + 1
        stats[v['dir']] = dict(symbols=n_syms, counts=counts, win=win_note)

        with open(os.path.join(d, 'binary_matching.txt'), 'w') as fh:
            fh.write('# No function is instruction-matched yet for this version.\n')
            fh.write('# Baseline source is ags205; see README.md for the pending deltas.\n')

        readme = []
        readme.append('# Adventure Game Studio %s' % v['dir'][3:].replace('', ''))
        readme.append('')
        readme.append('## Basic information')
        readme.append('')
        readme.append('%s' % v['date'])
        readme.append('')
        readme.append('- Engine shipped: %s' % v['engine'])
        readme.append('- Script engine: %s' % v['script'])
        readme.append('- Original DOS image: `orig/ac.coff` (unpacked from the shipped')
        readme.append('  executable with `tools/djp_unpack.py`, header-normalised with')
        readme.append('  `tools/fix_coff.py`)')
        readme.append('- Original Windows image: %s' % win_note)
        readme.append('')
        readme.append('## Reverse engineering status')
        readme.append('')
        readme.append('- `orig/ac_symbols.txt`: %d functions, transferred from the previous' % n_syms)
        readme.append('  version with `tools/symtransfer.py` (normalised instruction matching).')
        if counts:
            readme.append('- Transfer breakdown: %s' % json.dumps(counts))
        readme.append('- Functions that did not transfer need fresh RE; see')
        readme.append('  `work/sym/%s_final.txt` in the working tree.' % v['src'])
        readme.append('')
        readme.append('## Source status')
        readme.append('')
        readme.append('`src/` is the ags205 baseline plus the deltas documented in')
        readme.append('`docs/research/version_deltas.md`. Nothing is instruction-matched yet.')
        readme.append('')
        with open(os.path.join(d, 'README.md'), 'w') as fh:
            fh.write('\n'.join(readme))

    # research + tooling
    docs = os.path.join(REPO, 'docs', 'research')
    os.makedirs(docs, exist_ok=True)
    for f in ['version_deltas.md', 'version_deltas.json', 're_knowledge_pack.md']:
        src = os.path.join('/workspace/research', f)
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(docs, f))

    tools = os.path.join(REPO, 'tools')
    os.makedirs(tools, exist_ok=True)
    for f in ['drive_crawl.py', 'drive_fetch_engines.py', 'lzo1x.py', 'djp_unpack.py',
              'unpack_all.py', 'extract_coff.py', 'fix_coff.py', 'symtransfer.py',
              'finalize_symbols.py', 'chain_transfer.py', 'chain_resume.py']:
        src = os.path.join('/workspace/tools', f)
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(tools, f))

    print(json.dumps(stats, indent=1))


if __name__ == '__main__':
    main()
