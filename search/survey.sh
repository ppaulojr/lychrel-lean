#!/bin/sh
# random-start survey: bases given as args, 20000 trials each
for B in "$@"; do
  ./lyfam $B 20000 7 120 4000 260 8 10 > survey/fam_$B.txt 2> survey/log_$B.txt
done
