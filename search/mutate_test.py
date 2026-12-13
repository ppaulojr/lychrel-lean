"""Mutation test for the automaton checker: corrupted invariants must be rejected."""
import random
from family import parse_sol, parse_sol2
from family_invariant import phase_shape, build_nfa, determinize, check
from gen_lean import plan
rng = random.Random(3)
lines = [l for l in open("families.txt") if l.startswith("SOL")] + [l for l in open("families_m3.txt") if l.startswith("SOL")]
caught = total = 0
for l in lines:
    f = parse_sol2(l) if l.startswith("SOL2") else parse_sol(l)
    b, K = f["b"], f["K"]
    N, _ = plan(f)
    shapes = [phase_shape(f, j, N) for j in range(K)]
    muts = []
    # (a) drop one phase
    j = rng.randrange(K); muts.append(("drop phase %d" % j, shapes[:j] + shapes[j + 1:]))
    # (b) change one letter of one phase's prefix to another letter
    j = rng.randrange(K); pre, ell, c, dl, suf = shapes[j]
    i = rng.randrange(1, len(pre)) if len(pre) > 1 else 0
    pre2 = pre[:]; pre2[i] = (pre2[i] + 1) % (b * b)
    muts.append(("letter %d of phase %d" % (i, j), shapes[:j] + [(pre2, ell, c, dl, suf)] + shapes[j + 1:]))
    # (c) wrong block growth
    j = rng.randrange(K); pre, ell, c, dl, suf = shapes[j]
    muts.append(("growth of phase %d" % j, shapes[:j] + [(pre, ell, c, dl + 1, suf)] + shapes[j + 1:]))
    for name, sh in muts:
        total += 1
        st, tr, ac = build_nfa(sh)
        d, a, n = determinize(st, tr, ac)
        res = check(d, a, b)
        if not res.startswith("OK"):
            caught += 1
        else:
            print(f"  NOT caught: base {b} {name}")
print(f"mutations caught: {caught}/{total}")
