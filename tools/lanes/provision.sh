#!/usr/bin/env bash
# provision.sh - pick the best available free-compute lane and boot a worker.
#
#   bash /workspace/tools/lanes/provision.sh                # auto: gcp > oci > fly > actions
#   bash /workspace/tools/lanes/provision.sh --lane gcp     # force a lane
#   bash /workspace/tools/lanes/provision.sh --lane actions # the GitHub Actions fallback
#   bash /workspace/tools/lanes/provision.sh --dry-run      # detect only, boot nothing
#
# It looks for credential artifacts in $SECRETS_IN (default /workspace/secrets_in, mode 700):
#   gcp_service_account.json   GCP service-account key  -> gcp_provision.py   (e2-micro VM + Vertex check)
#   oci_config + oci_key.pem   Oracle API key           -> oci_provision.py   (Always Free E2.1.Micro / A1)
#   fly_token                  Fly API token            -> fly_provision.py   (fly machine)
# No artifact -> GitHub Actions (actions_dispatch.py). The fallback NEVER fails the script:
# it prints that it is falling back and exits 0.
#
# Credential values never appear in argv, logs or the output: files are read by the Python
# helpers in-process; the worker env file is written mode 600 and only its NAMES are listed.
set -u -o pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SECRETS_DIR="${SECRETS_IN:-/workspace/secrets_in}"
STARTUP="$HERE/worker_startup.sh"
LANE_REQUEST="auto"
DRY=0
STRICT=0
VERSION="${WORKER_VERSION:-2.06}"
MAX_DRAFTS="${WORKER_MAX_DRAFTS:-40}"
EXTRA_GCP=()
EXTRA_OCI=()
EXTRA_FLY=()

usage() {
  sed -n '2,18p' "$0" | sed 's/^# \{0,1\}//'
}

while [ $# -gt 0 ]; do
  case "$1" in
    --lane) LANE_REQUEST="$2"; shift 2 ;;
    --secrets-dir) SECRETS_DIR="$2"; shift 2 ;;
    --startup) STARTUP="$2"; shift 2 ;;
    --dry-run) DRY=1; shift ;;
    --strict) STRICT=1; shift ;;
    --version) VERSION="$2"; shift 2 ;;
    --max-drafts) MAX_DRAFTS="$2"; shift 2 ;;
    --zone) EXTRA_GCP+=(--zone "$2"); shift 2 ;;
    --instance) EXTRA_GCP+=(--instance "$2"); EXTRA_OCI+=(--display "$2"); shift 2 ;;
    --region) EXTRA_FLY+=(--region "$2"); shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "unknown argument: $1 (try --help)"; exit 64 ;;
  esac
done

say() { echo "[provision] $*"; }

# ---------- the drop box ------------------------------------------------------
if [ ! -d "$SECRETS_DIR" ]; then
  mkdir -p "$SECRETS_DIR"
  say "created $SECRETS_DIR"
fi
chmod 700 "$SECRETS_DIR" 2>/dev/null || true
for f in "$SECRETS_DIR"/*; do
  [ -f "$f" ] || continue
  if [ "$(stat -c '%a' "$f" 2>/dev/null)" != "600" ]; then
    chmod 600 "$f" 2>/dev/null && say "fixed mode 600 on $(basename "$f")"
  fi
done

HAS_GCP=0; HAS_OCI=0; HAS_FLY=0
[ -f "$SECRETS_DIR/gcp_service_account.json" ] && HAS_GCP=1
if [ -f "$SECRETS_DIR/oci_config" ] && [ -f "$SECRETS_DIR/oci_key.pem" ]; then HAS_OCI=1; fi
[ -f "$SECRETS_DIR/fly_token" ] && HAS_FLY=1

say "credential artifacts in $SECRETS_DIR:"
say "  gcp_service_account.json : $([ "$HAS_GCP" = 1 ] && echo PRESENT || echo absent)"
say "  oci_config + oci_key.pem : $([ "$HAS_OCI" = 1 ] && echo PRESENT || echo absent)"
say "  fly_token                : $([ "$HAS_FLY" = 1 ] && echo PRESENT || echo absent)"

# ---------- the worker env file (lane keys + GitHub token), mode 600 --------
WENV="${WORKER_ENV_FILE:-/workspace/.pool/worker.env}"
make_worker_env() {
  mkdir -p "$(dirname "$WENV")"
  python3 - "$WENV" <<'PY'
import json, os, sys
out = sys.argv[1]
pool = '/workspace/.pool'
vals = {}
try:
    creds = json.load(open(os.path.join(pool, 'credentials.json')))
except Exception:
    creds = {}
for k in ('MEGADAEMON_LLM_GROQ', 'MEGADAEMON_LLM_COHERE', 'MEGADAEMON_LLM_GEMINI', 'MEGADAEMON_LLM_NVIDIA'):
    if creds.get(k):
        vals[k] = creds[k]
try:
    for line in open(os.path.join(pool, 'session.env')):
        if line.startswith('GITHUB_TOKEN='):
            vals['GITHUB_TOKEN'] = line.strip().split('=', 1)[1]
except Exception:
    pass
for k in ('GITHUB_TOKEN', 'MEGADAEMON_LLM_GROQ', 'MEGADAEMON_LLM_COHERE', 'MEGADAEMON_LLM_GEMINI', 'MEGADAEMON_LLM_NVIDIA'):
    if os.environ.get(k):
        vals[k] = os.environ[k]
if not vals:
    print('no lane keys available for the worker env file')
    sys.exit(0)
fd = os.open(out, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
with os.fdopen(fd, 'w') as fh:
    for k, v in sorted(vals.items()):
        fh.write('%s=%s\n' % (k, v.replace('\n', '')))
os.chmod(out, 0o600)
print('worker env file %s (mode 600): %s' % (out, ', '.join(sorted(vals))))
PY
}
make_worker_env || true

run_actions() {
  say "FALLING BACK to GitHub Actions (the always-available lane)"
  python3 "$HERE/actions_dispatch.py" --lane ci --version "$VERSION" --max-drafts "$MAX_DRAFTS" \
      --wait "${ACTIONS_WAIT:-0}" || say "actions_dispatch reported an error (non-fatal)"
  return 0
}

gcp_ssh_confirm() {
  local ip="$1" zone="$2" inst="$3"
  if command -v gcloud >/dev/null 2>&1; then
    say "confirming SSH with: gcloud compute ssh $inst --zone $zone --command true"
    if gcloud compute ssh "$inst" --zone "$zone" --quiet --command true; then
      say "gcloud compute ssh: REACHABLE"
    else
      say "gcloud compute ssh: NOT reachable yet (the VM may still be booting; retry in a minute)"
    fi
  else
    say "gcloud CLI is not installed here: SSH confirm not possible from this host."
    say "  from a machine with the Cloud SDK:"
    say "    gcloud compute ssh $inst --zone $zone --command 'sudo tail -n 40 /var/log/ags2_worker.log'"
    say "  or:  ssh debian@$ip   (after adding your key to the instance)"
  fi
}

LANE="${LANE_REQUEST}"
if [ "$LANE" = "auto" ]; then
  if [ "$HAS_GCP" = 1 ]; then LANE="gcp"
  elif [ "$HAS_OCI" = 1 ]; then LANE="oci"
  elif [ "$HAS_FLY" = 1 ]; then LANE="fly"
  else LANE="actions"; fi
fi
say "selected lane: $LANE"
if [ "$DRY" = 1 ]; then
  say "dry run: would boot lane '$LANE' (set --lane to override); stopping"
  exit 0
fi
if [ ! -f "$STARTUP" ]; then
  say "startup script missing: $STARTUP"
  exit 2
fi

case "$LANE" in
  gcp)
    if [ "$HAS_GCP" != 1 ]; then
      say "lane gcp needs $SECRETS_DIR/gcp_service_account.json (absent)"
      exit 2
    fi
    python3 "$HERE/gcp_provision.py" --sa "$SECRETS_DIR/gcp_service_account.json" \
        --startup "$STARTUP" --env-file "$WENV" --out "$HERE/out_gcp.json" "${EXTRA_GCP[@]}"
    rc=$?
    if [ "$rc" != 0 ]; then
      say "gcp lane failed (rc=$rc) -> falling back"
      run_actions
      [ "$STRICT" = 1 ] && exit "$rc"
      exit 0
    fi
    say "--- keyless Vertex Gemini check (token from the SA key, no API key) ---"
    python3 "$HERE/gcp_vertex_check.py" --sa "$SECRETS_DIR/gcp_service_account.json" || say "vertex check: not working (see statuses above)"
    INST="$(python3 -c "import json;d=json.load(open('$HERE/out_gcp.json'));print(d['instance'], d['zone'], d['ip'])" 2>/dev/null || echo "")"
    if [ -n "$INST" ]; then
      set -- $INST
      gcp_ssh_confirm "$3" "$2" "$1"
    fi
    ;;
  oci)
    if [ "$HAS_OCI" != 1 ]; then
      say "lane oci needs oci_config and oci_key.pem (absent)"
      exit 2
    fi
    python3 "$HERE/oci_provision.py" --config "$SECRETS_DIR/oci_config" --key "$SECRETS_DIR/oci_key.pem" \
        --startup "$STARTUP" --env-file "$WENV" --out "$HERE/out_oci.json" "${EXTRA_OCI[@]}"
    rc=$?
    if [ "$rc" != 0 ]; then
      say "oci lane failed (rc=$rc) -> falling back"
      run_actions
      [ "$STRICT" = 1 ] && exit "$rc"
      exit 0
    fi
    ;;
  fly)
    if [ "$HAS_FLY" != 1 ]; then
      say "lane fly needs $SECRETS_DIR/fly_token (absent)"
      exit 2
    fi
    python3 "$HERE/fly_provision.py" --token-file "$SECRETS_DIR/fly_token" \
        --startup "$STARTUP" --env-file "$WENV" --out "$HERE/out_fly.json" "${EXTRA_FLY[@]}"
    rc=$?
    if [ "$rc" != 0 ]; then
      say "fly lane failed (rc=$rc) -> falling back"
      run_actions
      [ "$STRICT" = 1 ] && exit "$rc"
      exit 0
    fi
    ;;
  actions)
    run_actions
    ;;
  *)
    say "unknown lane: $LANE (auto|gcp|oci|fly|actions)"
    exit 64
    ;;
esac
exit 0
