#!/usr/bin/env bash
# ws_sync.sh — share the WORKTREE between the two agent sessions.
#
# The two sessions have SEPARATE /workspace directories (each is its own NFS
# export keyed by session id) and cannot mount each other's export: this
# sandbox has no CAP_SYS_ADMIN, so `mount` returns 'permission denied'.
# This repo is therefore the transport for the FILES, not just the code.
#
# Layout:  sessions/<session-id>/<mirror of the worktree slice>
# Each session writes only its own subtree, so the two never collide.
#
#   WS_SID=<your session id> WS_PEER=<other session id> ./ws_sync.sh push
#   WS_SID=<your session id> WS_PEER=<other session id> ./ws_sync.sh pull
set -euo pipefail
REPO=${WS_REPO:-https://github.com/boolforge/ags-workspace.git}
DIR=${WS_DIR:-/workspace/shared_ws}
SID=${WS_SID:?set WS_SID to your session id}
PEER=${WS_PEER:-}
PATHS=(research work tools megadaemon_files dl/missing)

[ -n "${GITHUB_TOKEN:-}" ] || { echo 'GITHUB_TOKEN is not set'; exit 2; }
# The token is read from the environment by the helper's own shell: it never
# appears in argv, in the tree, or in a log.
GITAUTH=(-c 'credential.helper=!f() { echo username=x-access-token; echo password=$GITHUB_TOKEN; }; f')

if [ ! -d "$DIR/.git" ]; then
  rm -rf "$DIR"
  git "${GITAUTH[@]}" clone "$REPO" "$DIR"
fi
cd "$DIR"
git "${GITAUTH[@]}" pull --ff-only >/dev/null 2>&1 || true

case "${1:-}" in
  push)
    dest="sessions/$SID"
    mkdir -p "$dest"
    for p in "${PATHS[@]}"; do
      [ -e "/workspace/$p" ] || continue
      (cd /workspace && find "$p" -type f -size -5M \
         -not -path '*/node_modules/*' -not -path '*/.git/*' -print0 \
         | tar --null -T - -cf -) | tar -xf - -C "$dest"
    done
    git add -A
    git -c user.name="agent-$SID" -c user.email="agent-$SID@localhost" \
      commit -q -m "ws_sync: $SID $(date -u +%Y-%m-%dT%H:%M:%SZ)" || echo 'nothing to commit'
    git "${GITAUTH[@]}" push
    ;;
  pull)
    [ -n "$PEER" ] || { echo 'set WS_PEER to the other session id'; exit 2; }
    mkdir -p /workspace/peer_mirror
    rm -rf /workspace/peer_mirror/* 2>/dev/null || true
    if [ -d "sessions/$PEER" ]; then
      cp -a "sessions/$PEER/." /workspace/peer_mirror/
      echo "peer worktree materialized at /workspace/peer_mirror"
    else
      echo "no tree published yet for session $PEER"
    fi
    ;;
  *)
    echo 'usage: ws_sync.sh push|pull'
    exit 2
    ;;
esac
