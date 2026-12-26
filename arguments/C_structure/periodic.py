"""Quasi-periodic stretches of the overflow sequence o_k: for each period p = 2..12, the longest stretch of
consecutive k (k in [1000, 1e5]) with o_k = o_{k-p} (minimal period p), and the fraction of steps that lie in
stretches of length >= 3p (i.e. at least 3 full repetitions).  196 versus the 60 reference trajectories."""
import numpy as np
names = [l.strip() for l in open('jobs.txt') if l.strip()]
def ov(nm): return np.fromfile(f'runs/{nm}_ts.bin', dtype=np.int32).reshape(-1, 16)[1000:, 1].astype(np.int8)
def longest_run(b):
    if not b.any(): return 0, np.zeros_like(b)
    d = np.diff(np.r_[0, b.astype(np.int8), 0]); st = np.flatnonzero(d == 1); en = np.flatnonzero(d == -1)
    return int((en - st).max()), (st, en)
res = {}
for nm in ['x196'] + names:
    o = ov(nm); row = []
    for p in range(2, 13):
        m = (o[p:] == o[:-p])
        L, se = longest_run(m)
        frac = 0.0
        if L:
            st, en = se; ln = en - st; frac = ln[ln >= 3 * p].sum() / len(m)
        row += [L + p, frac]      # stretch length in steps = run of matches + one period
    res[nm] = np.array(row, float)
R = np.array([res[n] for n in names]); x = res['x196']
print(' p  longest(196)  ref mean+-sd  [ref max]   z      | frac in >=3 reps: 196   ref mean+-sd   z')
for i, p in enumerate(range(2, 13)):
    a, b = 2 * i, 2 * i + 1
    za = (x[a] - R[:, a].mean()) / R[:, a].std(ddof=1); zb = (x[b] - R[:, b].mean()) / R[:, b].std(ddof=1)
    print(f'{p:2d}  {x[a]:6.0f}  {R[:, a].mean():8.1f} +- {R[:, a].std(ddof=1):5.1f} [{R[:, a].max():4.0f}]  {za:6.2f}  |  {x[b]:.4f}  {R[:, b].mean():.4f} +- {R[:, b].std(ddof=1):.4f}  {zb:6.2f}')
# the stretch after k = 1e5 seen in 196 ('0001' repeated): how common is >= 20 steps of period 4 in references?
