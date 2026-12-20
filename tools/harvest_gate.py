#!/usr/bin/env python3
"""harvest_gate.py - harvest the artefacts of the GATE (the judge on the runners).

The gate job (boolforge/megadaemon, .github/workflows/ags-gate.yml) builds the
tree of a version with the ORIGINAL compiler inside DOSBox and sweeps it with
the judge OF THE REPOSITORY. Its artefact carries the mismatch list
(research/targets_gate.json inside the zip). This script writes it into the
repository as research/targets_gate_<version>.json, with the provenance.

usage:
  python3 tools/harvest_gate.py --run 50585268522
  python3 tools/harvest_gate.py --all-open
"""
import argparse
import json
import os
import subprocess
import sys
import zipfile

REPO = 'boolforge/megadaemon'
AGS = 'boolforge/ags2_decomp'
API = 'https://api.github.com'
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def curl(path, cfg, raw=False):
    cmd = ['curl', '-sS', '-L', '--max-time', '300']
    if cfg:
        cmd += ['--config', cfg]
    cmd.append(API + path)
    out = subprocess.run(cmd, capture_output=True)
    if raw:
        return out.stdout
    return out.stdout.decode('utf-8', 'replace')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--run', default='')
    ap.add_argument('--all-open', action='store_true')
    ap.add_argument('--dest', default=os.path.join(ROOT, 'research'))
    ap.add_argument('--curl-config', default='/workspace/.secrets/gh_ro.conf')
    ap.add_argument('--no-write', action='store_true')
    a = ap.parse_args()
    runs = []
    if a.run:
        runs = [a.run]
    else:
        data = json.loads(curl('/repos/%s/actions/runs?per_page=20' % REPO, a.curl_config))
        for r in data.get('workflow_runs', []):
            if r['name'] == 'ags-gate' and r['status'] == 'completed' and r.get('conclusion') == 'success':
                runs.append(str(r['id']))
    if not runs:
        print('no completed gate run to harvest')
        return 0
    for run in runs:
        arts = json.loads(curl('/repos/%s/actions/runs/%s/artifacts' % (REPO, run), a.curl_config))
        for art in arts.get('artifacts', []):
            name = art['name']
            if not name.startswith('ags-gate-'):
                continue
            ver = name[len('ags-gate-'):]
            blob = curl('/repos/%s/actions/artifacts/%s/zip' % (REPO, art['id']), a.curl_config, raw=True)
            tmp = '/tmp/gate_%s_%s.zip' % (run, ver)
            with open(tmp, 'wb') as fh:
                fh.write(blob)
            with zipfile.ZipFile(tmp) as z:
                names = z.namelist()
                tgt = [n for n in names if n.endswith('research/targets_gate.json')]
                swp = [n for n in names if n.endswith('work/sweep_gate.json')]
                if not tgt:
                    print('run %s: the artefact has no targets_gate.json (%s)' % (run, names[:6]))
                    continue
                doc = json.loads(z.read(tgt[0]).decode('utf-8', 'replace'))
                doc['provenance'] = {
                    'measured_by': 'the gate on the GitHub runners (ags-gate.yml)',
                    'run': run,
                    'artifact': name,
                    'judge': 'tools/judge.py OF THE REPOSITORY (with the shift1 fold)',
                    'repository': AGS,
                }
                out = os.path.join(a.dest, 'targets_gate_%s.json' % ver.replace('.', ''))
                if not a.no_write:
                    with open(out, 'w') as fh:
                        json.dump(doc, fh, indent=1)
                print('run %s %s: %d targets, matched %s, mismatched %s, counts %s -> %s' % (
                    run, ver, len(doc.get('targets', [])), doc.get('matched'),
                    doc.get('mismatched'), doc.get('counts'), out))
                if swp and not a.no_write:
                    sw = os.path.join(ROOT, 'work', 'sweep_gate_%s.json' % ver.replace('.', ''))
                    with open(sw, 'w') as fh:
                        fh.write(z.read(swp[0]).decode('utf-8', 'replace'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
