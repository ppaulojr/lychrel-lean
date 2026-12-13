#!/bin/sh
ulimit -s unlimited
while read B Ks; do for K in $Ks; do ./famdfs2 $B $K 2 2 100000 60 1 10000000000 >> runs3/other2.txt 2>> runs3/other2.log; done; done <<LIST
6 4 8 12
9 10 11
12 12
14 8 10 12
15 12
18 10 12
19 10 12
21 11 12
22 10
23 8 12
24 8 11 12
25 11 12
27 8 10 12
28 8 12
29 8 12
30 8 10 12
31 8 12
33 12
34 6 10 11 12
35 8 10 12
36 8 12
LIST
