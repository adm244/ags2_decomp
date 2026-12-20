set -euo pipefail
V="$AGS_VERSION"
mkdir -p out
ORIG="$GITHUB_WORKSPACE/repo/$AGS_VER/orig/ac.coff"
if [ -f "$GITHUB_WORKSPACE/repo/$AGS_VER/orig/ac_symbols_resolved.txt" ]; then
  SYMS="$GITHUB_WORKSPACE/repo/$AGS_VER/orig/ac_symbols_resolved.txt"
else
  SYMS="$GITHUB_WORKSPACE/repo/$AGS_VER/orig/ac_symbols.txt"
fi
test -f "$ORIG"
test -f "$SYMS"
export AGS_REPO="$GITHUB_WORKSPACE/repo"
export AGS_ORIG="$ORIG"
export AGS_SYMBOLS="$SYMS"
export AGS_EXTRA_SYMBOLS=""
export AGS_BUILD_TREE="$GITHUB_WORKSPACE/doswork/ags"
export AGS_DOSWORK="$GITHUB_WORKSPACE/doswork"
export AGS_ARCHIVE_CACHE="$GITHUB_WORKSPACE/doswork/judge_archive_syms.json"
echo "version=$V orig=$ORIG symbols=$SYMS"
python3 ci_tools/sweep.py --json "out/sweep-$V.json" --tsv "out/sweep-$V.tsv" --quiet | tee "out/sweep-$V.log"
python3 - <<'PY'
import json, os, sys
root = os.environ['GITHUB_WORKSPACE']
v = os.environ['AGS_VERSION']
work = os.path.join(root, 'doswork')
out = os.path.join(root, 'out')
for f in os.listdir(work):
    if f.lower() in ('m_eng.log', 'dosbox_out.log'):
        data = open(os.path.join(work, f), 'rb').read()
        open(os.path.join(out, 'build-%s-%s' % (v, f.lower())), 'wb').write(data)
tsv = os.path.join(out, 'sweep-%s.tsv' % v)
if not os.path.exists(tsv):
    sys.exit('no TSV produced: ' + tsv)
meta = {
    'version': v,
    'ver_dir': os.environ['AGS_VER'],
    'repo_commit': os.environ.get('AGS_REPO_COMMIT', ''),
    'orig': os.path.basename(os.environ['AGS_ORIG']),
    'symbols': os.path.basename(os.environ['AGS_SYMBOLS']),
    'objects': sorted(f for f in os.listdir(os.path.join(work, 'ags', 'src')) if f.lower().endswith('.o')),
}
json.dump(meta, open(os.path.join(out, 'sweep-%s.meta.json' % v), 'w'), indent=1)
rows = sum(1 for _ in open(tsv, encoding='utf-8', errors='replace'))
print('sweep-%s.tsv rows=%d' % (v, rows))
summary = os.environ.get('GITHUB_STEP_SUMMARY')
if summary:
    log = open(os.path.join(out, 'sweep-%s.log' % v), errors='replace').read().splitlines()
    with open(summary, 'a', encoding='utf-8') as fh:
        fh.write('## sweep-%s\n\n' % v)
        fh.write('commit: %s\n\n' % meta['repo_commit'])
        fh.write('```\n' + '\n'.join(log[-12:]) + '\n```\n\n')
        fh.write('TSV rows: %d\n' % rows)
PY
