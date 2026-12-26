"""Early regime (k = 20..1000, lengths ~10..415 digits): 196 versus the 12 other small-seed threads and the
12 random 50-digit seeds; plus the overflow fraction over the whole run k = 1..1e5."""
import numpy as np
names = [l.strip() for l in open('jobs.txt') if l.strip()]
def ts(nm): return np.fromfile(f'runs/{nm}_ts.bin', dtype=np.int32).reshape(-1, 16)
def feats(T, a, b):
    W = T[a:b]; n = W[:, 0]; h = n // 2; ov = W[:, 1]; B = W[:, 2]; D = W[:, 5]
    return dict(ov_freq=ov.mean(), Bfrac=np.mean(B / h), D_mean=np.mean(np.minimum(D, 20)), D_ge5=np.mean(D >= 5),
                top_is1=np.mean(W[:, 10] == 1), N9frac=np.mean(W[:, 3] / h))
X = ts('x196'); refs_t = [n for n in names if n.startswith('t')]; refs_r = [n for n in names if n.startswith('r50_')]
for lab, refs in (('12 small-seed threads', refs_t), ('12 random 50-digit seeds', refs_r)):
    fx = feats(X, 20, 1000); FR = [feats(ts(n), 20, 1000) for n in refs]
    print(f"k=20..999 vs {lab}: " + '; '.join(f"{k} 196={fx[k]:.4f} ref={np.mean([f[k] for f in FR]):.4f}+-{np.std([f[k] for f in FR], ddof=1):.4f} z={(fx[k] - np.mean([f[k] for f in FR])) / np.std([f[k] for f in FR], ddof=1):.2f}" for k in fx))
allr = [ts(n)[1:, 1].mean() for n in names]
x = X[1:, 1].mean()
print(f"overflow fraction k=1..1e5: 196 {x:.5f}; 60 references {np.mean(allr):.5f} +- {np.std(allr, ddof=1):.5f}; z = {(x - np.mean(allr)) / np.std(allr, ddof=1):.2f}")
print(f"growth: digits per step, 196: {(X[-1, 0] - X[0, 0]) / 1e5:.5f}")
