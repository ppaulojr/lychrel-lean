"""Fit the per-level palindrome rate from mc output: hazard(m) = hits/trials ~ A * rho^(floor(m/2)).
usage: python3 hazard_fit.py mc_file [mmin]"""
import sys, math
import numpy as np
from scipy.optimize import minimize

fn = sys.argv[1]; mmin = int(sys.argv[2]) if len(sys.argv) > 2 else 10
rows = [l.split() for l in open(fn) if l.startswith("H ")]
data = {}
for _, ty, m, tr, h, ho in rows:
    data[(int(ty), int(m))] = (int(tr), int(h), int(ho))
print(open(fn).readline().strip())
for ty in (1, 2):
    for par in (0, 1):
        ms = sorted(m for (t, m) in data if t == ty and m % 2 == par and m >= mmin and data[(t, m)][0] > 1000)
        if len(ms) < 3:
            continue
        T = np.array([data[(ty, m)][0] for m in ms], float)
        Hh = np.array([data[(ty, m)][1] for m in ms], float)
        L = np.array([m // 2 for m in ms], float)
        # Poisson MLE for hits ~ T * exp(a + b L)
        def nll(p):
            lam = T * np.exp(p[0] + p[1] * L)
            return float(np.sum(lam - Hh * (p[0] + p[1] * L)))
        r = minimize(nll, [0.0, math.log(0.55)], method="Nelder-Mead", options={"xatol": 1e-8, "fatol": 1e-8, "maxiter": 4000})
        a, b = r.x
        # crude standard error of b from the observed information
        lam = T * np.exp(a + b * L)
        I = np.array([[lam.sum(), (lam * L).sum()], [(lam * L).sum(), (lam * L * L).sum()]])
        se = math.sqrt(np.linalg.inv(I)[1, 1])
        print(f"type {ty} ({'after no-overflow' if ty == 1 else 'after overflow'}), m {'even' if par == 0 else 'odd'}, "
              f"m in [{ms[0]},{ms[-1]}]: rho = {math.exp(b):.4f} +- {math.exp(b) * se:.4f}, prefactor A = {math.exp(a):.3f}, "
              f"hits = {int(Hh.sum())}")
        for m in ms[:: max(1, len(ms) // 8)]:
            tr, h, ho = data[(ty, m)]
            print(f"    m={m:3d} trials={tr:9d} hits={h:6d} (ovf {ho}) hazard={h / tr:.3e}  0.55^(m/2)={0.55 ** (m // 2):.3e}")
