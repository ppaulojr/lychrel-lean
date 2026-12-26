"""How fast does P(L consecutive levels all carry-free, i.e. s_i <= 9) decay with L, for iterates that
came from an overflow step (g0) versus from non-overflow steps (g2)?  Uses iterates near k = 1e5 of
several trajectories (196 and random seeds), bulk levels only.  Also the i.i.d.-digit reference 0.55^L."""
import numpy as np, subprocess, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
names = sys.argv[1:]
Ls = np.arange(1, 41)
acc = {'g0': np.zeros(len(Ls)), 'g2': np.zeros(len(Ls)), 'g1': np.zeros(len(Ls))}; tot = {'g0': 0, 'g2': 0, 'g1': 0}
for nm in names:
    pre = os.path.join(HERE, 'tmp', f'cf_{nm}')
    subprocess.run([os.path.join(HERE, 'ext'), os.path.join(HERE, 'runs', f'{nm}_k100000.txt'), '40', pre], check=True)
    ts = np.fromfile(os.path.join(HERE, 'runs', f'{nm}_ts.bin'), dtype=np.int32).reshape(-1, 16)
    ov = [int(ts[99999, 1]), int(ts[100000, 1])] + [int(x) for x in open(pre + '_ov.txt').read().split()]
    for j in range(41):
        g = 'g0' if ov[j + 1] else ('g1' if ov[j] else 'g2')
        s = open(f'{pre}_j{j}.txt').read().strip(); os.remove(f'{pre}_j{j}.txt')
        a = np.frombuffer(s[::-1].encode(), dtype=np.uint8).astype(np.int16) - 48
        n = len(a); h = n // 2
        ok = (a[:h] + a[::-1][:h] <= 9)[100:h - 100].astype(np.int32)   # bulk levels
        cs = np.r_[0, np.cumsum(ok)]
        for li, L in enumerate(Ls):
            win = cs[L:] - cs[:-L]
            acc[g][li] += np.sum(win == L); 
        tot[g] += len(ok)
    os.remove(pre + '_ov.txt')
print('L   P_g0(all L free)   P_g1   P_g2   0.55^L    ratio-per-level g0 / g2 (P_L/P_{L-1})')
P = {g: acc[g] / max(tot[g], 1) for g in acc}
for li, L in enumerate(Ls):
    if L in (1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25, 30, 35, 40):
        r0 = P['g0'][li] / P['g0'][li - 1] if li else P['g0'][0]
        r2 = P['g2'][li] / P['g2'][li - 1] if li and P['g2'][li - 1] > 0 else P['g2'][0]
        print(f'{L:3d}  {P["g0"][li]:.3e}  {P["g1"][li]:.3e}  {P["g2"][li]:.3e}  {0.55 ** L:.3e}   {r0:.3f}  {r2:.3f}')
for g in ('g0', 'g1', 'g2'):
    sel = (Ls >= 8) & (Ls <= 25) & (P[g] > 0)
    if sel.sum() > 3:
        slope = np.polyfit(Ls[sel], np.log(P[g][sel]), 1)[0]
        print(f'{g}: fitted decay per level (L=8..25) = {np.exp(slope):.4f}; levels sampled {tot[g]}')
# transfer-matrix predictions: g0: s_i = z_i + z_{i-1} + d, g2: s_i = 2 z_i + d (d in -1,0,1 w.p. 1/4,1/2,1/4), digits iid
d = {-1: .25, 0: .5, 1: .25}
K = np.zeros((10, 10))
for x in range(10):
    for y in range(10):
        K[x, y] = 0.1 * sum(p for dd, p in d.items() if (x + (y + dd) % 10) <= 9)
print('transfer-matrix eigenvalue, adjacent-sum model (g0, iid digits, iid d):', round(max(abs(np.linalg.eigvals(K))), 4))
