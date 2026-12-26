"""Part 2, full condition: greatest fixed point of linear vector invariants inside the relaxation space.

State = (x, f): x a number (dom 'all') or an image x = F(z) with production flag f = ovf(z) (dom 'img').
A subspace U of weight vectors defines x ~_U x'  <=>  same length, same f, Phi_u(x) = Phi_u(x') for all u in U.
U is a (vector) invariant iff  x ~_U x' and ovf(x) = ovf(x')  =>  F x ~_U F x'.  The invariant subspaces are closed
under sums, so there is a largest one, U_max.  Start from U_0 = W (relaxation solutions) and shrink:
U <- {u in U : u . (phi(F s) - phi(F s')) = 0 for every sampled conflicting pair s ~_U s'}  until no conflict.
flagdep: weights (w_0, w_1) may depend on the production flag (block f of a 2c-dim vector).
Result is compared with  V_const (weights constant on every sampled class (n, f): length-only weights and linear
identities satisfied by all images of the class)  +  K (digit sum mod 3/9, x mod 11).
"""
import sys, os, random, json, itertools
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addinv as A

def gf_left_null(M, p):
    """basis (rows) of {y : y M = 0 mod p}, M is d x k"""
    d, k = M.shape
    if k == 0:
        return np.eye(d, dtype=np.int64)
    # solve M^T y^T = 0
    Mt = (M.T % p).astype(np.int64)
    return gf_null(Mt, p)

def gf_null(Mat, p):
    """basis of {x : Mat x = 0 mod p}"""
    Mat = Mat.copy() % p; r = 0; rows, cols = Mat.shape; piv = []
    for col in range(cols):
        nz = np.nonzero(Mat[r:, col])[0]
        if len(nz) == 0:
            continue
        i = r + nz[0]
        Mat[[r, i]] = Mat[[i, r]]
        Mat[r] = (Mat[r] * pow(int(Mat[r, col]), -1, p)) % p
        others = np.nonzero(Mat[:, col])[0]
        for j in others:
            if j != r:
                Mat[j] = (Mat[j] - Mat[j, col] * Mat[r]) % p
        piv.append(col); r += 1
        if r == rows:
            break
    free = [c for c in range(cols) if c not in set(piv)]
    basis = []
    for fcol in free:
        v = np.zeros(cols, dtype=np.int64); v[fcol] = 1
        for i, pc in enumerate(piv):
            v[pc] = (-Mat[i, fcol]) % p
        basis.append(v)
    return np.array(basis, dtype=np.int64).reshape(len(basis), cols)

def gf_rank(vecs, p):
    if len(vecs) == 0:
        return 0
    M = np.array(vecs, dtype=np.int64) % p
    return M.shape[1] - gf_null(M, p).shape[0] if M.shape[0] else 0

def sample_states(sch, dom, lengths, per_class, rng, exhaustive_upto=0):
    """returns list of (n, f, ovf, cells_x, cells_Fx); cells are lists of column indices (repeats allowed)"""
    out = []
    def cells(d):
        n = len(d); ks, mid = sch.level_keys(n)
        c = [sch.index[k] + d[i] * 10 + d[n - 1 - i] for i, k in enumerate(ks)]
        if mid is not None:
            c.append(sch.index[mid] + d[n // 2])
        return c
    def add(x, f):
        y, o = A.F(x)
        out.append((len(x), f, o, cells(x), cells(y)))
    for n in lengths:
        for f in ((0, 1) if dom == 'img' else (0,)):
            got = 0; tries = 0
            while got < per_class and tries < per_class * 50:
                tries += 1
                if dom == 'all':
                    x = A.rand_digits(n, rng)
                else:
                    z = A.rand_digits(n - f, rng)
                    x, o = A.F(z)
                    if o != f or len(x) != n:
                        continue
                add(x, f); got += 1
    if exhaustive_upto:
        for n in range(3, exhaustive_upto + 1):
            for v in range(10 ** (n - 1), 10 ** n):
                d = [int(ch) for ch in str(v)[::-1]]
                if dom == 'all':
                    add(d, 0)
                else:
                    # images F(z) of all z with len(z) = n
                    x, o = A.F(d)
                    add(x, o)
    return out

def phi_vals(B, cells_list):
    """B: d x C (int64); returns d x N values (not reduced)"""
    d = B.shape[0]
    out = np.zeros((d, len(cells_list)), dtype=np.int64)
    for j, cl in enumerate(cells_list):
        if cl:
            out[:, j] = B[:, cl].sum(axis=1)
    return out

def run(kind, p, Eo, Ei, m, dom='img', flagdep=False, lengths=(10, 11, 12, 13, 16, 17), per_class=2500, seed=7,
        exhaustive_upto=0, max_iter=30, verbose=True):
    sch = A.Scheme(kind, p, Eo, Ei); sch.register_lengths(2, max(lengths) + 2)
    rng = random.Random(seed)
    c = sch.ncols
    nmin, nmax = 8, 30
    nrows = int(2.5 * c) + 200
    if flagdep:
        blocks = []
        for fl in (0, 1):
            rows, _ = A.gen_rows(sch, dom, nmin, nmax, nrows, rng, fl)
            B, _ = A.solve(rows, c, m, 1, f"gfp_{sch.name()}_{dom}_{fl}_{os.getpid()}")
            blocks.append(B)
        C = 2 * c
        U = np.zeros((len(blocks[0]) + len(blocks[1]), C), dtype=np.int64)
        U[:len(blocks[0]), :c] = blocks[0]; U[len(blocks[0]):, c:] = blocks[1]
    else:
        rows, _ = A.gen_rows(sch, dom, nmin, nmax, nrows, rng, None)
        U, _ = A.solve(rows, c, m, 1, f"gfp_{sch.name()}_{dom}_N_{os.getpid()}")
        C = c
    d0 = U.shape[0]
    states = sample_states(sch, dom, lengths, per_class, rng, exhaustive_upto)
    if exhaustive_upto:
        sch.register_lengths(2, max(max(lengths), exhaustive_upto) + 2)
    def blk(cl, f):
        return [j + (c * f if flagdep else 0) for j in cl]
    SX = [blk(s[3], s[1]) for s in states]
    SY = [blk(s[4], s[2]) for s in states]
    # restrict U to visible columns (cells occurring in some state or successor)
    vis = np.zeros(C, dtype=bool)
    for cl in SX + SY:
        vis[cl] = True
    U = (U * vis) % m
    U = U[np.any(U, axis=1)]
    d_vis = gf_rank([u for u in U], m) if len(U) else 0
    def shrink(U, SXl, SYl, clsl):
        it = 0; pairs_last = 0; total_conf = 0
        while it < max_iter and len(U):
            it += 1
            P = phi_vals(U, SXl) % m; Q = phi_vals(U, SYl) % m
            groups = {}
            for j in range(len(SXl)):
                groups.setdefault((clsl[j], P[:, j].tobytes()), []).append(j)
            deltas = []; pairs = 0
            for key, mem in groups.items():
                if len(mem) < 2:
                    continue
                pairs += len(mem) - 1
                j0 = mem[0]
                for j in mem[1:]:
                    if not np.array_equal(Q[:, j], Q[:, j0]):
                        deltas.append((j, j0))
                if len(deltas) > 3000:
                    break
            pairs_last = pairs
            if not deltas:
                break
            total_conf += len(deltas)
            M = np.array([(Q[:, j] - Q[:, j0]) % m for j, j0 in deltas[:3000]], dtype=np.int64).T
            U = (gf_left_null(M, m) @ U) % m
            U = U[np.any(U, axis=1)]
        return U, it, pairs_last, total_conf
    cls = [(s[0], s[1], s[2]) for s in states]
    U, it, total_pairs_last, _ = shrink(U, SX, SY, cls)
    # validation on fresh random states (other lengths) and exhaustive small numbers
    rngf = random.Random(seed + 99)
    vlen = (14, 15, 20, 21, 24, 25)
    sch.register_lengths(2, max(vlen) + 2)
    fresh = sample_states(sch, dom, vlen, per_class // 2, rngf, exhaustive_upto=exhaustive_upto)
    FX = [blk(s[3], s[1]) for s in fresh]; FY = [blk(s[4], s[2]) for s in fresh]
    for cl in FX + FY:
        if max(cl) >= C:
            raise SystemExit("column overflow")
    visf = np.zeros(C, dtype=bool)
    for cl in FX + FY:
        visf[cl] = True
    new_cells = int((visf & ~vis).sum())
    U2, it2, pairs_v, conf_v = shrink(U, FX, FY, [(s[0], s[1], s[2]) for s in fresh])
    U = U2
    # V_const: weights constant on each class (n, f) of images; equations from main + fresh states, then validated
    def const_eqs(SXl, SYl, st, limit):
        ref = {}; eqs = []; quota = {}
        for j, s in enumerate(st):
            pairs_ = [(SYl[j], (s[0] + s[2], s[2]))]
            if dom == 'img':
                pairs_.append((SXl[j], (s[0], s[1])))
            for cl, kk in pairs_:
                if kk[0] < 8:
                    continue
                quota[kk] = quota.get(kk, 0) + 1
                if quota[kk] > limit:
                    continue
                if kk not in ref:
                    ref[kk] = cl
                else:
                    v = {}
                    for q in cl:
                        v[q] = v.get(q, 0) + 1
                    for q in ref[kk]:
                        v[q] = v.get(q, 0) - 1
                    v = {q: t for q, t in v.items() if t}
                    if v:
                        eqs.append(v)
        return eqs
    eqs = const_eqs(SX, SY, states, 500) + const_eqs(FX, FY, fresh, 500)
    Vc, _ = A.solve(eqs, C, m, 1, f"vc_{sch.name()}_{dom}_{os.getpid()}")
    allvis = vis | visf
    Vc = (Vc * allvis) % m
    Vc = Vc[np.any(Vc, axis=1)]
    # validate V_const on a third sample: every basis vector must be constant per class
    rngc = random.Random(seed + 555)
    third = sample_states(sch, dom, (12, 13, 16, 17, 22, 23), 300, rngc)
    TX = [blk(s[3], s[1]) for s in third]; TY = [blk(s[4], s[2]) for s in third]
    PV = phi_vals(Vc, TX) % m if len(Vc) else None; QV = phi_vals(Vc, TY) % m if len(Vc) else None
    vc_bad = 0
    if len(Vc):
        seen = {}
        for j, s in enumerate(third):
            for vals, kk in ((QV[:, j], (s[0] + s[2], s[2])), (PV[:, j], (s[0], s[1]))):
                if dom == 'all' and kk == (s[0], s[1]):
                    continue
                if kk in seen:
                    vc_bad += int(np.any(vals != seen[kk]))
                else:
                    seen[kk] = vals
    T, K = A.trivial_and_known(sch, m)
    Kl = []
    for v in K.values():
        if flagdep:
            Kl.append(np.concatenate([v, 0 * v]) * vis % m)
            Kl.append(np.concatenate([0 * v, v]) * vis % m)
        else:
            Kl.append(v * vis % m)
    if sch.kind == 'both':   # known invariants split by the finer length class (n mod 2, h mod p)
        for name, v in K.items():
            par = int(name[-1])
            for r in range(sch.p):
                w = v.copy()
                for key in sch.keys:
                    bidx = sch.index[key]; sz = 10 if key[0] == 'M' else 100
                    keep = (key[1] == r) if key[0] == 'M' else (key[0] == par and key[2] == r)
                    if not keep:
                        w[bidx:bidx + sz] = 0
                if flagdep:
                    Kl.append(np.concatenate([w, 0 * w]) * vis % m); Kl.append(np.concatenate([0 * w, w]) * vis % m)
                else:
                    Kl.append(w * vis % m)
    base = [v for v in Vc] + Kl
    r_base = gf_rank(base, m)
    r_all = gf_rank(base + [u for u in U], m)
    r_U = gf_rank([u for u in U], m)
    info = dict(scheme=sch.name(), m=m, dom=dom, flagdep=flagdep, dim_relax=int(d0), dim_relax_visible=int(d_vis),
                dim_U_final=int(r_U), iterations=it, colliding_pairs_main=int(total_pairs_last),
                fresh_states=len(fresh), colliding_pairs_fresh=int(pairs_v), conflicts_in_validation=int(conf_v),
                new_visible_cells_in_fresh=new_cells, Vconst_violations_third=int(vc_bad),
                dim_Vconst_plus_K=int(r_base), extra_after_gfp=int(r_all - r_base), nstates=len(states))
    if verbose:
        print(json.dumps(info), flush=True)
    return info, U, sch

if __name__ == "__main__":
    kind, p, Eo, Ei, m = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
    dom = sys.argv[6] if len(sys.argv) > 6 else 'img'
    flagdep = (sys.argv[7] == '1') if len(sys.argv) > 7 else False
    exh = int(sys.argv[8]) if len(sys.argv) > 8 else 0
    run(kind, p, Eo, Ei, m, dom, flagdep, exhaustive_upto=exh)
