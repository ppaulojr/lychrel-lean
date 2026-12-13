#!/bin/sh
# sweep2.sh <tag> <base> <dmax> <Pmax> <W> <Q> <cap> <K...>
tag=$1; B=$2; D=$3; P=$4; W=$5; Q=$6; cap=$7; shift 7
for K in "$@"; do
  ./famdfs2 $B $K $D $P $W $Q 1 $cap >> runs3/$tag.txt 2>> runs3/$tag.log
done
