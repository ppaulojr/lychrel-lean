"""Part 1 analysis of the 196 trajectory residues (data from src/traj.c, files out/x196_*)."""
import json, struct, math, sys
sys.set_int_max_str_digits(0)
import numpy as np

D = "/home/claude/ideas/D_invariants/out/"
st = np.loadtxt(D + "x196_stats.txt", dtype=np.int64)
k, n, ovf, pal, units, top, od, idp, ncf = st.T
K = len(k) - 1
QA = [int(x) for x in open(D + "mods_all.txt")]
raw = np.frombuffer(open(D + "x196_all.bin", "rb").read(), dtype=np.uint64).reshape(K + 1, len(QA), 2)
X = [[int(v) for v in raw[:, j, 0]] for j in range(len(QA))]
R = [[int(v) for v in raw[:, j, 1]] for j in range(len(QA))]

# sanity: x_100000 mod G1 from the shared digit file
dig = open("/home/claude/ideas/common/x196_k100000.txt").read().strip()
print("x_100000 mod G1 matches digit file:", int(dig) % QA[0] == X[0][K])

def res(arrs_mod_Q, Q, q):
    assert Q % q == 0
    return [v % q for v in arrs_mod_Q]

def where(q):
    for j, Q in enumerate(QA):
        if Q % q == 0:
            return j
    return None

x11 = res(X[0], QA[0], 11); x9 = res(X[0], QA[0], 9); x81 = res(X[0], QA[0], 81)
print("x_k mod 11 == 0 for all 3<=k<=K:", all(v == 0 for v in x11[3:]), " first values:", x11[:5])
print("x_k mod 9 == 7*2^k mod 9 for all k:", all(x9[i] == 7 * pow(2, i, 9) % 9 for i in range(K + 1)))
# mod 81: is it a function of k? (F(x) = 2x mod 9 only)
print("distinct x_k mod 81 values (k>=1000):", len(set(x81[1000:])))
z = units == 0
print("units digit 0: %d of %d steps (%.4f); two consecutive: %d" % (z.sum(), K + 1, z.mean(), (z[1:] & z[:-1]).sum()))

def factor(m):
    f = {}; p = 2
    while p * p <= m:
        while m % p == 0:
            f[p] = f.get(p, 0) + 1; m //= p
        p += 1
    if m > 1:
        f[m] = f.get(m, 0) + 1
    return f

def xmod(m, arr):
    """x_k mod m for all k, m | lcm(1..100)-ish, by CRT from the all-k moduli"""
    out = np.zeros(K + 1, dtype=object)
    mods, vals = [], []
    for p, e in factor(m).items():
        q = p ** e; j = where(q)
        assert j is not None, m
        mods.append(q); vals.append([v % q for v in arr[j]])
    # CRT
    res_ = [0] * (K + 1); M = 1
    for q, vs in zip(mods, vals):
        inv = pow(M, -1, q) if M > 1 else 0
        res_ = [(r + M * ((v - r) * inv % q)) if M > 1 else v for r, v in zip(res_, vs)]
        M *= q
    return res_

def predR(nn, m, r):
    if m % 10 == 0 and r % 10 == 0:
        return False
    if m % 11 == 0 and nn % 2 == 0 and r % 11 != 0:
        return False
    return True

# plain congruences, all m <= 100, k >= 100 (n_k >= 42 > 33, so Theorem 1 applies)
viol = {}
for m in range(2, 101):
    xm = xmod(m, X)
    bad = [i for i in range(100, K + 1) if not predR(int(n[i]), m, xm[i])]
    viol[m] = len(bad)
    if m % 10 == 0:
        assert set(bad) == set(i for i in range(100, K + 1) if units[i] == 0)
    else:
        assert not bad, m
print("plain congruences m<=100: steps with x_k in a palindrome-free class = steps with units digit 0 (only for 10|m): OK")

# equidistribution of x_k mod m (for m coprime to 990), and by length parity
chi = {}
for m in [7, 13, 17, 19, 23, 37, 41, 73, 101, 137, 271, 9091, 9901, 4649]:
    j = where(m); xm = [v % m for v in X[j]][1000:]
    cnt = np.bincount(xm, minlength=m); e = len(xm) / m
    chi[m] = (float(((cnt - e) ** 2 / e).sum()), m - 1)
print("chi^2 (value, dof) of x_k mod m, k>=1000:", {m: (round(c, 1), d) for m, (c, d) in chi.items()})

# pair congruences (x mod m, rev x mod m): hits on palindrome-compatible diagonal classes, m <= 100, all k >= 100
pairhits = {}
for m in range(2, 101):
    xm = xmod(m, X); rm = xmod(m, R)
    h = sum(1 for i in range(100, K + 1) if xm[i] == rm[i] and predR(int(n[i]), m, xm[i]))
    pairhits[m] = h
print("pair-congruence hits (k in [100,1e5]) min over m<=100:", min(pairhits.values()),
      " m with fewest:", sorted(pairhits, key=pairhits.get)[:5], [pairhits[m] for m in sorted(pairhits, key=pairhits.get)[:5]])
print("examples m: hits/expected(~(K-100)*gcd(m,99)/m):", {m: (pairhits[m], round((K - 100) * math.gcd(m, 99) / m)) for m in [2, 4, 5, 7, 10, 13, 20, 50, 97, 100]})
json.dump(dict(pairhits=pairhits, chi=chi), open(D + "part1_summary.json", "w"))

# window: all m <= 3000, k in [90000, 100000]
QW = [int(x) for x in open(D + "mods_win.txt")]
fac = json.load(open(D + "mods_win_factors.json"))
W = np.frombuffer(open(D + "x196_win.bin", "rb").read(), dtype=np.uint64).reshape(-1, len(QW), 2)
kw0 = 90000; NW = W.shape[0]
WX = [[int(v) for v in W[:, j, 0]] for j in range(len(QW))]
WR = [[int(v) for v in W[:, j, 1]] for j in range(len(QW))]
loc = {}
for j, fl in enumerate(fac):
    for q in fl:
        loc[q] = j
eq_cache = {}
def eq_pp(p, e):
    key = (p, e)
    if key not in eq_cache:
        # find maximal prime power of p that was packed
        qm = p
        while qm * p <= 3000:
            qm *= p
        j = loc[qm]; q = p ** e
        eq_cache[key] = np.array([(WX[j][i] - WR[j][i]) % q == 0 for i in range(NW)])
    return eq_cache[key]
u_w = units[kw0:kw0 + NW]
zero_m = []
minhit = (10 ** 9, None)
for m in range(2, 3001):
    f = factor(m)
    ok = np.ones(NW, dtype=bool)
    for p, e in f.items():
        ok &= eq_pp(p, e)
    if m % 10 == 0:
        ok &= (u_w != 0)
    hcount = int(ok.sum())
    if hcount == 0:
        zero_m.append(m)
    if hcount < minhit[0]:
        minhit = (hcount, m)
print("window k in [%d,%d]: m<=3000 with no palindrome-compatible pair class hit: %s; min hits %s" % (kw0, kw0 + NW - 1, zero_m[:40], minhit))
