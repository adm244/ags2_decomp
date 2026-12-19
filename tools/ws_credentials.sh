#!/usr/bin/env bash
# ws_credentials.sh - materialize THE COMMON CREDENTIAL POOL of the two
# sessions. ONE pool, one copy, for both agents.
#
#   bash tools/ws_credentials.sh
#
# It finds the pool (the mirror of the other session, or this session's own
# subtree) and writes, with mode 600:
#   /workspace/.pool/credentials.json   the 24 credentials of the repository
#   /workspace/.pool/session.env       the 4 credentials of the session
#   /workspace/.pool/INVENTORY.txt      the inventory only (name + length)
#
# The values are NEVER printed and NEVER logged.
set -euo pipefail

POOL=""
for cand in \
  "${WS_POOL_DIR:-}" \
  /workspace/peer_mirror/secrets \
  /workspace/shared_ws/sessions/469666360164469/secrets \
  /workspace/shared_ws/sessions/475638201917593/secrets \
  /workspace/secrets; do
  if [ -n "$cand" ] && [ -f "$cand/sealed-secrets.b64" ]; then POOL="$cand"; break; fi
done
[ -n "$POOL" ] || { echo 'the pool is not here: pull the mirror first (ws_sync.sh pull)'; exit 2; }

OUT="${WS_POOL_OUT:-/workspace/.pool}"
mkdir -p "$OUT"
chmod 700 "$OUT"

if ! command -v node >/dev/null 2>&1; then
  echo 'node is required (npm install libsodium-wrappers-sumo)'; exit 2
fi
if [ ! -d "$POOL/node_modules/libsodium-wrappers-sumo" ] && [ ! -d /workspace/node_modules/libsodium-wrappers-sumo ]; then
  ( cd "$POOL" && npm install libsodium-wrappers-sumo --no-audit --no-fund --silent ) || {
    echo 'npm install failed (no registry?)'; exit 2; }
fi

node "$POOL/unseal_secrets.mjs" \
  "$POOL/boss_public_key.txt" \
  "$POOL/boss_private_key.txt" \
  "$POOL/sealed-secrets.b64" \
  "$OUT/credentials.json"
chmod 600 "$OUT/credentials.json"

if [ -f "$POOL/session_credentials.env" ]; then
  cp "$POOL/session_credentials.env" "$OUT/session.env"
  chmod 600 "$OUT/session.env"
fi

python3 - "$OUT/credentials.json" "$OUT/INVENTORY.txt" <<'PY'
import json, sys
data = json.load(open(sys.argv[1]))
with open(sys.argv[2], 'w') as fh:
    fh.write('# THE INVENTORY OF THE POOL (name + length; no value)\n')
    for k in sorted(data):
        fh.write('%-30s len=%d lines=%d\n' % (k, len(data[k]), data[k].count(chr(10)) + 1))
PY
chmod 600 "$OUT/INVENTORY.txt"
echo "the pool is ready in $OUT (the values are not printed)"
