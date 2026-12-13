#!/bin/sh
# sweep.sh <outfile> <Wmax> <Qmax> <cap> <bases...> : try K = 2..12 (even and odd), delta = 1, stop at first family per base
out=$1; W=$2; Q=$3; cap=$4; shift 4
for B in "$@"; do
  for K in 2 3 4 5 6 7 8 9 10 11 12; do
    ./famdfs $B $K 1 $W $Q 1 $cap >> $out 2>> $out.log
    if grep -q "^SOL $B " $out; then break; fi
  done
done
