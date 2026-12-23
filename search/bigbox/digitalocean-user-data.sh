#!/bin/bash
# Base-10 run on one cloud machine (written for a DigitalOcean Memory-Optimized droplet,
# 16 vCPU / 128 GB, Ubuntu 24.04; works on any Ubuntu box of that size).
#
# Paste as the droplet's "user data" (initialization script):
#   #!/bin/bash
#   curl -fsSL https://raw.githubusercontent.com/ppaulojr/lychrel-lean/main/search/bigbox/digitalocean-user-data.sh | bash
#
# What it does, in a tmux session called b10:
#   1. period 16: every overflow pattern, each job capped at CAP nodes (all but the hard ones finish);
#   2. the capped (hard) patterns of period 16, one process each, big memo, at most HMAX hours;
#   3. at the same time, on the other cores: periods 17-20, step 1 only.
# Progress: /root/STATUS.txt (one line per milestone) and /root/lychrel-lean/search/out/*.log
# The droplet keeps billing until you DESTROY it (powering off does not stop billing).
set -x
K0=${K0:-16}; KS=${KS:-"17 18 19 20"}; CAP=${CAP:-100000000000}
MB=${MB:-27}; HB=${HB:-31}; W1=${W1:-14}; W2=${W2:-12}; HMAX=${HMAX:-40h}
ROOT=${ROOT:-/root}
if [ -z "$SKIP_SETUP" ]; then
  export DEBIAN_FRONTEND=noninteractive
  apt-get update -y && apt-get install -y build-essential git tmux
  cd $ROOT && git clone https://github.com/ppaulojr/lychrel-lean
fi
cd $ROOT/lychrel-lean/search && gcc -O3 -march=native -o famdfs3 famdfs3.c
cat > $ROOT/run_all.sh <<EOF
#!/bin/bash
ulimit -s unlimited
cd $ROOT/lychrel-lean/search
mkdir -p out
S=$ROOT/STATUS.txt
B=./famdfs3
log() { echo "\$(date -u '+%F %T') \$*" >> \$S; }
log "start: K0=$K0 KS='$KS' cap=$CAP heavy memo 2^$HB, max $HMAX"
\$B 10 $K0 4 4 100000 200 1 $CAP $MB $W1 out/b10k$K0 2> out/b10k$K0.sweep.log
log "K=$K0 step 1: \$(tail -1 out/b10k$K0.sweep.log)"
HARD=\$(grep -o 'capped: job [0-9a-f]*' out/b10k$K0.sweep.log | awk '{print \$3}')
log "K=$K0 hard patterns: \$(echo \$HARD)"
for p in \$HARD; do
  ( FAMDFS_ONLY=\$p FAMDFS_PROGRESS=600 timeout $HMAX \$B 10 $K0 4 4 100000 200 1 9000000000000000000 $HB 1 out/b10k$K0 2> out/b10k$K0.heavy.\$p.log
    log "K=$K0 hard job \$p ended (exit \$?): \$(tail -1 out/b10k$K0.heavy.\$p.log)" ) &
done
for K in $KS; do
  \$B 10 \$K 4 4 100000 200 1 $CAP 26 $W2 out/b10k\$K 2> out/b10k\$K.sweep.log
  log "K=\$K step 1: \$(tail -1 out/b10k\$K.sweep.log)"
done
wait
\$B 10 $K0 4 4 100000 200 1 $CAP 26 0 out/b10k$K0 2> out/b10k$K0.final.log
log "K=$K0 final: \$(tail -1 out/b10k$K0.final.log)"
log "done -- copy the results, then destroy the droplet"
EOF
chmod +x $ROOT/run_all.sh
if [ -n "$NO_TMUX" ]; then $ROOT/run_all.sh; else tmux new-session -d -s b10 $ROOT/run_all.sh; fi
