#!/bin/sh
ulimit -s unlimited
for K in 15 16; do ./famdfs2_big 10 $K 4 4 100000 200 1 300000000000 >> runs3/b10_gen.txt 2>> runs3/b10_gen.log; done
