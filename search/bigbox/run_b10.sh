#!/bin/sh
# Exhaustive search for self-reproducing families in base 10, one period K at a time.
#   ./run_b10.sh <K> [workers] [sweep_memo_bits] [heavy_memo_bits]
# Phase 1 runs every overflow pattern with a per-job cap of 1e11 nodes (about 25 min on one core).
# Phase 2 reruns the capped patterns (the hard ones) in parallel, one process each, with a big memo
# and no cap. Everything is resumable: run the same command again after a stop.
# Memory: phase 1 uses workers * 16 * 2^sweep_memo_bits bytes; phase 2 uses
# (number of hard patterns) * 16 * 2^heavy_memo_bits bytes (31 -> 32 GiB each).
set -e
ulimit -s unlimited
K=${1:-16}; W=${2:-$(nproc)}; MB=${3:-26}; HB=${4:-31}
BIN=$(dirname "$0")/../famdfs3
OUT=out; mkdir -p $OUT; P=$OUT/b10k$K
echo "== phase 1: K=$K, $W workers ($(date))"
$BIN 10 $K 4 4 100000 200 1 100000000000 $MB $W $P 2> $P.sweep.log || true
tail -1 $P.sweep.log
HARD=$(grep -o 'capped: job [0-9a-f]*' $P.sweep.log | awk '{print $3}')
[ -z "$HARD" ] && { echo "no hard patterns"; exit 0; }
echo "== phase 2: hard patterns: $HARD ($(date))"
for p in $HARD; do
  FAMDFS_ONLY=$p FAMDFS_PROGRESS=600 $BIN 10 $K 4 4 100000 200 1 9000000000000000000 $HB 1 $P 2> $P.heavy.$p.log &
done
wait
$BIN 10 $K 4 4 100000 200 1 100000000000 $MB 0 $P 2>&1 | tail -3
