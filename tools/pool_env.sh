#!/usr/bin/env bash
# pool_env.sh — export the common credential pool into the environment.
# NEVER prints a value. Source it:  source /workspace/tools/pool_env.sh
set -a
if [ -f /workspace/.pool/credentials.json ]; then
  eval "$(python3 - <<'PY'
import json, shlex
d = json.load(open('/workspace/.pool/credentials.json'))
for k, v in d.items():
    if v.count('\n') == 0:
        print('%s=%s' % (k, shlex.quote(v)))
PY
)"
fi
if [ -f /workspace/.pool/session.env ]; then
  . /workspace/.pool/session.env
fi
set +a
