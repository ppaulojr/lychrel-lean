"""Part 2: additive 'counting' invariants  Phi(x) = sum_levels W[key(level, n)][pair] + Mid[key(n)][middle digit]  (mod m).

Relaxation (necessary condition for Phi(F x) = g(Phi(x), class, overflow)):
   Phi(F x) = Phi(F x')  whenever x, x' have the same length, the same multiset of (key, pair), and the same overflow flag.
These are linear equations in the weights.  We generate them from random x (various digit profiles) and random
key-preserving permutations x' of the levels, solve them modulo m (src/nullsp), and compare the solution space W with
   T = 'length-only' weights (constant on each key)   and   K = known invariants (x mod 3 / mod 9, x mod 11).
dom = 'all' : x arbitrary;  dom = 'img' : x and x' must both be images F(z) with the same production flag
(weights may then depend on the overflow flag of the step x -> F x: systems for flag 0 and flag 1 are solved separately).
"""
import sys, os, random, struct, subprocess, json, itertools
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "out")

def F(d):
    n = len(d); out = [0] * n; c = 0
    for i in range(n):
        t = d[i] + d[n - 1 - i] + c; out[i] = t % 10; c = t // 10
    if c:
        out.append(1)
    return out, c

def has_preimage(y, flag):
    """Is y (digits, units first) = F(x) for some x with overflow flag `flag`?  DP over levels of x, outside in."""
    L = len(y)
    if flag:
        if y[-1] != 1:
            return False
        n = L - 1; need0 = 1
    else:
        n = L; need0 = 0
    if n < 1:
        return False
    h = n // 2
    states = {(0, need0)}  # (carry into bottom digit i, carry required out of top digit of level i)
    for i in range(h):
        yb, yt = y[i], y[n - 1 - i]
        new = set()
        for cb, need in states:
            for s in range(1 if i == 0 else 0, 19):
                if (s + cb) % 10 != yb:
                    continue
                for ct in (0, 1):
                    if (s + ct) % 10 == yt and (s + ct) // 10 == need:
                        new.add(((s + cb) // 10, ct))
        states = new
        if not states:
            return False
    if n % 2 == 0:
        if n == 0:
            return False
        return any(cb == need for cb, need in states)
    ym = y[h]
    for cb, need in states:
        for a in range(10 if n > 1 else 10):
            s = 2 * a
            if n == 1 and a == 0:
                continue
            if (s + cb) % 10 == ym and (s + cb) // 10 == need:
                return True
    return False

class Scheme:
    def __init__(self, kind, p, Eo=0, Ei=0):
        self.kind, self.p, self.Eo, self.Ei = kind, p, Eo, Ei
        self.index = {}; self.ncols = 0; self.keys = []
    def name(self):
        return f"{self.kind}{self.p}_O{self.Eo}I{self.Ei}"
    def level_keys(self, n):
        h = n // 2; p = self.p; keys = []
        for i in range(h):
            if i < self.Eo:
                key = (n % 2, 'O', i)
            elif h - 1 - i < self.Ei:
                key = (n % 2, 'I', h - 1 - i)
            elif self.kind == 'outer':
                key = (n % 2, i % p)
            elif self.kind == 'inner':
                key = (n % 2, (h - 1 - i) % p)
            elif self.kind == 'both':
                key = (n % 2, i % p, h % p)
            keys.append(key)
        mid = None
        if n % 2:
            mid = ('M', h % p) if self.kind in ('outer', 'both') else ('M',)
        return keys, mid
    def reg(self, key):
        if key not in self.index:
            self.index[key] = self.ncols; self.keys.append(key)
            self.ncols += 10 if key[0] == 'M' else 100
        return self.index[key]
    def register_lengths(self, n0, n1):
        for n in range(n0, n1 + 1):
            ks, mid = self.level_keys(n)
            for k in ks:
                self.reg(k)
            if mid is not None:
                self.reg(mid)
    def vec(self, d, out=None, sign=1):
        n = len(d); ks, mid = self.level_keys(n)
        if out is None:
            out = {}
        for i, key in enumerate(ks):
            j = self.index[key] + d[i] * 10 + d[n - 1 - i]
            out[j] = out.get(j, 0) + sign
        if mid is not None:
            j = self.index[mid] + d[n // 2]
            out[j] = out.get(j, 0) + sign
        return out
    def phi(self, w, d, m):
        n = len(d); ks, mid = self.level_keys(n); s = 0
        for i, key in enumerate(ks):
            s += w[self.index[key] + d[i] * 10 + d[n - 1 - i]]
        if mid is not None:
            s += w[self.index[mid] + d[n // 2]]
        return s % m
    def perm_classes(self, n):
        ks, _ = self.level_keys(n); cl = {}
        for i, k in enumerate(ks):
            if k[1] in ('O', 'I'):
                continue
            cl.setdefault(k, []).append(i)
        return [v for v in cl.values() if len(v) > 1]

def rand_digits(n, rng):
    mode = rng.choice(['uni', 'uni', 'low', 'high', 'mix', 'sum9', 'mix', 'pairmix'])
    h = n // 2
    d = [0] * n
    def pick(md):
        if md == 'uni': return rng.randrange(10)
        if md == 'low': return rng.randrange(5)
        if md == 'high': return rng.randrange(5, 10)
        return rng.randrange(10)
    if mode in ('uni', 'low', 'high'):
        d = [pick(mode) for _ in range(n)]
    elif mode == 'mix':
        md = [rng.choice(['uni', 'low', 'high']) for _ in range(n)]
        d = [pick(md[i]) for i in range(n)]
    else:
        for i in range(h):
            kind = rng.choice(['s9', 'lo', 'hi', 'uni']) if mode == 'pairmix' else rng.choice(['s9', 's9', 'uni'])
            if kind == 's9':
                a = rng.randrange(10); b = 9 - a
            elif kind == 'lo':
                s = rng.randrange(0, 9); a = rng.randrange(0, s + 1); b = s - a
            elif kind == 'hi':
                s = rng.randrange(11, 19); a = rng.randrange(s - 9, 10); b = s - a
            else:
                a, b = rng.randrange(10), rng.randrange(10)
            d[i], d[n - 1 - i] = a, b
        if n % 2:
            d[h] = rng.randrange(10)
    if d[n - 1] == 0:
        d[n - 1] = rng.randrange(1, 10)
    return d

def permute(d, sch, rng):
    n = len(d); e = d[:]
    for cls in sch.perm_classes(n):
        pairs = [(d[i], d[n - 1 - i]) for i in cls]
        rng.shuffle(pairs)
        for i, (a, b) in zip(cls, pairs):
            e[i], e[n - 1 - i] = a, b
    return e

def gen_rows(sch, dom, nmin, nmax, nrows, rng, flagsel=None, max_tries=None):
    """rows (dicts) of the relaxation.  flagsel: None = all, 0/1 = only pairs whose step x->F(x) has that overflow flag."""
    rows = []; tries = 0
    max_tries = max_tries or nrows * 200
    while len(rows) < nrows and tries < max_tries:
        tries += 1
        n = rng.randint(nmin, nmax)
        if dom == 'all':
            x = rand_digits(n, rng)
            x2 = permute(x, sch, rng)
            if x2 == x or x2[-1] == 0:
                continue
        else:
            z = rand_digits(n - rng.randint(0, 1), rng)
            x, f = F(z)
            if len(x) < nmin:
                continue
            x2 = permute(x, sch, rng)
            if x2 == x or x2[-1] == 0 or not has_preimage(x2, f):
                continue
        y, o = F(x); y2, o2 = F(x2)
        if o != o2:
            continue
        if flagsel is not None and o != flagsel:
            continue
        r = sch.vec(y); sch.vec(y2, r, -1)
        r = {k: v for k, v in r.items() if v}
        if r:
            rows.append(r)
    return rows, tries

def solve(rows, ncols, p, k, tag):
    fin = os.path.join(OUT, f"eq_{tag}.bin"); fout = os.path.join(OUT, f"ns_{tag}.bin")
    A = np.zeros((len(rows), ncols), dtype=np.int16)
    for i, r in enumerate(rows):
        for j, v in r.items():
            A[i, j] = v
    with open(fin, "wb") as f:
        f.write(struct.pack("<ii", A.shape[0], A.shape[1])); f.write(A.tobytes())
    res = subprocess.run([os.path.join(HERE, "nullsp"), str(p), str(k), fin, fout], capture_output=True, text=True)
    sys.stderr.write(res.stderr)
    data = open(fout, "rb").read()
    g, c = struct.unpack("<ii", data[:8])
    B = np.frombuffer(data[8:8 + 2 * g * c], dtype=np.uint16).reshape(g, c).astype(np.int64)
    ords = np.frombuffer(data[8 + 2 * g * c:], dtype=np.int32)
    os.remove(fin); os.remove(fout)
    return B, ords

def trivial_and_known(sch, m):
    c = sch.ncols; T = []; K = {}
    for key in sch.keys:
        v = np.zeros(c, dtype=np.int64); b = sch.index[key]
        v[b:b + (10 if key[0] == 'M' else 100)] = 1; T.append(v)
    # digit-sum invariants (x mod 9 / mod 3), split by length parity of the number
    for par in (0, 1):
        if m % 3 == 0:
            v = np.zeros(c, dtype=np.int64)
            for key in sch.keys:
                b = sch.index[key]
                if key[0] == 'M':
                    if par == 1:
                        v[b:b + 10] = np.arange(10)
                elif key[0] == par:
                    for a in range(10):
                        for t in range(10):
                            v[b + 10 * a + t] = a + t
            K[f"digitsum_n{par}"] = v
        if m % 11 == 0:
            # x mod 11 (outer/both with p even) or (-1)^(h-1) x mod 11 (inner with p even)
            ok = (sch.p % 2 == 0) and sch.Eo == 0 and sch.Ei == 0
            if ok:
                v = np.zeros(c, dtype=np.int64)
                for key in sch.keys:
                    b = sch.index[key]
                    if key[0] == 'M':
                        if par == 1:
                            sgn = (-1) ** key[1] if sch.kind in ('outer', 'both') else -1
                            v[b:b + 10] = sgn * np.arange(10)
                        continue
                    if key[0] != par:
                        continue
                    if sch.kind == 'outer':
                        sgn = (-1) ** key[1]
                    elif sch.kind == 'both':
                        sgn = (-1) ** key[1]
                    else:
                        sgn = (-1) ** key[1]
                    tsign = 1 if par == 1 else -1
                    for a in range(10):
                        for t in range(10):
                            v[b + 10 * a + t] = sgn * (a + tsign * t)
                K[f"mod11_n{par}"] = v
    return T, K

def rank_mod_p(vectors, p):
    if not len(vectors):
        return 0
    A = np.array(vectors, dtype=np.int64) % p
    r = 0; rows, cols = A.shape
    for col in range(cols):
        piv = None
        for i in range(r, rows):
            if A[i, col]:
                piv = i; break
        if piv is None:
            continue
        A[[r, piv]] = A[[piv, r]]
        A[r] = (A[r] * pow(int(A[r, col]), -1, p)) % p
        nz = np.nonzero(A[:, col])[0]
        for i in nz:
            if i != r:
                A[i] = (A[i] - A[i, col] * A[r]) % p
        r += 1
        if r == rows:
            break
    return r

def check_rows(sch, w, m, dom, nmin, nmax, ntest, rng, flagsel=None):
    """count violations of the relaxation for weight vector w on fresh random pairs"""
    rows, _ = gen_rows(sch, dom, nmin, nmax, ntest, rng, flagsel)
    bad = 0
    for r in rows:
        if sum(v * w[j] for j, v in r.items()) % m:
            bad += 1
    return bad, len(rows)

def run(kind, p, Eo, Ei, m_p, m_k, dom='all', flagsel=None, nmin=8, nmax=30, seed=1, factor=2.5, verbose=True):
    m = m_p ** m_k
    sch = Scheme(kind, p, Eo, Ei); sch.register_lengths(max(1, nmin - 1), nmax + 2)
    rng = random.Random(seed)
    nrows = int(factor * sch.ncols) + 200
    rows, tries = gen_rows(sch, dom, nmin, nmax, nrows, rng, flagsel)
    tag = f"{sch.name()}_{dom}_f{flagsel}_m{m}_{os.getpid()}"
    B, ords = solve(rows, sch.ncols, m_p, m_k, tag)
    T, K = trivial_and_known(sch, m)
    info = dict(scheme=sch.name(), dom=dom, flag=flagsel, m=m, cols=sch.ncols, rows=len(rows), tries=tries,
                nullity=int(len(B)), logsize=int(ords.sum()))
    # sanity: T and K must satisfy fresh equations
    rng2 = random.Random(seed + 1000)
    known_ok = {}
    for name, v in list(K.items()):
        bad, tot = check_rows(sch, v, m, dom, nmin, nmax, 300, rng2, flagsel)
        known_ok[name] = (bad, tot)
    info['known_check'] = known_ok
    # visible columns: (key, pair) cells that occur in images F(x) of the sampled class
    vis = np.zeros(sch.ncols, dtype=bool)
    rngv = random.Random(seed + 3000); cnt = 0
    while cnt < 20000:
        n = rngv.randint(nmin, nmax)
        if dom == 'all':
            x = rand_digits(n, rngv)
        else:
            x, _ = F(rand_digits(n - rngv.randint(0, 1), rngv))
        y, o = F(x)
        if flagsel is not None and o != flagsel:
            continue
        cnt += 1
        for j in sch.vec(y):
            vis[j] = True
    info['invisible_cols'] = int((~vis).sum())
    if m_k == 1:
        rW = len(B)
        TK = T + [v for nm, v in K.items() if known_ok[nm][0] == 0]
        TKv = [v * vis for v in TK]
        Wv = [b * vis for b in B]
        rTKv = rank_mod_p(TKv, m)
        rWv = rank_mod_p(Wv, m)
        rAll = rank_mod_p(Wv + TKv, m)
        info.update(dimW=rW, dimW_visible=rWv, dim_TK_visible=rTKv, dim_Wvis_plus_TKvis=rAll)
        info['extra_dims'] = rWv - rTKv if rAll == rWv else None
        # verify each null-space generator on fresh pairs (guards against too few equations)
        rng3 = random.Random(seed + 2000)
        nb = 0
        for b in B[:min(len(B), 400)]:
            bad, tot = check_rows(sch, b, m, dom, nmin, nmax, 60, rng3, flagsel)
            nb += bad > 0
        info['generators_failing_fresh_test'] = nb
    if verbose:
        print(json.dumps(info), flush=True)
    return info, sch, B, ords, T, K

if __name__ == "__main__":
    kind, p, Eo, Ei, mp, mk = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6])
    dom = sys.argv[7] if len(sys.argv) > 7 else 'all'
    flag = None if len(sys.argv) <= 8 or sys.argv[8] == 'None' else int(sys.argv[8])
    run(kind, p, Eo, Ei, mp, mk, dom, flag)
