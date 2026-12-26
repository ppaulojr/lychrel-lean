"""Heuristic palindrome model, calibrated on Monte Carlo data (mc_n16.txt, mc_n30.txt).
P(F(y) palindrome) ~ A[type, parity] * rho[type]^floor(m/2) for an iterate y of length m,
type 1 = y came from a step without overflow, type 2 = y came from an overflow step.
rho fixed from the bulk run ratios measured in levels_rand200.txt / levels_196.txt; A fitted (Poisson MLE).
Then: expected number of palindromes along 196's actual trajectory (lengths/types from common/x196_len.txt),
and E(n) = expected number of palindromes after step 0 for a random n-digit start (with m_k = n + 0.415 k)."""
import math
import numpy as np

RHO = {1: 0.560, 2: 0.641}
def load(fn):
    d = {}
    for l in open(fn):
        if l.startswith("H "):
            _, ty, m, tr, h, ho = l.split()
            key = (int(ty), int(m))
            a = d.get(key, (0, 0)); d[key] = (a[0] + int(tr), a[1] + int(h))
    return d
d = {}
for fn in ("mc_n16.txt", "mc_n30.txt"):
    for k, v in load(fn).items():
        a = d.get(k, (0, 0)); d[k] = (a[0] + v[0], a[1] + v[1])
A = {}
for ty in (1, 2):
    for par in (0, 1):
        ms = [m for (t, m) in d if t == ty and m % 2 == par and m >= 20]
        T = sum(d[(ty, m)][0] * RHO[ty] ** (m // 2) for m in ms)
        H = sum(d[(ty, m)][1] for m in ms)
        A[(ty, par)] = H / T
        # goodness: compare observed and expected by m-range
        print(f"type {ty} parity {par}: A = {A[(ty, par)]:.3f} (hits {H})")
        for lo in range(20, 70, 10):
            sel = [m for m in ms if lo <= m < lo + 10]
            o = sum(d[(ty, m)][1] for m in sel); e = sum(d[(ty, m)][0] * A[(ty, par)] * RHO[ty] ** (m // 2) for m in sel)
            if e > 0.5 or o > 0:
                print(f"    m in [{lo},{lo + 9}]: observed {o}, model {e:.1f}")

def p_pal(ty, m):
    return min(1.0, A[(ty, m % 2)] * RHO[ty] ** (m // 2))

# 196's trajectory: line "k length overflow palindrome"; iterate k has type 2 if overflow==1 else 1 (k>=1)
L = np.loadtxt("/home/claude/ideas/common/x196_len.txt", dtype=np.int64)
ks, ms, ov = L[:, 0], L[:, 1], L[:, 2]
cum = 0.0; tail_marks = {}
probs = []
for k, m, o in zip(ks, ms, ov):
    if k == 0:
        continue                                   # the start 196 itself (type 0): F(196) = 887 not a palindrome anyway
    p = p_pal(2 if o else 1, int(m)); probs.append((k, p))
probs_arr = np.array([p for _, p in probs])
tot = probs_arr.sum()
print(f"\n196: model expected number of palindromes F^(k+1), k = 1..{ks[-1] - 1}: {tot:.3f}")
for k0 in (1, 5, 10, 20, 50, 100, 200, 500, 1000):
    print(f"   from step k >= {k0:5d}: {probs_arr[k0 - 1:].sum():.3e}")
# tail beyond the data, using log-sum
def tail_log10(m0, ovf_rate=0.41487):
    # sum over future steps j>=0 of [ (1-q) A1 rho1^(m/2) + q A2 rho2^(m/2) ], m = m0 + q j; dominated by type 2
    q = ovf_rate; out = []
    for ty, w in ((1, 1 - q), (2, q)):
        r = RHO[ty] ** (q / 2)
        lg = math.log10(w * A[(ty, 0)]) + (m0 / 2) * math.log10(RHO[ty]) - math.log10(1 - r)
        out.append(lg)
    mx = max(out); return mx + math.log10(sum(10 ** (o - mx) for o in out))
print(f"   beyond k = 1e5 (length {ms[-1]}): log10(expected) = {tail_log10(int(ms[-1])):.1f}")
print(f"   beyond a length of 1e9 digits: log10(expected) = {tail_log10(10**9):.4g}")

# E(n) for random starts: first step uses the exact rate for uniform x (type 0) ~ 0.5*0.55^(n/2-1) (+odd factor)
print("\nE(n): model expected number of palindromes at steps k >= 1 for a random n-digit start; MC fraction for comparison")
for n in (4, 6, 8, 10, 12, 16, 20, 30, 40, 60, 100):
    p0 = 0.5 * 0.55 ** (n // 2 - 1) * (0.5 if n % 2 else 1.0)   # exact no-overflow first-step rate (overflow part negligible)
    E = p0
    for k in range(1, 4000):
        m = n + 0.41487 * k
        mm = int(round(m))
        E += 0.58513 * p_pal(1, mm) + 0.41487 * p_pal(2, mm)
    print(f"   n={n:3d}: E = {E:.4g}   1-exp(-E) = {1 - math.exp(-E):.4g}")
