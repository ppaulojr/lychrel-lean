"""Perturbation experiments on self-reproducing families (reverse-and-add in base b).
For a family member(n) = X u^n Y v^n Z (msb first), perturb one digit (or several), iterate whole laps and
describe each lap's state with run-length compression, to see whether a defect heals, persists, moves or spreads.
usage: python3 -B defects.py"""
import sys
from family import parse_sol, parse_sol2, member, step, SYM

def desc(d, minrun=5):
    out, i = [], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]:
            j += 1
        out.append(SYM[d[i]] * (j - i) if j - i < minrun else f"[{SYM[d[i]]}^{j - i}]")
        i = j
    return "".join(out)

def ispal(d):
    return d == d[::-1]

def fams():
    out = {}
    for fn in ("families.txt", "families_kusayama.txt"):
        for line in open(fn):
            if not line.startswith("SOL"):
                continue
            f = parse_sol2(line) if line.startswith("SOL2") else parse_sol(line)
            key = (f["b"], f["K"], len(member(f, 0)))
            out.setdefault(f["b"], f)          # first family per base
    return out

def nearest_member(f, d, nmax=400):
    """Return n if d equals member(f, n) for some n, else None."""
    L0 = len(member(f, 0)); per = len(member(f, 1)) - L0
    if per <= 0 or (len(d) - L0) % per:
        return None
    n = (len(d) - L0) // per
    return n if 0 <= n <= nmax and member(f, n) == d else None

def run(f, d, laps, label, show_every=1):
    b, K = f["b"], f["K"]
    print(f"--- base {b} K={K} {label}")
    print(f"   lap 0: {desc(d)}")
    for lap in range(1, laps + 1):
        for s in range(K):
            if ispal(d):
                print(f"   PALINDROME at lap {lap - 1} step {s}: {desc(d)}"); return "palindrome"
            d = step(d, b)
        n = nearest_member(f, d)
        if lap % show_every == 0 or n is not None:
            print(f"   lap {lap}: {'== member(%d)' % n if n is not None else desc(d)}")
        if n is not None:
            return f"healed at lap {lap}"
    return "unresolved"

if __name__ == "__main__":
    F = fams()
    n = 40
    for b in (2, 4, 26, 11):
        f = F[b]
        x = member(f, n)
        X = f["X"] if "X" in f else None
        top = len(f["X"])                      # high block occupies indices top .. top+n-1 (msb-first list)
        low_start = len(x) - len(f["Z"]) - n   # low block occupies low_start .. low_start+n-1
        for depth in (3, 15):
            for where in ("high", "low"):
                d = list(x)
                i = top + depth if where == "high" else low_start + n - 1 - depth
                d[i] = (d[i] + 1) % b
                res = run(f, d, 12 if b != 2 else 25, f"member({n}), digit {where} block depth {depth} +1")
                print("   =>", res)
