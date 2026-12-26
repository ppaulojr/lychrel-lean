"""196 versus null trajectories on all scalar features and frequency tables (features.py).
Reference A ("small-start", length-matched at every step): 12 random 50-digit seeds + 12 seeds of other
small Lychrel-candidate threads (879, 1997, 7059, ...); all features.
Reference B: all 60 (48 random seeds of 50..2000 digits + the 12 threads); only late-window features
(window L = steps 5e4..1e5, snapshots near k = 1e5), where lengths agree within 5%.
Multiplicity: 196's largest |z| (and count of |z|>3) is compared with the same statistic for every reference
trajectory treated as a target (leave-one-out), which is valid for correlated, heavy-tailed features.
Holm is also reported over features whose reference distribution looks normal (Shapiro p > 0.01)."""
import numpy as np, os
from scipy import stats
from features import features

HERE = os.path.dirname(os.path.abspath(__file__))
names = [l.strip() for l in open(os.path.join(HERE, 'jobs.txt')) if l.strip()]
os.makedirs(os.path.join(HERE, 'results'), exist_ok=True)
FS, TS = {}, {}
for nm in names + ['x196']: FS[nm], TS[nm] = features(nm)
REF_A = [n for n in names if n.startswith('r50_') or n.startswith('t')]
REF_B = list(names)
EXTREME = ('_max', '_min', 'maxrun', 'spec_peak')


def holm(p):
    p = np.asarray(p, float); ok = np.isfinite(p); q = np.full_like(p, np.nan)
    if ok.sum() == 0: return q
    pv = p[ok]; o = np.argsort(pv); m = len(pv)
    adj = np.minimum(np.maximum.accumulate((m - np.arange(m)) * pv[o]), 1); t = np.empty(m); t[o] = adj; q[ok] = t
    return q


def zt(x, ref):
    N = ref.shape[0]; m = ref.mean(0); s = ref.std(0, ddof=1)
    with np.errstate(all='ignore'): return (x - m) / (s * np.sqrt(1 + 1 / N))


def analyse(ref_names, keyfilter, label, fo):
    keys = sorted(k for k in set.intersection(*[set(FS[n]) for n in ref_names + ['x196']]) if keyfilter(k))
    R = np.array([[FS[n][k] for k in keys] for n in ref_names], float); x = np.array([FS['x196'][k] for k in keys], float)
    good = np.all(np.isfinite(R), 0) & np.isfinite(x)
    const = good & (R.std(0) == 0)
    viol = [keys[j] for j in np.flatnonzero(const & (np.abs(x - R.mean(0)) > 1e-12))]
    use = good & ~const
    keys = [k for k, u in zip(keys, use) if u]; R = R[:, use]; x = x[use]; N = len(ref_names)
    z = zt(x, R)
    ext = np.array([any(e in k for e in EXTREME) for k in keys])
    shap = np.array([stats.shapiro(R[:, j]).pvalue for j in range(len(keys))])
    normal = (~ext) & (shap > 0.01)
    p = 2 * stats.t.sf(np.abs(z), N - 1)
    q = np.full(len(keys), np.nan); q[normal] = holm(p[normal])
    M196 = np.max(np.abs(z)); C196 = int(np.sum(np.abs(z) > 3))
    Ml, Cl, Ql = [], [], []
    for i in range(N):
        zi = zt(R[i], np.delete(R, i, 0)); zi[~np.isfinite(zi)] = 0
        Ml.append(np.max(np.abs(zi))); Cl.append(int(np.sum(np.abs(zi) > 3)))
        pi = 2 * stats.t.sf(np.abs(zi), N - 2); Ql.append(np.nanmin(holm(pi[normal])))
    Ml, Cl, Ql = np.array(Ml), np.array(Cl), np.array(Ql)
    pM = (1 + np.sum(Ml >= M196)) / (N + 1); pC = (1 + np.sum(Cl >= C196)) / (N + 1)
    print(f"\n=== {label}: reference N={N}, {len(keys)} scalar features ({int(normal.sum())} near-normal, {int(ext.sum())} extreme-value); "
          f"constant in reference: {int(const.sum())}, violated by 196: {viol if viol else 'none'}")
    print(f"196: max|z| = {M196:.2f}  (LOO reference max|z|: median {np.median(Ml):.2f}, range {Ml.min():.2f}-{Ml.max():.2f}; p = {pM:.3f})")
    print(f"196: #|z|>3 = {C196}  (LOO reference: median {np.median(Cl):.0f}, range {Cl.min()}-{Cl.max()}; p = {pC:.3f}); "
          f"expected under normality {2 * stats.norm.sf(3) * len(keys):.1f}")
    print(f"196: min Holm q over near-normal features = {np.nanmin(q):.3f}  (LOO reference: min q median {np.median(Ql):.3f}, "
          f"#refs with q<0.05: {int(np.sum(Ql < 0.05))} of {N})")
    o = np.argsort(-np.abs(z))
    print("196 top 8 features: name, 196 value, reference mean +- sd, z, rank of 196 among N+1, Holm q (near-normal only)")
    for j in o[:8]:
        rank = int(np.sum(R[:, j] < x[j])) + 1
        print(f"   {keys[j]:34s} {x[j]:11.5g} {R[:, j].mean():11.5g} +- {R[:, j].std(ddof=1):9.3g}  z={z[j]:6.2f}  rank {rank}/{N + 1}  q={q[j]:.3f}")
    for j, k in enumerate(keys):
        fo.write(f"{label}\t{k}\t{x[j]:.8g}\t{R[:, j].mean():.8g}\t{R[:, j].std(ddof=1):.4g}\t{z[j]:.3f}\t{p[j]:.3g}\t{q[j]:.3g}\t{int(ext[j])}\n")
    return dict(M=M196, pM=pM, C=C196, pC=pC)


def analyse_tables(ref_names, keyfilter, label, fo):
    keys = sorted(k for k in set.intersection(*[set(TS[n]) for n in ref_names + ['x196']]) if keyfilter(k))
    N = len(ref_names)
    def norm(v): s = v.sum(); return v / s if s > 0 else np.full_like(v, np.nan)
    allz196 = []; allzl = [[] for _ in range(N)]; rows = []; unseen = []
    Qlz = []
    for k in keys:
        T = np.array([norm(TS[n][k]) for n in ref_names]); xt = norm(TS['x196'][k])
        if not (np.all(np.isfinite(T)) and np.all(np.isfinite(xt))): continue
        zero = T.max(0) == 0
        if np.any(zero & (xt > 0)): unseen.append((k, np.flatnonzero(zero & (xt > 0)).tolist()))
        sd = T.std(0, ddof=1); ok = sd > 0
        if ok.sum() == 0: continue
        z = zt(xt[ok], T[:, ok]); allz196.extend(z.tolist()); Q = float(np.sum(z ** 2))
        Ql = []
        for i in range(N):
            ref = np.delete(T[:, ok], i, 0); zi = zt(T[i, ok], ref); zi[~np.isfinite(zi)] = 0
            allzl[i].extend(zi.tolist()); Ql.append(np.sum(zi ** 2))
        Ql = np.log(np.array(Ql)); lz = (np.log(Q) - Ql.mean()) / (Ql.std(ddof=1) * np.sqrt(1 + 1 / N))
        rows.append((k, int(ok.sum()), Q, float(np.exp(np.median(Ql))), lz)); Qlz.append(Ql)
    lzs = np.array([r[4] for r in rows])
    # LOO for the table-omnibus maximum
    Mt196 = np.max(np.abs(lzs))
    Mtl = []
    for i in range(N):
        vals = []
        for Ql in Qlz:
            rest = np.delete(Ql, i); vals.append(abs((Ql[i] - rest.mean()) / (rest.std(ddof=1) * np.sqrt(1 + 1 / (N - 1)))))
        Mtl.append(max(vals))
    Mtl = np.array(Mtl)
    az = np.abs(np.array(allz196)); Mc196 = az.max(); Mcl = np.array([np.max(np.abs(np.array(v))) for v in allzl])
    print(f"--- {label} tables: {len(rows)} tables, {len(az)} cells")
    print(f"table omnibus (z of log Q): 196 max|z| = {Mt196:.2f}; LOO reference median {np.median(Mtl):.2f}, range {Mtl.min():.2f}-{Mtl.max():.2f}; "
          f"p = {(1 + np.sum(Mtl >= Mt196)) / (N + 1):.3f}")
    print(f"single cells: 196 max|z| = {Mc196:.2f}; LOO reference median {np.median(Mcl):.2f}, range {Mcl.min():.2f}-{Mcl.max():.2f}; "
          f"p = {(1 + np.sum(Mcl >= Mc196)) / (N + 1):.3f}")
    o = np.argsort(-np.abs(lzs))
    print("   most deviant tables:", ', '.join(f"{rows[j][0]} (z={rows[j][4]:.2f})" for j in o[:5]))
    print("   cells never seen in any reference trajectory but visited by 196:", unseen if unseen else 'none')
    for r in rows: fo.write(f"{label}\t" + '\t'.join(map(str, r)) + '\n')
    return dict(Mt=Mt196, Mc=Mc196)


with open(os.path.join(HERE, 'results', 'scalars.tsv'), 'w') as fo, open(os.path.join(HERE, 'results', 'tables.tsv'), 'w') as ft:
    fo.write('analysis\tfeature\tx196\tref_mean\tref_sd\tz\tp\tholm_q\textreme\n')
    ft.write('analysis\ttable\tcells\tQ196\tQref_median\tz_logQ\n')
    late = lambda k: k.startswith('L:') or k.startswith('S100000:')
    ra = analyse(REF_A, lambda k: True, 'A: small-start reference, all features', fo)
    analyse_tables(REF_A, lambda k: True, 'A', ft)
    rb = analyse(REF_B, late, 'B: all 60 trajectories, late-window features', fo)
    analyse_tables(REF_B, late, 'B', ft)

# size effects among the 48 random seeds, and small-start vs large-seed groups
keys = sorted(set.intersection(*[set(FS[n]) for n in names]))
X = np.array([[FS[n][k] for k in keys] for n in names], float)
grp = np.array([n.split('_')[0] if n.startswith('r') else 't' for n in names])
pk = []
for j in range(len(keys)):
    col = X[:, j]
    if not np.all(np.isfinite(col)) or col[grp != 't'].std() == 0: pk.append(np.nan); continue
    pk.append(stats.kruskal(*[col[grp == g] for g in ('r50', 'r200', 'r500', 'r2000')]).pvalue)
pk = np.array(pk); qk = holm(pk)
sig = [keys[j] for j in np.flatnonzero(qk < 0.05)]
print(f"\nseed-size effects among the 48 random seeds (Kruskal-Wallis, Holm q<0.05): {len(sig)} features; "
      f"late-window ones: {[k for k in sig if k.startswith('L:') or k.startswith('S100000')]}")
pt = []
for j in range(len(keys)):
    a, b = X[grp == 't', j], X[grp == 'r50', j]
    pt.append(stats.mannwhitneyu(a, b).pvalue if np.all(np.isfinite(a)) and np.all(np.isfinite(b)) and np.r_[a, b].std() > 0 else np.nan)
qt = holm(np.array(pt))
print(f"12 small-seed threads vs 12 random 50-digit seeds (Mann-Whitney, Holm q<0.05): {[keys[j] for j in np.flatnonzero(qt < 0.05)] or 'none'}; "
      f"#p<0.01: {int(np.nansum(np.array(pt) < 0.01))} of {int(np.isfinite(pt).sum())}")
