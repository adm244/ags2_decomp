#!/usr/bin/env bash
# install_megadaemon.sh - idempotent bootstrap of MegaDaemon on a fresh Ubuntu/Debian x86_64 host.
#
#   bash tools/lanes/install_megadaemon.sh            # install + start + verify
#   bash tools/lanes/install_megadaemon.sh --check    # liveness only
#
# It reuses the MegaDaemon repo (boolforge/megadaemon): its daemon binary, its Web UI
# cockpit (GET /health, /ui), its supervisor deploy/99-megadaemon.sh and its keeper
# deploy/97-megadaemon-keeper.sh. Under systemd it installs a systemd user unit with
# Restart=always (self-repairing); without systemd it runs the repo supervisor with a
# restart backoff and the keeper watchdog.
#
# NO credential is embedded here or passed in argv. Credentials arrive from the host
# environment or from files in ${SECRETS_IN:-/workspace/secrets_in} (mode 600) and are
# written to ${MEGADAEMON_PREFIX|$PREFIX}/megadaemon.env (mode 600) by python in-process.
set -u -o pipefail

PREFIX="${MEGADAEMON_PREFIX:-/opt/megadaemon}"
REPO_URL="${MEGADAEMON_REPO_URL:-https://github.com/boolforge/megadaemon.git}"
BRANCH="${MEGADAEMON_BRANCH:-main}"
LISTEN="${MEGADAEMON_LISTEN:-127.0.0.1:9090}"
STATE_DIR="${MEGADAEMON_STATE_DIR:-$PREFIX/state}"
NAME="${MEGADAEMON_INSTANCE_NAME:-$(hostname -s 2>/dev/null || hostname)}"
ROLE="${MEGADAEMON_INSTANCE_ROLE:-worker}"
LANE="${WORKER_LANE:-ci}"
SECRETS_DIR="${SECRETS_IN:-/workspace/secrets_in}"
COORD="${MEGADAEMON_COORDINATOR_URL:-}"
LOG_DIR="${MEGADAEMON_LOG_DIR:-/var/log/megadaemon}"
BIN="$PREFIX/megadaemon-core"
ENV_FILE="$PREFIX/megadaemon.env"
REPO_DIR="$PREFIX/repo"
HEALTH_URL="http://$LISTEN/health"

say() { echo "[install_megadaemon] $*"; }
http_code() { curl -s -o /dev/null -m 5 -w '%{http_code}' "$1" 2>/dev/null || true; }

CHECK=0
[ "${1:-}" = "--check" ] && CHECK=1

# ---------- 1. arch -----------------------------------------------------------
ARCH="$(uname -m)"
[ "$ARCH" = "x86_64" ] || { say "unsupported arch $ARCH (x86_64 only)"; exit 2; }

# ---------- 2. packages (best effort, idempotent) -----------------------------
SUDO=""
[ "$(id -u)" = 0 ] || SUDO="sudo"
if command -v apt-get >/dev/null 2>&1; then
  MISS=""
  for c in git curl jq python3; do command -v "$c" >/dev/null 2>&1 || MISS="$MISS $c"; done
  if [ -n "$MISS" ]; then
    say "installing:$MISS"
    $SUDO env DEBIAN_FRONTEND=noninteractive apt-get update -qq >/dev/null 2>&1 || true
    $SUDO env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq git curl jq python3 ca-certificates >/dev/null 2>&1 || say "apt-get failed (best effort)"
  fi
fi

live() {
  local code
  code="$(http_code "$HEALTH_URL")"
  [ "$code" = "200" ]
}

if [ "$CHECK" = 1 ]; then
  CTRL="$(http_code http://127.0.0.1:1/health)"   # control probe: a closed port must NOT answer 200
  code="$(http_code "$HEALTH_URL")"
  say "control probe (closed port) status=$CTRL | $HEALTH_URL status=$code"
  if [ "$code" = "200" ] && [ "$CTRL" != "200" ]; then
    say "LIVE  url=http://$LISTEN/ui"; exit 0
  fi
  say "NOT LIVE"; exit 1
fi

# ---------- 3. repo (reused, shallow) -----------------------------------------
if [ -d "$REPO_DIR/.git" ]; then
  git -C "$REPO_DIR" fetch --depth 1 origin "$BRANCH" >/dev/null 2>&1 && git -C "$REPO_DIR" reset --hard FETCH_HEAD >/dev/null 2>&1 || say "repo update failed (keeping existing checkout)"
else
  mkdir -p "$PREFIX"
  git clone --depth 1 --branch "$BRANCH" "$REPO_URL" "$REPO_DIR" || { say "clone failed: $REPO_URL"; exit 3; }
fi

# ---------- 4. binary: reuse, else Linux release asset, else cargo build ------
if [ ! -x "$BIN" ]; then
  TMP="$(mktemp -d)"
  URL="$(curl -fsSL -m 20 -H 'Accept: application/vnd.github+json' https://api.github.com/repos/boolforge/megadaemon/releases/latest 2>/dev/null | jq -r '[.assets[]? | select(.name | test("linux.*x86_64|x86_64.*linux")) | .browser_download_url] | first // empty' 2>/dev/null)"
  if [ -n "$URL" ]; then
    say "downloading release asset"
    if curl -fsSL -m 180 "$URL" -o "$TMP/megadaemon-core"; then
      [ -x "$BIN" ] && cp -p "$BIN" "$BIN.prev" 2>/dev/null || true
      install -m 755 "$TMP/megadaemon-core" "$BIN" && say "installed $BIN from release"
    fi
  fi
  if [ ! -x "$BIN" ]; then
    say "no Linux release asset: building rust-core with cargo"
    command -v cargo >/dev/null 2>&1 || { command -v apt-get >/dev/null 2>&1 && $SUDO env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq cargo >/dev/null 2>&1 || true; }
    if command -v cargo >/dev/null 2>&1 && [ -f "$REPO_DIR/rust-core/Cargo.toml" ]; then
      ( cd "$REPO_DIR/rust-core" && cargo build --release --bin megadaemon-core ) || say "cargo build failed"
      [ -f "$REPO_DIR/rust-core/target/release/megadaemon-core" ] && install -m 755 "$REPO_DIR/rust-core/target/release/megadaemon-core" "$BIN"
    fi
  fi
  rm -rf "$TMP"
fi
if [ ! -x "$BIN" ]; then
  say "BLOCKED: no megadaemon-core binary (no release asset for linux-x86_64 and no cargo build)"
  exit 4
fi

# ---------- 5. env file (mode 600): names printed, values never --------------
mkdir -p "$STATE_DIR" "$LOG_DIR" 2>/dev/null || { LOG_DIR="$PREFIX/logs"; mkdir -p "$LOG_DIR"; }
chmod 700 "$SECRETS_DIR" 2>/dev/null || true
python3 - "$ENV_FILE" "$PREFIX" "$STATE_DIR" "$LISTEN" "$NAME" "$ROLE" "$LANE" "$SECRETS_DIR" "$COORD" <<'PY'
import base64, os, sys
out, prefix, state, listen, name, role, lane, secrets, coord = sys.argv[1:10]
vals = {
    'MEGADAEMON_PREFIX': prefix,
    'MEGADAEMON_STATE_DIR': state,
    'MEGADAEMON_BIN': os.path.join(prefix, 'megadaemon-core'),
    'MEGADAEMON_LISTEN': listen,
    'MEGADAEMON_INSTANCE_NAME': name,
    'MEGADAEMON_INSTANCE_ROLE': role,
    'WORKER_LANE': lane,
    'MEGADAEMON_COORDINATOR_URL': coord,
    'MEGADAEMON_DRIVE_FOLDER': '1mh2jTVwvIX-ad2Q4u4e3WTdLjR3_rVdV',
    'MEGADAEMON_DRIVE_ARCHIVE': '1rWNNc6W6W0zW23yMrizb5c34XRDrxR4E',
    'MEGADAEMON_RESULTS_REPO': 'https://github.com/boolforge/ags2_decomp.git',
    'MEGADAEMON_RESULTS_BRANCH': 'worker/' + lane,
}
want = ['MEGADAEMON_API_KEY', 'GITHUB_TOKEN', 'MEGADAEMON_GDRIVE_CREDENTIAL',
        'MEGADAEMON_GOOGLE_ADC', 'MEGADAEMON_LLM_GROQ', 'MEGADAEMON_LLM_NVIDIA',
        'MEGADAEMON_LLM_COHERE', 'MEGADAEMON_LLM_GEMINI']
got = []
for k in want:
    v = os.environ.get(k, '')
    if not v:
        for fn in (k, k.lower(), k + '.txt'):
            p = os.path.join(secrets, fn)
            if os.path.isfile(p):
                v = open(p).read().strip()
                break
    if not v:
        continue
    if '\n' in v:
        vals[k + '__b64'] = base64.b64encode(v.encode()).decode()
    else:
        vals[k] = v
    got.append(k)
fd = os.open(out, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
with os.fdopen(fd, 'w') as fh:
    for k, v in sorted(vals.items()):
        fh.write('%s=%s\n' % (k, v))
os.chmod(out, 0o600)
print('env file %s (mode 600); credential names present: %s' % (out, ', '.join(got) if got else 'none'))
PY

# ---------- 6. supervisor: systemd user unit, else repo supervisor+keeper -----
USE_SYSTEMD=0
if command -v systemctl >/dev/null 2>&1 && systemctl --user show-environment >/dev/null 2>&1; then
  USE_SYSTEMD=1
  UNIT_DIR="$HOME/.config/systemd/user"
  mkdir -p "$UNIT_DIR"
  cat > "$UNIT_DIR/megadaemon.service" <<UNIT
[Unit]
Description=MegaDaemon (${NAME}) - self-repairing worker
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
EnvironmentFile=${ENV_FILE}
ExecStart=${BIN}
Restart=always
RestartSec=5
StartLimitIntervalSec=0

[Install]
WantedBy=default.target
UNIT
  systemctl --user daemon-reload
  systemctl --user enable megadaemon.service >/dev/null 2>&1 || true
  if systemctl --user is-active --quiet megadaemon.service; then
    say "systemd user unit already active"
  else
    systemctl --user start megadaemon.service || say "systemctl --user start failed"
  fi
  loginctl enable-linger "$(id -un)" >/dev/null 2>&1 || true
else
  say "systemd user session not available: using the repo supervisor + keeper"
  SUP="$PREFIX/99-megadaemon.sh"
  KEEP="$PREFIX/97-megadaemon-keeper.sh"
  [ -f "$REPO_DIR/deploy/99-megadaemon.sh" ] && cp -p "$REPO_DIR/deploy/99-megadaemon.sh" "$SUP" && chmod 755 "$SUP"
  [ -f "$REPO_DIR/deploy/97-megadaemon-keeper.sh" ] && cp -p "$REPO_DIR/deploy/97-megadaemon-keeper.sh" "$KEEP" && chmod 755 "$KEEP"
  if ! pgrep -f "99-megadaemon.sh" >/dev/null 2>&1; then
    if [ -f "$SUP" ]; then
      setsid nohup env MEGADAEMON_PREFIX="$PREFIX" MEGADAEMON_LOG="$LOG_DIR/megadaemon.log" MEGADAEMON_ENV_FILE="$ENV_FILE" bash "$SUP" >/dev/null 2>&1 &
      say "started repo supervisor $SUP"
    else
      say "BLOCKED: repo deploy/99-megadaemon.sh missing and no systemd"
      exit 5
    fi
  fi
  if [ -f "$KEEP" ] && ! pgrep -f "97-megadaemon-keeper.sh" >/dev/null 2>&1; then
    setsid nohup env MEGADAEMON_PREFIX="$PREFIX" MEGADAEMON_LOG="$LOG_DIR/megadaemon.log" bash "$KEEP" >/dev/null 2>&1 &
    say "started repo keeper $KEEP"
  fi
fi

# ---------- 7. liveness: HTTP status with a control probe ---------------------
CTRL="$(http_code http://127.0.0.1:1/health)"
CODE="000"
i=0
while [ "$i" -lt 30 ]; do
  CODE="$(http_code "$HEALTH_URL")"
  [ "$CODE" = "200" ] && break
  i=$((i + 1)); sleep 2
done
PUBLIC="${MEGADAEMON_PUBLIC_URL:-http://$LISTEN}"
say "control probe (closed port) status=$CTRL | health $HEALTH_URL status=$CODE"
if [ "$CODE" != "200" ] || [ "$CTRL" = "200" ]; then
  say "NOT LIVE after $((i * 2))s (status $CODE; a control probe answering 200 would make the check meaningless)"
  exit 1
fi

# ---------- 8. register with the coordinator (file always; HTTP if configured) -
python3 - "$STATE_DIR/host.json" "$NAME" "$LANE" "$ROLE" "$LISTEN" <<'PY'
import json, os, socket, sys, time
p, name, lane, role, listen = sys.argv[1:6]
doc = {'instance': name, 'role': role, 'lane': lane, 'listen': listen,
       'hostname': socket.gethostname(), 'registered': time.strftime('%FT%TZ', time.gmtime()),
       'service': 'megadaemon', 'url': 'http://' + listen + '/ui'}
json.dump(doc, open(p, 'w'), indent=1)
PY
if [ -n "$COORD" ]; then
  curl -fsS -m 10 -X POST -H 'Content-Type: application/json' --data-binary "@$STATE_DIR/host.json" "$COORD/api/fleet/register" >/dev/null 2>&1 && say "registered with coordinator" || say "coordinator registration failed (host.json kept locally)"
fi

say "LIVE  pid=$(pgrep -f megadaemon-core | head -1)  mode=$([ "$USE_SYSTEMD" = 1 ] && echo systemd-user || echo supervisor)"
say "reachable at: $PUBLIC/ui  (health: $HEALTH_URL -> 200)"
exit 0
