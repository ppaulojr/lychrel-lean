# Running the base-10 search on a large machine

`famdfs3` is the parallel, resumable version of `famdfs2`. It splits the search by
overflow pattern (which of the K steps carry out of the top digit). States of different
patterns never meet, so the split explores exactly the same tree. It reproduces the earlier
single-process results: base 10, K = 12, 13 and 14 give the same state counts (104,699,
30,212 and 1,495,284) and no family.

## What is known about K = 16 in base 10

On 4 cores, 32,765 of the 32,767 overflow patterns finish in under three minutes with no
family. The two left are the alternating patterns `5555` and `aaaa` (an overflow every other
step), which are rotations of each other. Measured on one core: about 64 million nodes and
37,000 new states per second, so the memo grows by about 3 GB per hour per hard pattern.
We do not know how long they run.

## Machine

128 GB of RAM and 8 to 16 cores is enough to run both hard patterns for about a day
(`heavy_memo_bits` = 31, 32 GiB each) while the other cores sweep K = 17 to 20.

## Setup (Ubuntu 24.04)

```
sudo apt-get update && sudo apt-get install -y build-essential git tmux
git clone https://github.com/ppaulojr/lychrel-lean && cd lychrel-lean/search
gcc -O3 -march=native -o famdfs3 famdfs3.c
tmux new -s b10 'bigbox/run_b10.sh 16 14 26 31; bash'
```

Monitor with `tail -f out/b10k16.heavy.*.log` (one PROGRESS line every 10 minutes) and
`free -g`. If the machine stops, run the same command again: finished jobs are skipped.
Results are in `out/b10k16.jobs` (one line per pattern) and `out/b10k16.sol.*` (families, if any).
The last line of a run says EXHAUSTIVE, NOT EXHAUSTIVE or INCOMPLETE.

## One-step setup on a cloud machine

`digitalocean-user-data.sh` does the whole setup and run on a fresh Ubuntu machine with
16 vCPUs and 128 GB (written for a DigitalOcean Memory-Optimized droplet). Paste these two lines
as the machine's user data / initialization script:

```
#!/bin/bash
curl -fsSL https://raw.githubusercontent.com/ppaulojr/lychrel-lean/main/search/bigbox/digitalocean-user-data.sh | bash
```

It runs period 16 (the two hard patterns for at most 40 hours) and, on the other cores,
step 1 of periods 17 to 20. Progress goes to `/root/STATUS.txt`. Destroy the machine when it
is done: a stopped droplet still bills.
