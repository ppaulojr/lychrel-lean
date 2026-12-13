#!/bin/sh
# sweep4.sh <tag> <dmax> <Pmax> <Q> <cap> <Kmax> <bases...> : stop at the first family per base
ulimit -s unlimited
tag=$1; D=$2; P=$3; Q=$4; cap=$5; KM=$6; shift 6
for B in "$@"; do
  K=2
  while [ $K -le $KM ]; do
    ./famdfs2 $B $K $D $P 100000 $Q 1 $cap >> runs3/$tag.txt 2>> runs3/$tag.log
    if grep -q "^SOL2 $B " runs3/$tag.txt; then break; fi
    K=$((K+1))
  done
done
