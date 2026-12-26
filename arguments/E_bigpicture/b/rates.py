"""Block-length rates along a base-2 trajectory: every `lap` steps, list the long runs (>= minrun) and, when the
run pattern (sequence of long-run digits and the short words between them) is unchanged from the previous lap,
print the per-lap change of each long run.  Used on the defect example (Sprague member(40), low-block digit at
depth 15 flipped).  usage: python3 -B rates.py [steps]"""
import sys
from family import parse_sol, member, step

def runs(d, minrun):
    out, i, word = [], 0, []
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]:
            j += 1
        if j - i >= minrun:
            out.append(("".join(map(str, word)), d[i], j - i)); word = []
        else:
            word += d[i:j]
        i = j
    return out, "".join(map(str, word))

f = parse_sol(open("families.txt").readlines()[4])          # base 2: 10 1^n 10001 0^n 00
n = 40; d = member(f, n)
i = len(d) - len(f["Z"]) - n + n - 1 - 15; d[i] ^= 1
steps = int(sys.argv[1]) if len(sys.argv) > 1 else 160
prev = None
for k in range(1, steps + 1):
    d = step(d, 2)
    if k % 4 == 0:
        r, tail = runs(d, 5)
        shape = tuple((w, dg) for w, dg, _ in r) + (tail,)
        lens = [L for _, _, L in r]
        if prev and prev[0] == shape:
            delta = [a - b for a, b in zip(lens, prev[1])]
            print(f"step {k:3d} len {len(d)}: lengths {lens}  per-lap change {delta}")
        else:
            print(f"step {k:3d} len {len(d)}: new shape, lengths {lens}")
        prev = (shape, lens)
