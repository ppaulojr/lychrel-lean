"""Base 2: dynamics of the two-parameter configurations 10 1^a 01 0^b (Sprague's family is a = b).
For each (a, b), iterate reverse-and-add and record every step at which the state again has the form
10 1^p 01 0^q; print the sequence of (step, p, q) and a summary of the rule.
usage: python3 -B explore2.py amax steps"""
import re, sys
from family import step

PAT = re.compile(r"^10(1+)01(0+)$")
def show(d):
    return "".join(map(str, d))

def track(a, b, steps):
    d = [1, 0] + [1] * a + [0, 1] + [0] * b
    out = []
    for k in range(1, steps + 1):
        if d == d[::-1]:
            return out, f"palindrome at step {k - 1}"
        d = step(d, 2)
        m = PAT.match(show(d))
        if m:
            out.append((k, len(m.group(1)), len(m.group(2))))
    return out, "running"

if __name__ == "__main__":
    amax = int(sys.argv[1]); steps = int(sys.argv[2])
    for a in range(1, amax + 1):
        for b in range(1, amax + 1):
            seq, st = track(a, b, steps)
            s = " ".join(f"{k}:({p},{q})" for k, p, q in seq[:14])
            print(f"a={a:2d} b={b:2d} [{st}] {s}{' ...' if len(seq) > 14 else ''}")
