"""Per-trajectory summary features for the 196-vs-null comparison.
features(name) -> (scalars: dict name->float, tables: dict name->1D array of frequencies)
Inputs: runs/<name>_ts.bin, runs/<name>_acc.bin, runs/<name>_k{1000,10000,100000}.txt (from tstat).
Windows: E = steps [1000, 10000), L = steps [50000, 100000]."""
import numpy as np, lzma, bz2, os, subprocess
from acc_layout import load_acc

WIN = {'E': (1000, 10000), 'L': (50000, 100001)}
HERE = os.path.dirname(os.path.abspath(__file__))


def ent(p):
    p = p[p > 0]; p = p / p.sum(); return float(-(p * np.log2(p)).sum())


def cond_ent(joint):
    """H(Y|X) for a joint count table indexed [x, y] (plug-in)."""
    j = joint.astype(float); tot = j.sum()
    if tot == 0: return np.nan
    hxy = ent(j.ravel()); hx = ent(j.sum(axis=1)); return hxy - hx


def mutual_info(joint):
    j = joint.astype(float)
    return ent(j.sum(axis=0)) + ent(j.sum(axis=1)) - ent(j.ravel())


def acf(x, lags):
    xc = x - x.mean(); v = (xc * xc).mean()
    return [float((xc[:-l] * xc[l:]).mean() / v) for l in lags]


def runs01(o):
    """run lengths of 0s and 1s in a 0/1 array."""
    d = np.flatnonzero(np.diff(o)) + 1
    starts = np.r_[0, d]; ends = np.r_[d, len(o)]
    lens = ends - starts; vals = o[starts]
    return lens[vals == 0], lens[vals == 1]


def block_cond_entropy(o, L):
    """h_L = H(o_t | o_{t-L..t-1}) plug-in."""
    if L == 0: return ent(np.bincount(o, minlength=2).astype(float))
    w = np.zeros(len(o) - L, dtype=np.int64)
    for i in range(L): w = 2 * w + o[i:len(o) - L + i]
    nxt = o[L:]
    joint = np.bincount(2 * w + nxt, minlength=2 ** (L + 1)).reshape(-1, 2)
    return cond_ent(joint)


def ts_features(ts, wname):
    a, b = WIN[wname]
    T = ts[a:b]; Tp = ts[a - 1:b - 1]
    n = T[:, 0].astype(float); ov = T[:, 1].astype(np.int64); ovp = Tp[:, 1]
    g = np.where(ov == 1, 0, np.where(ovp == 1, 1, 2))
    B, N9, mid, D, R = T[:, 2], T[:, 3], T[:, 4], T[:, 5], T[:, 6]
    Peq, Pp1, Pm1, C = T[:, 7], T[:, 8], T[:, 9], T[:, 14]
    h = np.floor(n / 2)
    f, tab = {}, {}
    o = ov
    f['ov_freq'] = o.mean()
    for l, v in zip(range(1, 11), acf(o.astype(float), range(1, 11))): f[f'ov_acf{l}'] = v
    f['ov_acf11_100_ss'] = float(len(o) * np.sum(np.square(acf(o.astype(float), range(11, 101)))))
    # P(o_t=1 | previous 3)
    w3 = 4 * o[:-3] + 2 * o[1:-2] + o[2:-1]; nx = o[3:]
    for pat in range(8):
        sel = w3 == pat
        f[f'ov_p1_given_{pat:03b}'] = nx[sel].mean() if sel.any() else np.nan
    r0, r1 = runs01(o)
    for L in (1, 2, 3, 4): f[f'ov_run0_eq{L}'] = np.mean(r0 == L)
    f['ov_run0_ge5'] = np.mean(r0 >= 5); f['ov_run0_max'] = r0.max()
    for L in (1, 2, 3): f[f'ov_run1_eq{L}'] = np.mean(r1 == L)
    f['ov_run1_ge4'] = np.mean(r1 >= 4); f['ov_run1_max'] = r1.max()
    for L in range(0, 13): f[f'ov_h{L}'] = block_cond_entropy(o, L)
    # periodogram
    oc = o - o.mean(); P = np.abs(np.fft.rfft(oc)) ** 2 / len(o) / oc.var()
    P = P[1:]
    nb = 25; edges = np.linspace(0, len(P), nb + 1).astype(int)
    for i in range(nb): f[f'ov_spec_band{i:02d}'] = P[edges[i]:edges[i + 1]].mean()
    # self-normalised peakiness: max of P / local running mean (+-64 bins)
    k = 129; ker = np.ones(k) / k
    loc = np.convolve(np.r_[P[:k // 2][::-1], P, P[-(k // 2):][::-1]], ker, mode='valid')
    f['ov_spec_peak'] = float((P / loc).max())
    # pair-sum based per-step quantities, by group
    for gg in range(3):
        s = g == gg
        f[f'Bfrac_g{gg}'] = np.mean(B[s] / h[s]); f[f'N9frac_g{gg}'] = np.mean(N9[s] / h[s])
        f[f'Peq_g{gg}'] = np.mean(Peq[s] / h[s]); f[f'Pp1_g{gg}'] = np.mean(Pp1[s] / h[s]); f[f'Pm1_g{gg}'] = np.mean(Pm1[s] / h[s])
        f[f'Cfrac_g{gg}'] = np.mean(C[s] / n[s])
    zB = np.zeros(len(B))
    for gg in range(3):
        s = g == gg; p = np.mean(B[s] / h[s])
        zB[s] = (B[s] - p * h[s]) / np.sqrt(h[s] * p * (1 - p))
    f['zB_var'] = zB.var()
    for l, v in zip((1, 2, 3, 5, 10), acf(zB, (1, 2, 3, 5, 10))): f[f'zB_acf{l}'] = v
    f['zB_min'] = zB.min(); f['zB_max'] = zB.max()
    zN = np.zeros(len(B))
    for gg in range(3):
        s = g == gg; p = np.mean(N9[s] / h[s])
        zN[s] = (N9[s] - p * h[s]) / np.sqrt(h[s] * p * (1 - p))
    f['zN9_var'] = zN.var(); f['zN9_acf1'] = acf(zN, (1,))[0]
    f['corr_zB_zN9'] = float(np.corrcoef(zB, zN)[0, 1])
    Dc = np.minimum(D, 20)
    f['D_mean'] = Dc.mean()
    for j in (0, 1, 2, 3): f[f'D_eq{j}'] = np.mean(D == j)
    f['D_max'] = D.max()
    lg = np.log2(h)
    f['R_minus_log2h_mean'] = np.mean(R - lg); f['R_minus_log2h_max'] = np.max(R - lg)
    f['R_minus_log2h_sd'] = np.std(R - lg)
    tab['mid_digit'] = np.bincount(mid[mid >= 0], minlength=10).astype(float)
    f['mid_ge5'] = np.mean(mid[mid >= 0] >= 5)
    tab['top_digit'] = np.bincount(T[:, 10], minlength=10).astype(float)
    tab['bot_digit'] = np.bincount(T[:, 11], minlength=10).astype(float)
    tab['topbot'] = np.bincount(10 * T[:, 10] + T[:, 11], minlength=100).astype(float)
    tab['top2'] = np.bincount(10 * T[:, 10] + T[:, 12], minlength=100).astype(float)
    f['top_is1'] = np.mean(T[:, 10] == 1)
    f['frac_g1'] = np.mean(g == 1); f['frac_g2'] = np.mean(g == 2)
    # end dynamics: t = top + bottom digit; carry bit c into the top position, reconstructed from F^{k+1}:
    # no overflow: top' = t + c; overflow: second digit' = (t + c) mod 10.
    bb = min(b, len(ts) - 1)
    Tn = ts[a + 1:bb + 1]; T = ts[a:bb]
    t = T[:, 10] + T[:, 11]
    c = np.where(Tn[:, 1] == 1, (Tn[:, 12] - t) % 10, Tn[:, 10] - t)
    assert np.all((c == 0) | (c == 1)), 'carry reconstruction failed'
    assert np.all(Tn[:, 1] == (t + c >= 10)), 'overflow rule t + c >= 10 failed'
    f['cin_freq'] = c.mean()
    for l, v in zip((1, 2, 3, 4, 5), acf(c.astype(float), (1, 2, 3, 4, 5))): f[f'cin_acf{l}'] = v
    tab['t_dist'] = np.bincount(t, minlength=19).astype(float)
    jt = np.zeros((19, 2)); np.add.at(jt, (t, c), 1)
    tab['cin_given_t'] = jt.ravel()
    f['cin_t_MI'] = mutual_info(jt)
    for tv in range(1, 19):
        s = t == tv
        f[f'cin_p1_t{tv:02d}'] = c[s].mean() if s.sum() > 20 else np.nan
    for L in (1, 2, 4, 8): f[f'cin_h{L}'] = block_cond_entropy(c.astype(np.int64), L)
    return f, tab


def acc_features(A, wname):
    f, tab = {}, {}
    for g in range(3):
        G = f'g{g}'
        # end tables: per position, per end: digit distributions; level joint distributions
        for j in range(16):
            tab[f'low{j:02d}_{G}'] = A['lowcnt'][g, j].astype(float)
            tab[f'high{j:02d}_{G}'] = A['highcnt'][g, j].astype(float)
            tab[f'lev{j:02d}_{G}'] = A['lev'][g, j].ravel().astype(float)
            f[f'lev{j:02d}_MI_{G}'] = mutual_info(A['lev'][g, j])
            f[f'low{j:02d}_even_{G}'] = A['lowcnt'][g, j][0::2].sum() / A['lowcnt'][g, j].sum()
            f[f'high{j:02d}_even_{G}'] = A['highcnt'][g, j][0::2].sum() / A['highcnt'][g, j].sum()
            f[f'low{j:02d}_mean_{G}'] = (A['lowcnt'][g, j] * np.arange(10)).sum() / A['lowcnt'][g, j].sum()
            f[f'high{j:02d}_mean_{G}'] = (A['highcnt'][g, j] * np.arange(10)).sum() / A['highcnt'][g, j].sum()
        for b in range(20): tab[f'posbin{b:02d}_{G}'] = A['posbin'][g, b].astype(float)
        pb = A['posbin'][g].sum(axis=0).astype(float)
        f[f'bulk_even_{G}'] = pb[0::2].sum() / pb.sum()
        for d in range(10): f[f'bulk_digit{d}_{G}'] = pb[d] / pb.sum()
        tab[f'blev_{G}'] = A['blev'][g].ravel().astype(float)
        tab[f'mlev_{G}'] = A['mlev'][g].ravel().astype(float)
        f[f'blev_MI_{G}'] = mutual_info(A['blev'][g]); f[f'mlev_MI_{G}'] = mutual_info(A['mlev'][g])
        tab[f'shist_{G}'] = A['shist'][g].astype(float)
        sh = A['shist'][g].astype(float)
        f[f's_ge10_{G}'] = sh[10:].sum() / sh.sum(); f[f's_eq9_{G}'] = sh[9] / sh.sum()
        f[f's_mean_{G}'] = (sh * np.arange(19)).sum() / sh.sum()
        ss = A['ss'][g].astype(float); tab[f'ss_{G}'] = ss.ravel()
        f[f'ss_MI_{G}'] = mutual_info(ss)
        x = np.arange(19); px = ss.sum(1); py = ss.sum(0); tot = ss.sum()
        mx = (px * x).sum() / tot; my = (py * x).sum() / tot
        cov = (ss * np.outer(x - mx, x - my)).sum() / tot
        f[f'ss_corr_{G}'] = cov / np.sqrt((px * (x - mx) ** 2).sum() / tot * (py * (x - my) ** 2).sum() / tot)
        big = np.zeros(19); big[10:] = 1
        pbb = (ss * np.outer(big, big)).sum() / tot; pb1 = (px * big).sum() / tot; pb2 = (py * big).sum() / tot
        f[f'ss_bigbig_excess_{G}'] = pbb - pb1 * pb2
        dd = A['dd'][g].astype(float); tab[f'dd_{G}'] = dd.ravel(); f[f'dd_MI_{G}'] = mutual_info(dd)
        adj = A['adj'][g].astype(float); tab[f'adj_{G}'] = adj.ravel(); f[f'adj_MI_{G}'] = mutual_info(adj)
        f[f'adj_equal_{G}'] = np.trace(adj) / adj.sum()
        rr = A['runs'][g].astype(float); tab[f'runs_{G}'] = rr[1:]
        f[f'run_mean_{G}'] = (rr * np.arange(32)).sum() / rr.sum()
        f[f'run_ge4_{G}'] = rr[4:].sum() / rr.sum()
        cb = A['carrybin'][g].astype(float)
        for b in range(20): f[f'carry_bin{b:02d}_{G}'] = cb[b, 1] / cb[b].sum()
    return f, tab


def snap_features(digs, tag):
    """compressibility and conditional entropies of one iterate (digits as str, most significant first)."""
    f = {}
    s = digs.strip(); n = len(s)
    a = np.frombuffer(s[::-1].encode(), dtype=np.uint8) - 48   # a[0] = units
    rng = np.random.default_rng(12345)
    sh = rng.permutation(a)
    def xz(arr): return len(lzma.compress((arr + 48).astype(np.uint8).tobytes(), preset=9 | lzma.PRESET_EXTREME))
    def bz(arr): return len(bz2.compress((arr + 48).astype(np.uint8).tobytes(), 9))
    h = n // 2
    inter = np.empty(2 * h, dtype=np.uint8); inter[0::2] = a[:h]; inter[1::2] = a[::-1][:h]
    inter_sh = np.empty(2 * h, dtype=np.uint8); inter_sh[0::2] = sh[:h]; inter_sh[1::2] = sh[::-1][:h]
    f[f'{tag}_xz_ratio'] = xz(a) / xz(sh); f[f'{tag}_bz_ratio'] = bz(a) / bz(sh)
    f[f'{tag}_xz_inter_ratio'] = xz(inter) / xz(inter_sh); f[f'{tag}_bz_inter_ratio'] = bz(inter) / bz(inter_sh)
    f[f'{tag}_bz_bits_per_digit'] = 8 * bz(a) / n
    # plug-in conditional entropies (bits)
    f[f'{tag}_H0'] = ent(np.bincount(a, minlength=10).astype(float))
    j1 = np.bincount(10 * a[:-1] + a[1:], minlength=100).reshape(10, 10)
    f[f'{tag}_H1'] = cond_ent(j1)
    j2 = np.bincount(100 * a[:-2] + 10 * a[1:-1] + a[2:], minlength=1000).reshape(100, 10)
    f[f'{tag}_H2'] = cond_ent(j2)
    lo = a[:h]; hi = a[::-1][:h]
    f[f'{tag}_Hlev'] = cond_ent(np.bincount(10 * lo + hi, minlength=100).reshape(10, 10))
    e = (hi.astype(int) - lo) % 10
    f[f'{tag}_He'] = ent(np.bincount(e, minlength=10).astype(float))
    f[f'{tag}_He_given_eprev'] = cond_ent(np.bincount(10 * e[:-1] + e[1:], minlength=100).reshape(10, 10))
    f[f'{tag}_He_given_lo'] = cond_ent(np.bincount(10 * lo + e, minlength=100).reshape(10, 10))
    # shifted pairings: a[j] with a[n-j] (shift +1) and a[j] with a[n-2-j] (shift -1; after an overflow
    # step the n-1 low digits form an L2 string, so this pairing carries the L2 structure)
    hi2 = a[::-1][:h - 1]; lo2 = a[1:h]          # (a[j], a[n-j]), j = 1..h-1
    f[f'{tag}_Hlev_shift_p1'] = cond_ent(np.bincount(10 * lo2 + hi2, minlength=100).reshape(10, 10))
    lo3 = a[:h - 1]; hi3 = a[::-1][1:h]           # (a[j], a[n-2-j]), j = 0..h-2
    f[f'{tag}_Hlev_shift_m1'] = cond_ent(np.bincount(10 * lo3 + hi3, minlength=100).reshape(10, 10))
    f[f'{tag}_maxrun'] = float(np.max(np.diff(np.r_[0, np.flatnonzero(np.diff(a) != 0) + 1, n])))
    # level-difference sequence e_i in {-1,0,+1} for the L2 pairing of this iterate:
    # g2/g1: (a[i], a[n-1-i]); g0 (after an overflow): (a[i], a[n-2-i]) on the n-1 low digits.
    m = n - 1 if tag in ('g0', 'p101') else n
    hh = m // 2; lo_, hi_ = a[:hh], a[:m][::-1][:hh]
    ee = (hi_.astype(int) - lo_) % 10
    f[f'{tag}_L2frac'] = float(np.mean((ee == 0) | (ee == 1) | (ee == 9)))
    et = np.where(ee == 1, 1, np.where(ee == 9, -1, 0)).astype(float)
    for lag in (1, 2, 3):
        f[f'{tag}_e_corr_lag{lag}'] = float(np.corrcoef(et[:-lag], et[lag:])[0, 1])
    pp = np.mean(et == 1)
    f[f'{tag}_e_pp_lag2_ratio'] = float(np.mean((et[:-2] == 1) & (et[2:] == 1)) / pp ** 2)
    S = np.cumsum(et)
    f[f'{tag}_e_sum_range'] = float((S.max() - S.min()) / np.sqrt(hh))
    f[f'{tag}_e_sum_end'] = float(S[-1] / np.sqrt(hh))
    # exceptions to the mirror relation: increments of the step-2 telescoped sum
    T2 = et[:-2] + et[1:-1]          # = (c_{i+3}+c_{i+2}) - (c_{i+1}+c_i) - ... telescoping pieces
    f[f'{tag}_e_pair_var'] = float(np.var(T2))
    return f


def snapshot_pick(name, k0, ts):
    """Extend the snapshot at k0 by up to 150 steps; return digits of the first iterate (k >= k0) with each
    3-step overflow pattern (o_{k-2}, o_{k-1}, o_k): '010' (most common; L2 holds), '100' (L2 holds, two
    non-overflow steps), '101' (x came from an overflow step)."""
    pre = os.path.join(HERE, 'tmp', f'{name}_{k0}')
    J = 150
    subprocess.run([os.path.join(HERE, 'ext'), os.path.join(HERE, 'runs', f'{name}_k{k0}.txt'), str(J), pre], check=True)
    ovs = [int(ts[k0 - 2, 1]), int(ts[k0 - 1, 1]), int(ts[k0, 1])] + [int(x) for x in open(pre + '_ov.txt').read().split()]
    out = {}
    for j in range(J + 1):
        pat = f'{ovs[j]}{ovs[j + 1]}{ovs[j + 2]}'
        if pat in ('010', '100', '101') and pat not in out: out[pat] = open(f'{pre}_j{j}.txt').read()
    for j in range(J + 1): os.remove(f'{pre}_j{j}.txt')
    os.remove(pre + '_ov.txt')
    return out


def features(name, cache=True):
    cpath = os.path.join(HERE, 'feat', f'{name}.npz')
    if cache and os.path.exists(cpath):
        z = np.load(cpath, allow_pickle=True); return z['f'].item(), z['t'].item()
    ts = np.fromfile(os.path.join(HERE, 'runs', f'{name}_ts.bin'), dtype=np.int32).reshape(-1, 16)
    assert len(ts) == 100001, (name, len(ts))
    A = load_acc(os.path.join(HERE, 'runs', f'{name}_acc.bin'))
    F, Tb = {}, {}
    for wi, w in enumerate(('E', 'L')):
        f, t = ts_features(ts, w)
        F.update({f'{w}:{k}': v for k, v in f.items()}); Tb.update({f'{w}:{k}': v for k, v in t.items()})
        f, t = acc_features(A[wi], w)
        F.update({f'{w}:{k}': v for k, v in f.items()}); Tb.update({f'{w}:{k}': v for k, v in t.items()})
    for k0 in (1000, 10000, 100000):
        picks = snapshot_pick(name, k0, ts)
        for pat, digs in picks.items():
            F.update({f'S{k0}:{k}': v for k, v in snap_features(digs, f'p{pat}').items()})
    os.makedirs(os.path.dirname(cpath), exist_ok=True)
    np.savez(cpath, f=np.array(F, dtype=object), t=np.array(Tb, dtype=object))
    return F, Tb


if __name__ == '__main__':
    import sys, time
    for nm in sys.argv[1:]:
        t0 = time.time(); F, T = features(nm, cache=False)
        print(nm, len(F), 'scalars', len(T), 'tables', f'{time.time() - t0:.1f}s')
