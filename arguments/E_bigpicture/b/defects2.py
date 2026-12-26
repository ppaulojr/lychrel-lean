"""Fate of single-digit perturbations of family members (n = 40) in bases 2, 4, 11, 17, 26: after 60 laps, report
palindrome / longest run (structured & growing if the longest run exceeds 60) / dissolved (longest run < 12).
All interior positions of both blocks are tried (depth 1..38), perturbation +1 mod b.  usage: python3 -B defects2.py"""
from family import step
from defects import fams, member, ispal
def longest_run(d):
    best = cur = 1
    for i in range(1, len(d)):
        cur = cur + 1 if d[i] == d[i - 1] else 1
        best = max(best, cur)
    return best
F = fams()
for b in (2, 4, 11, 17, 26):
    f = F[b]; n = 40; x = member(f, n); K = f["K"]
    top = len(f["X"]); low_start = len(x) - len(f["Z"]) - n
    tally = {"pal": 0, "grow": 0, "dissolved": 0, "other": 0}
    for where in ("high", "low"):
        for depth in range(1, n - 1):
            d = list(x); i = top + depth if where == "high" else low_start + n - 1 - depth
            d[i] = (d[i] + 1) % b
            res = None
            for k in range(60 * K):
                if ispal(d): res = "pal"; break
                d = step(d, b)
            if res is None:
                L = longest_run(d)
                res = "grow" if L > 60 else ("dissolved" if L < 12 else "other")
            tally[res] += 1
    print(f"base {b} (K={K}): {tally}")
