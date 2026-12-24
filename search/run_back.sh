#!/bin/sh
# Base-10 sweep with the backward search (back.c), period by period, on this machine.
#
#   ./run_back.sh [first K] [last K] [workers] [max states per worker]
#   defaults:      12         20      physical cores   50000000 (up to about 1.2 GB per worker)
#
# For each period K:
#   1. back.c runs every overflow pattern (one per rotation class) in parallel;
#   2. patterns that hit the state limit (CAPPED) are run again, one at a time, with 8x the limit;
#   3. patterns that back.c cannot settle (REACHABLE, or still CAPPED) are checked with the
#      outside-in search famdfs3.c, with limits that cover every split of the growth into block
#      pairs. sol=0 cuts=0 nodecap=0 there also excludes the pattern.
# Results go to out-back/: one file per period, plus summary-kK.txt and progress.log.
# Everything resumes: after a stop or a reboot, run the same command again.
# On a Mac the run keeps the computer awake (caffeinate) until it ends.
set -e
cd "$(dirname "$0")"
if [ -z "$RUN_BACK_AWAKE" ] && command -v caffeinate >/dev/null 2>&1; then
  RUN_BACK_AWAKE=1 exec caffeinate -i "$0" "$@"
fi
K1=${1:-12}; K2=${2:-20}
CORES=$(sysctl -n hw.physicalcpu 2>/dev/null || getconf _NPROCESSORS_ONLN)
W=${3:-$CORES}; M=${4:-50000000}
ulimit -s unlimited 2>/dev/null || ulimit -s 65520 2>/dev/null || true
cc -O3 -march=native -o back back.c
cc -O3 -march=native -w -o famdfs3 famdfs3.c
mkdir -p out-back
log() { echo "$(date '+%Y-%m-%d %H:%M:%S') $*" | tee -a out-back/run.log; }
K=$K1
while [ "$K" -le "$K2" ]; do
  R=out-back/b10k$K.txt
  log "K=$K: sweep with $W workers, up to $M states each"
  ./back sweep 10 "$K" "$M" "$W" "$R" 2>> out-back/progress.log > out-back/summary-k$K.txt
  if grep -q '^  CAPPED' out-back/summary-k$K.txt; then
    log "K=$K: capped patterns again, one at a time, $((8 * M)) states"
    ./back sweep 10 "$K" $((8 * M)) 1 "$R" 2>> out-back/progress.log > out-back/summary-k$K.txt
  fi
  log "K=$K: $(head -1 out-back/summary-k$K.txt)"
  for p in $(awk '$1 == "REACHABLE" || $1 == "CAPPED" {print $2}' out-back/summary-k$K.txt); do
    J=out-back/check-k$K-$p
    if [ -s "$J.jobs" ] && grep -q "nodecap=0" "$J.jobs"; then continue; fi
    ones=$(echo "obase=2; ibase=16; $(echo "$p" | tr a-f A-F)" | bc | tr -cd 1 | wc -c | tr -d ' ')
    h=$((ones / 2)); [ "$h" -gt 8 ] && { log "K=$K pattern $p: $ones overflows, too many for famdfs3"; continue; }
    log "K=$K pattern $p: checking with famdfs3 (up to $h block pairs, growth up to $h)"
    FAMDFS_ONLY=$p ./famdfs3 10 "$K" "$h" "$h" 100000 200 1 50000000000 26 1 "$J" 2> "$J.log" || true
    log "K=$K pattern $p: $(cat "$J.jobs" 2>/dev/null | tail -1)"
  done
  K=$((K + 1))
done
log "done: see out-back/summary-k*.txt and out-back/check-*.jobs"
