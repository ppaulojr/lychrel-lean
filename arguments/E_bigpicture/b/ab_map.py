"""Base 2: outcome map of 10 1^a 01 0^b over a grid of (a, b).
Outcome: P<k> palindrome at step k; F<k> reaches Sprague's family pattern 10 1^p 01 0^q with |p-q| <= 1 at step k;
? unresolved within T steps.  usage: python3 -B ab_map.py amin amax T"""
import re, sys
from family import step

PAT = re.compile(r"^10(1+)01(0+)$")
def outcome(a, b, T):
    d = [1, 0] + [1] * a + [0, 1] + [0] * b
    for k in range(0, T + 1):
        if k > 0 and d == d[::-1]:
            return f"P{k}"
        if k > 0:
            m = PAT.match("".join(map(str, d)))
            if m and abs(len(m.group(1)) - len(m.group(2))) <= 1:
                return f"F{k}"
        d = step(d, 2)
    return "?"

if __name__ == "__main__":
    lo, hi, T = map(int, sys.argv[1:4])
    print("rows a, columns b =", lo, "..", hi)
    for a in range(lo, hi + 1):
        print(f"a={a:3d}: " + " ".join(f"{outcome(a, b, T):>5s}" for b in range(lo, hi + 1)))
