"""Overflow pattern of every known family, for regression tests of back.c.
Prints: base K hexpattern source"""
import sys
from family import parse_sol, parse_sol2, member, step, min_n
for fn in ("families.txt", "families_m3.txt", "families_kusayama.txt"):
    for i, line in enumerate(open(fn)):
        line = line.strip()
        if not line: continue
        f = parse_sol2(line) if line.startswith("SOL2") else parse_sol(line)
        b, K = f["b"], f["K"]
        d = member(f, max(min_n(f), 3) + 2)
        pat = 0
        for s in range(K):
            e = step(d, b)
            if len(e) > len(d): pat |= 1 << s
            d = e
        print(b, K, format(pat, "x"), f"{fn}:{i+1}")
