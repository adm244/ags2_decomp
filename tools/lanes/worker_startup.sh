#!/usr/bin/env bash
# worker_startup.sh - boot script of an externalized worker (GCP metadata startup-script,
# OCI cloud-init user-data, Fly machine command). It runs as ROOT.
#
# NO credential is written in this file. The lane keys and the GitHub token arrive in a
# 0600 env file (WORKER_ENV_FILE, default /run/ags2_worker.env). On GCP, if that file
# is absent, it is fetched from the instance metadata attribute 'worker-env' (the
# provisioner writes it with --metadata-from-file, so it never appears in argv/logs).
set -u -o pipefail

WORKER_LANE="${WORKER_LANE:-gcp}"
REPO_DIR="${WORKER_REPO:-/workspace/ags2_decomp}"
LOG=/var/log/ags2_worker.log
mkdir -p /workspace
exec > >(tee -a "$LOG") 2>&1
echo "[startup] lane=$WORKER_LANE host=$(hostname) $(date -u +%FT%TZ)"

export DEBIAN_FRONTEND=noninteractive
if command -v apt-get >/dev/null 2>&1; then
  apt-get update -qq
  apt-get install -y -qq git python3 binutils ca-certificates curl unzip jq >/dev/null 2>&1 || true
fi

ENV_FILE="${WORKER_ENV_FILE:-/run/ags2_worker.env}"
if [ ! -s "$ENV_FILE" ] && command -v curl >/dev/null 2>&1; then
  if curl -fsS -m 5 -H 'Metadata-Flavor: Google' \
       "http://metadata.google.internal/computeMetadata/v1/instance/attributes/worker-env" \
       -o "$ENV_FILE.tmp" 2>/dev/null && [ -s "$ENV_FILE.tmp" ]; then
    mv "$ENV_FILE.tmp" "$ENV_FILE"
    chmod 600 "$ENV_FILE"
    echo "[startup] lane keys loaded from the metadata attribute worker-env (values not printed)"
  else
    rm -f "$ENV_FILE.tmp"
  fi
fi
if [ -s "$ENV_FILE" ]; then
  set -a
  # shellcheck disable=SC1090
  . "$ENV_FILE"
  set +a
fi

if [ ! -d "$REPO_DIR/.git" ]; then
  mkdir -p "$(dirname "$REPO_DIR")"
  git clone --branch pre250 https://github.com/boolforge/ags2_decomp.git "$REPO_DIR" || exit 1
fi
cd "$REPO_DIR" || exit 1
git fetch https://github.com/boolforge/ags2_decomp.git pre250 >/dev/null 2>&1 && git merge FETCH_HEAD --no-edit >/dev/null 2>&1 || true

export WORKER_REPO="$REPO_DIR" WORKER_LANE
bash "$REPO_DIR/tools/lanes/worker_run.sh"
rc=$?
echo "[startup] worker_run.sh exit=$rc $(date -u +%FT%TZ)"
exit 0
