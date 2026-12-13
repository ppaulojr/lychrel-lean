"""Independent sanity check of a learned invariant: random accepted words -> step by plain
arithmetic -> must be accepted and not a palindrome; seed iterates must be accepted."""
import json, random, sys
from regular import fold, unfold, step_digits
from learn import to_digits
inv = json.load(open(sys.argv[1])); b = inv["base"]
delta = {(q, a): p for q, a, p in inv["delta"]}; acc = set(inv["accept"])
def accepts(w):
    q = 0
    for a in w:
        q = delta.get((q, a))
        if q is None: return False
    return q in acc
d = to_digits(inv["seed"], b)
for k in range(2000):
    assert accepts(fold(d, b)), ("seed iterate rejected", k)
    assert d != d[::-1]
    d = step_digits(d, b)
print(f"seed iterates 0..1999 accepted (last has {len(d)} digits)")
# random accepted words: random walks, keep those ending in an accepting state
rng = random.Random(7); tested = 0
out = {}
for q, a, p in inv["delta"]: out.setdefault(q, []).append((a, p))
for t in range(200000):
    q, w = 0, []
    for _ in range(rng.randint(1, 60)):
        opts = out.get(q, [])
        if not opts: break
        a, q = rng.choice(opts)
        if a >= b * b:  # middle letter must be last
            w.append(a); break
        w.append(a)
    if not accepts(w): continue
    dd = unfold(w, b)
    if dd[0] == 0: continue
    tested += 1
    s = step_digits(dd, b)
    assert s != s[::-1] and dd != dd[::-1], ("palindrome!", dd)
    assert accepts(fold(s, b)), ("closure broken", dd)
print(f"{tested} random accepted numbers: all non-palindromes with accepted step")
print(f"states={inv['n']} accepting={inv['accept']} transitions={len(inv['delta'])}")
