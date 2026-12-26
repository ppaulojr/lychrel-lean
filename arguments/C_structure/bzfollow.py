"""Follow-up on 196's 2nd-largest deviation (bz2 ratio of the level-interleaved digits, one p100 snapshot):
average the same statistic over all p100 iterates among the 150 steps after k = 1e5, for 196 and 20 references."""
import numpy as np, subprocess, os, bz2
from features import snap_features
HERE = os.path.dirname(os.path.abspath(__file__))
names = [l.strip() for l in open('jobs.txt') if l.strip()]
refs = [n for n in names if n.startswith('r50_') or n.startswith('t')][:12] + [n for n in names if n.startswith('r2000_')][:8]
def stats_for(nm):
    pre = os.path.join(HERE, 'tmp', f'bzf_{nm}')
    subprocess.run([os.path.join(HERE, 'ext'), os.path.join(HERE, 'runs', f'{nm}_k100000.txt'), '150', pre], check=True)
    ts = np.fromfile(os.path.join(HERE, 'runs', f'{nm}_ts.bin'), dtype=np.int32).reshape(-1, 16)
    ovs = [int(ts[99998, 1]), int(ts[99999, 1]), int(ts[100000, 1])] + [int(x) for x in open(pre + '_ov.txt').read().split()]
    vals = {'bz_inter_ratio': [], 'xz_inter_ratio': [], 'He': [], 'H1': []}
    for j in range(151):
        if f'{ovs[j]}{ovs[j + 1]}{ovs[j + 2]}' == '100':
            f = snap_features(open(f'{pre}_j{j}.txt').read(), 'p100')
            for k in vals: vals[k].append(f['p100_' + k])
        os.remove(f'{pre}_j{j}.txt')
    os.remove(pre + '_ov.txt')
    return {k: (np.mean(v), len(v)) for k, v in vals.items()}
res = {nm: stats_for(nm) for nm in ['x196'] + refs}
for k in ('bz_inter_ratio', 'xz_inter_ratio', 'He', 'H1'):
    R = np.array([res[n][k][0] for n in refs]); x = res['x196'][k][0]
    print(f"{k:16s} 196 mean over {res['x196'][k][1]} p100 iterates = {x:.5f}; refs {R.mean():.5f} +- {R.std(ddof=1):.5f} (N={len(R)}); z = {(x - R.mean()) / R.std(ddof=1):.2f}")
