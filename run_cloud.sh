#!/usr/bin/env bash
# run_cloud.sh -- resumable, portable parallel shard driver.
#
# CHANGES FROM THE PREVIOUS VERSION (all three were real hazards):
#
#  1. CHUNKING.  Every shard re-walks the entire tree above split_depth. That
#     prefix costs ~0.25 s (depth 8) to ~3 s (depth 12) per PROCESS at k=15, so
#     one-task-per-process at depth 12 would burn ~170 CPU-hours re-deriving the
#     same prefix 195k times. A process now takes a CONTIGUOUS RANGE of task ids
#     and walks the prefix once for the whole range. Pick CHUNK so that
#     ntasks/CHUNK is a few hundred to a few thousand processes.
#
#  2. PARAMETER STAMPING.  The old resume check was `grep -q "^DONE" shard_N.log`
#     keyed only on shard index and OUTDIR -- and OUTDIR defaulted to
#     run_k${K}_shards, which depends only on k. Reusing a directory across runs
#     with a different split_depth / ntasks / binary would silently SKIP finished
#     shards and sum their STALE .err values. The run parameters are now stamped
#     into $OUTDIR/RUN_PARAMS and a mismatch aborts instead of resuming.
#
#  3. THE AGGREGATOR NOW READS .log AS WELL AS .err. It used to only grep .err
#     for EXPLORES=, never checking whether the shard exited cleanly.
#
# Also: SHARD_TIMEOUT default raised 120 -> 7200. At k=15 a single depth-8
# subtree can plausibly run tens of minutes; 120 s would kill it forever.
#
# Usage: bash run_cloud.sh <binary> <k> <split_depth> <ntasks> <parallel_jobs> \
#                          [outdir] [shard_timeout_s] [chunk]
set -uo pipefail
BIN="${1:?binary path}"; K="${2:?k}"; SPLIT_DEPTH="${3:?split_depth}"
NTASKS="${4:?ntasks}"; JOBS="${5:-4}"; OUTDIR="${6:-run_k${K}_d${3}_n${4}_shards}"
SHARD_TIMEOUT="${7:-7200}"; CHUNK="${8:-1}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
mkdir -p "$OUTDIR"

# ---- parameter stamp: refuse to resume a directory built with other settings --
if command -v sha256sum >/dev/null 2>&1; then BINHASH=$(sha256sum "$BIN" | cut -d' ' -f1)
else BINHASH=$(shasum -a 256 "$BIN" | cut -d' ' -f1); fi
STAMP="k=$K split_depth=$SPLIT_DEPTH ntasks=$NTASKS chunk=$CHUNK bin=$BINHASH"
if [ -f "$OUTDIR/RUN_PARAMS" ]; then
  OLD=$(cat "$OUTDIR/RUN_PARAMS")
  if [ "$OLD" != "$STAMP" ]; then
    echo "FATAL: $OUTDIR was built with different parameters." >&2
    echo "  existing: $OLD" >&2
    echo "  now:      $STAMP" >&2
    echo "Resuming would skip DONE shards and sum stale results. Use a new outdir." >&2
    exit 1
  fi
else
  printf '%s' "$STAMP" > "$OUTDIR/RUN_PARAMS"
fi

NCHUNK=$(( (NTASKS + CHUNK - 1) / CHUNK ))
echo "$NCHUNK processes x up to $CHUNK tasks each (ntasks=$NTASKS, split_depth=$SPLIT_DEPTH)"
export BIN K SPLIT_DEPTH NTASKS OUTDIR SHARD_TIMEOUT CHUNK

pids=""
c=0
while [ "$c" -lt "$NCHUNK" ]; do
  alive=""
  for p in $pids; do
    if kill -0 "$p" 2>/dev/null; then alive="$alive $p"; fi
  done
  pids="$alive"
  n=0; for p in $pids; do n=$((n+1)); done
  if [ "$n" -ge "$JOBS" ]; then sleep 1; continue; fi
  bash "$SCRIPT_DIR/run_shard.sh" "$c" &
  pids="$pids $!"
  c=$((c+1))
done
for p in $pids; do wait "$p" 2>/dev/null; done
echo "all $NCHUNK processes attempted."

python3 - "$OUTDIR" "$NCHUNK" << 'PYEOF'
import sys, re, os
outdir, nchunk = sys.argv[1], int(sys.argv[2])
totE = totS = maxN = done = 0
missing, suspect = [], []
for c in range(nchunk):
    errp, logp = f"{outdir}/shard_{c}.err", f"{outdir}/shard_{c}.log"
    try: s = open(errp).read()
    except FileNotFoundError: missing.append(c); continue
    e = re.search(r'EXPLORES=(\d+)', s); n = re.search(r'SUBSETS=(\d+)', s); m = re.search(r'MAXN=(\d+)', s)
    lines = open(logp).read().strip().splitlines() if os.path.exists(logp) else []
    status = lines[-1] if lines else ""
    if not (e and n and m):
        missing.append(c); continue
    # counts present but the process did not exit cleanly -> do NOT trust them
    if not status.startswith("DONE"):
        suspect.append((c, status or "<no log>")); continue
    totE += int(e.group(1)); totS += int(n.group(1)); maxN = max(maxN, int(m.group(1))); done += 1
print(f"processes complete: {done}/{nchunk}")
if missing: print(f"  MISSING/INCOMPLETE: {len(missing)} (rerun this same command to retry)")
if suspect:
    print(f"  *** {len(suspect)} have counts but no DONE status -- INVESTIGATE, not summed:")
    for c, st in suspect[:10]: print(f"      shard_{c}: {st}")
print(f"EXPLORES={totE} SUBSETS={totS} MAXN={maxN}")
if missing or suspect:
    print("TOTAL IS INCOMPLETE -- do not quote it as a result.")
PYEOF
