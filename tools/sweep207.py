#!/usr/bin/env python3
"""FULL-TREE MATCH SWEEP for AGS 2.07.

Reuses the 2.06 sweeper (tools/sweep206.py) and the oracle (tools/judge.py)
unchanged: this file ONLY repoints the paths to the 2.07 tree, the 2.07
original binary (ac.coff) and the 2.07 symbol list, then calls
sweep206.main().

Usage:  python3 tools/sweep207.py [--json PATH] [--tsv PATH] [--only NAME]
"""
import os
import sys

# THE REPO TOOLS MUST WIN over /workspace/tools (TRAPS 48): the stale copy in the workspace
# shadowed the judge of the repository (the shift1 fold was not applied in the local sweeps).
_HERE = os.path.dirname(os.path.abspath(__file__))
for _p in (_HERE, os.path.join(os.path.dirname(_HERE), 'tools')):
    if _p not in sys.path:
        sys.path.insert(0, _p)
if '/workspace/tools' not in sys.path:
    sys.path.append('/workspace/tools')
import judge as J        # noqa: E402
import sweep206 as S     # noqa: E402

J.VER = 'ags207'
J.SRC_REPO = J.REPO + '/ags207/src'
J.ORIG = J.REPO + '/ags207/orig/ac.coff'
J.SYMBOLS = J.REPO + '/ags207/orig/ac_symbols.txt'
J.BUILD_TREE = J.DOSWORK + '/ags207'
J.BUILD_SRC = J.BUILD_TREE + '/src'
J.EXTRA_SYMBOLS = '/workspace/tools/does_not_exist_207.json'
J.ARCHIVE_CACHE = '/workspace/doswork/sweep207_archive_syms.json'

# caches that may have been populated against the 2.06 paths at import time
J._sections = None
J._obj_sym_cache = {}
J._archives = None
J._archive_syms = None

S.RESOLVED = J.REPO + '/ags207/orig/ac_symbols.txt'
S.TVMA, S.TEND = J.target_text_bounds()
S._tgt_cache = {}
S._obj_cache = {}

if __name__ == '__main__':
    S.main()
