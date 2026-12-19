#!/usr/bin/env bash
# worker_run.sh - the heavy CPU work of a worker (NOT the DOSBox compile: that stays
# in the GitHub Actions / local DOSBox pool, one DOSBox at a time).
#
#   (a) object-dump / normalize / diff sweep  (the judge.py logic, via sweep_worker.py)
#   (b) external-call resolution              (tools/resolve_externals.py)
#   (c) LLM drafting                          (work/parasite/draft_shard.py, lanes from research/lanes.json)
#
# Results are committed to work/lanes/<lane>/ and pushed to refs/heads/worker/<lane>
# of the fork. NEVER force-push. Explicit paths only (never git add -A).
set -u -o pipefail

LANE="${WORKER_LANE:-ci}"
REPO="${WORKER_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}"
VERSION="${WORKER_VERSION:-2.06}"
MAX_DRAFTS="${WORKER_MAX_DRAFTS:-40}"
OUT="$REPO/work/lanes/$LANE"
OBJ_DIR="${WORKER_OBJ_DIR:-/workspace/doswork/ags206/src}"
mkdir -p "$OUT"
export PYTHONUNBUFFERED=1
log() { echo "[worker:$LANE $(date -u +%H:%M:%S)] $*"; }
log "repo=$REPO version=$VERSION max_drafts=$MAX_DRAFTS"

# ---------- 0. objects of the DJGPP build (produced elsewhere, consumed here) ----------
if [ -n "${WORKER_OBJ_ARCHIVE:-}" ]; then
  python3 "$REPO/tools/lanes/fetch_objects.py" --archive "$WORKER_OBJ_ARCHIVE" --dest "$OBJ_DIR" || log "object archive failed"
elif [ ! -d "$OBJ_DIR" ] || ! ls "$OBJ_DIR"/*.O >/dev/null 2>&1; then
  if [ -n "${GITHUB_TOKEN:-}" ]; then
    python3 "$REPO/tools/lanes/fetch_objects.py" --artifact engine-objs-ags206 --dest "$OBJ_DIR" || true
  fi
fi
HAVE_OBJ=0
if ls "$OBJ_DIR"/*.O >/dev/null 2>&1; then HAVE_OBJ=1; fi
log "objects: HAVE_OBJ=$HAVE_OBJ dir=$OBJ_DIR"

# ---------- (a) the normalize / diff sweep, (b) the external resolution ----------
if [ "$HAVE_OBJ" = 1 ]; then
  export WORKER_OBJ_DIR="$OBJ_DIR"
  # judge_local.py resolves ORIG under the repo and the objects under WORKER_OBJ_DIR
  if [ "$VERSION" = "2.06" ]; then
    python3 "$REPO/tools/lanes/sweep_worker.py" \
        --json "$OUT/sweep_2.06.json" --tsv "$OUT/sweep_2.06.tsv" --quiet \
        > "$OUT/sweep_2.06.log" 2>&1 || log "sweep_worker failed (see $OUT/sweep_2.06.log)"
    tail -n 12 "$OUT/sweep_2.06.log" || true
  else
    log "sweep_worker covers 2.06 (the 2.07/2.20/2.50 symbol lists are still landing); skipping sweep for $VERSION"
  fi
  # b) resolve the unresolved call targets of the engine image against the same objects
  IMG=""
  SYM=""
  case "$VERSION" in
    2.06) IMG="$REPO/ags206/orig/ac.coff"; SYM="$REPO/ags206/orig/ac_symbols_resolved.txt" ;;
    2.07) IMG="$REPO/ags207/orig/ac.coff"; SYM="$REPO/work/parasite/2.07/ac_symbols_resolved.txt" ;;
  esac
  if [ -n "$IMG" ] && [ -f "$IMG" ] && [ -f "$SYM" ]; then
    CANDS=""
    for f in "$OBJ_DIR"/*.O; do CANDS="$CANDS --candidate $f"; done
    # shellcheck disable=SC2086
    python3 "$REPO/tools/resolve_externals.py" --image "$IMG" --symbols "$SYM" \
        $CANDS --report "$OUT/externals_$VERSION.json" \
        --out-symbols "$OUT/externals_$VERSION.symbols.txt" --quiet \
        > "$OUT/externals_$VERSION.log" 2>&1 || log "resolve_externals failed (see $OUT/externals_$VERSION.log)"
    tail -n 6 "$OUT/externals_$VERSION.log" 2>/dev/null || true
  fi
else
  log "SKIP sweep+externals: no DJGPP objects (set WORKER_OBJ_ARCHIVE, or upload the Actions artifact 'engine-objs-ags206')"
fi

# ---------- (c) the drafting harness against the free lanes of research/lanes.json ----------
LANE_LIST=""
for lane in groq cohere gemini; do
  case "$lane" in
    groq)   var=MEGADAEMON_LLM_GROQ ;;
    cohere) var=MEGADAEMON_LLM_COHERE ;;
    gemini) var=MEGADAEMON_LLM_GEMINI ;;
  esac
  if [ -n "${!var:-}" ]; then LANE_LIST="${LANE_LIST:+${LANE_LIST},}$lane"; fi
done
if [ -z "$LANE_LIST" ]; then
  log "SKIP drafting: no lane key in the environment (MEGADAEMON_LLM_GROQ / _COHERE / _GEMINI are empty)"
else
  log "drafting lanes: $LANE_LIST"
  SHARDS=$(python3 -c "import json;d=json.load(open('$REPO/research/shards.json'));print(' '.join(s['id'] for s in d['shards'] if s.get('functions')))")
  for sh in $SHARDS; do
    log "shard $sh (limit $MAX_DRAFTS)"
    python3 "$REPO/work/parasite/draft_shard.py" --version "$VERSION" --shard "$sh" \
        --lanes "$LANE_LIST" --limit "$MAX_DRAFTS" --out "$OUT/drafts/$sh" \
        >> "$OUT/draft_$sh.log" 2>&1 || log "draft_shard $sh failed"
    tail -n 2 "$OUT/draft_$sh.log" 2>/dev/null || true
  done
fi

# ---------- summary ----------
{
  echo "# worker/$LANE  $(date -u +%FT%TZ)"
  echo
  echo "- version: $VERSION"
  echo "- objects present: $HAVE_OBJ"
  echo "- lanes: ${LANE_LIST:-none}"
  echo "- sweep json: $(basename "$OUT/sweep_$VERSION.json" 2>/dev/null) $([ -f "$OUT/sweep_$VERSION.json" ] && echo present || echo absent)"
  echo "- externals report: $([ -f "$OUT/externals_$VERSION.json" ] && echo present || echo absent)"
  echo "- drafts: $(ls "$OUT/drafts"/*/*.c 2>/dev/null | wc -l)"
  echo
  echo "Drafts and sweep reports are ADVISORY until the compile+diff gate accepts them."
} > "$OUT/SUMMARY.md"

# ---------- publish: worker/<lane> branch, explicit paths, fetch+merge, NEVER force ----------
cd "$REPO" || exit 0
git config user.name "ags2-worker"
git config user.email "worker@boolforge.local"
git switch -C "worker/$LANE" >/dev/null 2>&1 || git checkout -B "worker/$LANE" >/dev/null 2>&1 || true
git add -- "work/lanes/$LANE"
if git diff --cached --quiet; then
  log "nothing new to commit"
else
  git commit -m "worker($LANE): sweep + externals + drafts for $VERSION" >/dev/null || log "commit failed"
  git fetch https://github.com/boolforge/ags2_decomp.git "worker/$LANE" >/dev/null 2>&1 && git merge FETCH_HEAD --no-edit >/dev/null 2>&1 || true
  if [ -n "${GITHUB_TOKEN:-}" ]; then
    git -c credential.helper='!f() { echo username=x-access-token; echo password=$GITHUB_TOKEN; }; f' \
        push https://github.com/boolforge/ags2_decomp.git "HEAD:refs/heads/worker/$LANE" \
        && log "pushed worker/$LANE" || log "push failed (non-fatal)"
  else
    log "no GITHUB_TOKEN: results stay local in $OUT"
  fi
fi
exit 0
