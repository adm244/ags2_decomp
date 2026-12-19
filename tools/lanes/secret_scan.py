#!/usr/bin/env python3
"""secret_scan.py - fail if any pool credential value appears in the lanes files."""
import json, os, sys
pool = json.load(open('/workspace/.pool/credentials.json'))
vals = [v for v in pool.values() if isinstance(v, str)]
vals += [l.strip().split('=', 1)[1] for l in open('/workspace/.pool/session.env') if '=' in l and not l.startswith('#')]
bad = 0
for root, dirs, files in os.walk(sys.argv[1] if len(sys.argv) > 1 else '/workspace/tools/lanes'):
    for f in files:
        p = os.path.join(root, f)
        if not os.path.isfile(p) or f.endswith('.pyc'):
            continue
        t = open(p, encoding='utf-8', errors='replace').read()
        for v in vals:
            if len(v) > 12 and v in t:
                print('SECRET VALUE FOUND in', p)
                bad = 1
print('secret-scan crash=%d' % bad)
sys.exit(bad)
