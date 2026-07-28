#!/usr/bin/env bash
# Runs ONE PROCESS covering a contiguous range of task ids, with a hand-rolled
# timeout (no dependency on GNU coreutils `timeout`, absent on macOS by default).
# Reads BIN/K/SPLIT_DEPTH/NTASKS/OUTDIR/SHARD_TIMEOUT/CHUNK from env,
# chunk index from $1.
#
# The binary is invoked as:  $BIN <k> <split_depth> <task_lo> <ntasks> <task_hi>
# It walks the tree above split_depth ONCE and then runs task ids [lo,hi).
set -u
set +m 2>/dev/null   # disable job-control monitor mode: stops bash from printing
                     # "Terminated: 15" notifications when we intentionally kill
                     # our own background watcher/worker below -- purely cosmetic.
c="$1"
LO=$(( c * CHUNK ))
HI=$(( LO + CHUNK )); [ "$HI" -gt "$NTASKS" ] && HI="$NTASKS"
log="$OUTDIR/shard_${c}"
if grep -q "^DONE" "$log.log" 2>/dev/null; then exit 0; fi

{
  "$BIN" "$K" "$SPLIT_DEPTH" "$LO" "$NTASKS" "$HI" > "$log.out" 2> "$log.err" &
  pid=$!
  # The watcher POLLS instead of doing one long `sleep`. Two reasons, both real:
  #  * `kill $watcher` kills the subshell but NOT a `sleep` child it is blocked
  #    on. With a 2 h timeout that orphan lingers for 2 h per shard; across
  #    thousands of shards you run out of process slots.
  #  * That orphan also inherits the driver's stdout, so anything piping
  #    run_cloud.sh (`| tee`, `| tail`) blocks until the sleep finally exits.
  # Redirecting the watcher's fds to /dev/null closes the second hole outright.
  ( n=0
    while [ "$n" -lt "${SHARD_TIMEOUT:-7200}" ]; do
      sleep 1
      n=$((n+1))
      kill -0 "$pid" 2>/dev/null || exit 0    # worker finished: stand down
    done
    kill -TERM "$pid" 2>/dev/null
  ) </dev/null >/dev/null 2>&1 &
  watcher=$!
  wait "$pid" 2>/dev/null
  rc=$?
  kill "$watcher" 2>/dev/null
  wait "$watcher" 2>/dev/null
} 2>/dev/null

if [ "$rc" -eq 100 ]; then
  echo "COUNTEREXAMPLE tasks=[$LO,$HI)" >> "$log.log"
  cat "$log.out" >> "$OUTDIR/COUNTEREXAMPLE_FOUND.txt"
  echo "!!! chunk $c (tasks [$LO,$HI)) FOUND A COUNTEREXAMPLE !!!" >&2
elif [ "$rc" -eq 0 ]; then
  echo "DONE tasks=[$LO,$HI)" >> "$log.log"
else
  echo "TIMEOUT_OR_FAILED rc=$rc tasks=[$LO,$HI)" >> "$log.log"
fi
