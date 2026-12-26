"""Targeted follow-up of 196's largest deviation: the outer carry-free depth D (number of outermost levels with
pair sum <= 9 before the first carry-generating level).  196 has D = 30 once (k = 9776) in window E.
Tail rates of D from the pooled reference trajectories, and the chance of >= 1 such event in 9000 steps."""
import numpy as np
names = [l.strip() for l in open('jobs.txt') if l.strip()]
def ts(nm): return np.fromfile(f'runs/{nm}_ts.bin', dtype=np.int32).reshape(-1, 16)
X = ts('x196')
pool = {'E': [], 'L': []}
for nm in names:
    T = ts(nm); pool['E'].append(T[1000:10000, 5]); pool['L'].append(T[50000:100001, 5])
for w, (a, b) in (('E', (1000, 10000)), ('L', (50000, 100001))):
    P = np.concatenate(pool[w]); x = X[a:b, 5]
    print(f"window {w}: pooled reference steps {len(P)}; 196 steps {len(x)}")
    print("   d    P_ref(D>=d)    P_196(D>=d)   ratio")
    for d in (1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 18, 20, 22, 25, 28, 30):
        pr = np.mean(P >= d); px = np.mean(x >= d)
        print(f"  {d:3d}  {pr:.3e} ({int(np.sum(P >= d)):7d})  {px:.3e} ({int(np.sum(x >= d)):5d})  {px / pr if pr > 0 else float('nan'):.2f}")
# rate of events D >= 30 using all reference steps k >= 1000 (D is an end property; check length-independence above)
allP = np.concatenate(pool['E'] + pool['L'])
for thr in (26, 28, 30):
    r = np.mean(allP >= thr); p1 = 1 - (1 - r) ** 9000
    print(f"pooled per-step rate of D >= {thr}: {r:.2e} ({int(np.sum(allP >= thr))} of {len(allP)} steps); P(>=1 in 9000 steps) = {p1:.4f}")
# geometric tail fit for P(D >= d), d = 4..20
P = allP; ds = np.arange(4, 21); pr = np.array([np.mean(P >= d) for d in ds])
sl = np.polyfit(ds, np.log(pr), 1)[0]; print(f"tail ratio P(D>=d+1)/P(D>=d) (fit d=4..20, reference): {np.exp(sl):.4f}")
