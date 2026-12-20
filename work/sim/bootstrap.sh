set -euo pipefail
python3 ci_tools/dosrun.py "$GITHUB_WORKSPACE/doswork" "$GITHUB_WORKSPACE/toolchain" boot.bat bootdone.txt 300
python3 - <<'PY'
import os, sys
work = os.path.join(os.environ['GITHUB_WORKSPACE'], 'doswork')
hit = None
for f in os.listdir(work):
    if f.lower() == 'run2.exe':
        hit = f
if not hit:
    sys.exit('RUN2.EXE was not produced (see dosbox_out.log)')
p = os.path.join(work, hit)
print('RUN2.EXE', os.path.getsize(p), 'bytes')
if os.path.getsize(p) < 1000:
    sys.exit('RUN2.EXE is suspiciously small')
PY
