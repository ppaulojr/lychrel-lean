"""Null model 2: random digit strings w (n = 41489) and their first iterates F^j(w), j = 1..12.
F(w) is a random string constrained by L2 (if no overflow).  Shows which structure appears after one step
and which builds up over several steps, for comparison with long trajectories (196 at k = 1e5)."""
import numpy as np, subprocess, os
from features import snap_features
HERE = os.path.dirname(os.path.abspath(__file__))
os.makedirs(os.path.join(HERE, 'tmp'), exist_ok=True)
keys = ['L2frac', 'Hlev', 'He', 'e_corr_lag1', 'e_corr_lag2', 'e_pp_lag2_ratio', 'e_sum_range', 'H1', 'bz_inter_ratio']
def bulk(digs):
    s = digs.strip(); n = len(s); a = np.frombuffer(s[::-1].encode(), dtype=np.uint8).astype(int) - 48
    h = n // 2; ps = a[:h] + a[::-1][:h]
    return dict(s_ge10=np.mean(ps >= 10), s_eq9=np.mean(ps == 9), even=np.mean(a % 2 == 0))
rows = {}
for r in range(6):
    rng = np.random.default_rng(777 + r); d = rng.integers(0, 10, 41489); d[0] = rng.integers(1, 10)
    p = os.path.join(HERE, 'tmp', f'l2n{r}'); open(p + '.txt', 'w').write(''.join(map(str, d)) + '\n')
    subprocess.run([os.path.join(HERE, 'ext'), p + '.txt', '12', p], check=True)
    ov = [0] + [int(x) for x in open(p + '_ov.txt').read().split()]   # ov[j] = overflow of step j-1 -> j
    for j in range(13):
        digs = open(f'{p}_j{j}.txt').read()
        g = 'r' if j == 0 else ('g0' if ov[j] else ('g1' if (j == 1 or ov[j - 1]) else 'g2'))
        tag = 'g0' if g == 'g0' else 'g2'
        f = snap_features(digs, tag); f = {k.split('_', 1)[1]: v for k, v in f.items()}; f.update(bulk(digs))
        rows.setdefault((j, g), []).append(f)
        os.remove(f'{p}_j{j}.txt')
    os.remove(p + '_ov.txt'); os.remove(p + '.txt')
allk = keys + ['s_ge10', 's_eq9', 'even']
print('j  grp  N  ' + ' '.join(f'{k:>14s}' for k in allk))
for (j, g) in sorted(rows):
    R = rows[(j, g)]
    print(f'{j:2d} {g:>3s} {len(R):2d}  ' + ' '.join(f'{np.mean([x[k] for x in R]):14.4f}' for k in allk))
# 196 at k = 1e5 (group 2) for reference
from features import features
F, _ = features('x196')
print('x196 S100000 p100 (L2):', {k: round(F['S100000:p100_' + k], 4) for k in keys if 'S100000:p100_' + k in F})
print('x196 S100000 p101 (after overflow):', {k: round(F['S100000:p101_' + k], 4) for k in keys if 'S100000:p101_' + k in F})
