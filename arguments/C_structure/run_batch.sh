#!/bin/bash
# run_batch.sh <first> <count>: run jobs from jobs.txt sequentially (skip finished ones)
cd /home/claude/ideas/C_structure
sed -n "$1,$(( $1 + $2 - 1 ))p" jobs.txt | while read name; do
  if [ -f runs/${name}_acc.bin ]; then continue; fi
  ./tstat @seeds/${name}.txt 100000 runs/${name} 1000 10000 10 50000 100001 50 1000 10000 100000
done
