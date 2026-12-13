#!/bin/sh
# sweep3.sh <tag> <base> <dmax> <Pmax> <Q> <cap> <K...>   (window unbounded: visited-once search)
ulimit -s unlimited
tag=$1; B=$2; D=$3; P=$4; Q=$5; cap=$6; shift 6
for K in "$@"; do
  ./famdfs2 $B $K $D $P 100000 $Q 1 $cap >> runs3/$tag.txt 2>> runs3/$tag.log
done
