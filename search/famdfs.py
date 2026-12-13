"""
Outside-in search for self-reproducing reverse-and-add families (Seal-type).

Shape of the numbers searched (most significant first):

        X  u^n  Y  v^n  Z          u + v = b - 1  (complementary blocks)

Reverse-and-add pairs the digit at distance p from the bottom with the digit at distance p
from the top ("level p"). Levels are built from the outside in:

  * window levels 0..W-1  (X and Z, padded with block digits on the shorter side),
  * a block level, repeated n times (u on top, v below; it just passes carries through),
  * inner levels q = 0, 1, ... up to the centre (Y).

For every level we choose the two digits at step 0 and simulate K steps; carries going up the
top half come from deeper levels and are guessed, then checked one level deeper. A family is
found when, after K steps, every window level is back to its step-0 digits, the block digits
are back, and every inner level q holds the step-0 digits of level q - delta (the blocks grew
by delta). Since u != v, every iterate pairs unequal digits at the block levels, so no member
of the family is ever a palindrome.

Usage:  python3 famdfs.py <base> <K> [delta=1] [Wmax=12] [Qmax=30] [max_solutions=3]
"""
import sys

PAIR, MID, ABSENT = 0, 1, 2


def status(q, V):
    h = V // 2
    if q < h:
        return PAIR
    if V % 2 and q == h:
        return MID
    return ABSENT


class Search:
    def __init__(s, b, K, delta, Wmax, Qmax, max_sol, node_cap=5_000_000):
        s.b, s.K, s.delta, s.Wmax, s.Qmax, s.max_sol = b, K, delta, Wmax, Qmax, max_sol
        s.sols, s.nodes, s.node_cap = [], 0, node_cap

    # ---------------- window level 0 ----------------
    def level0(s):
        b, K = s.b, s.K
        for T0 in range(1, b):
            for B0 in range(b):
                # recursive over steps, branching on the carry into the top digit
                def rec(st, Bs, Ts, cb, ct, td, o):
                    if st == K:
                        if Bs[K] == Bs[0] and Ts[K] == Ts[0] and sum(o) == 2 * s.delta:
                            yield dict(B=Bs[:], T=Ts[:], cb=cb[:], ct=ct[:], td=td[:]), o[:]
                        return
                    sig = Bs[st] + Ts[st]
                    tb = sig  # carry into level 0 bottom is 0
                    bn, cbo = tb % b, tb // b
                    for ci in (0, 1):
                        tt = sig + ci
                        d, co = tt % b, tt // b
                        tn = 1 if co else d
                        if tn == 0:
                            continue
                        yield from rec(st + 1, Bs + [bn], Ts + [tn], cb + [cbo], ct + [ci], td + [d], o + [co])
                yield from rec(0, [B0], [T0], [], [], [], [])

    # ---------------- generic pair level (window or inner, all steps PAIR) -------------
    def pair_level(s, inp, o, targetB, targetT, sts=None, closure=None, prev_level=None):
        """inp = (cb_in[s], ct_req[s], prev_td[s]); sts = statuses per step (inner only).
        closure[s] True -> last pair level for step s with V_s even: ct_in forced = cb_out.
        prev_level: dict of the previous level (needed for MID creation one level deeper,
        not used here). Yields level dicts."""
        b, K = s.b, s.K
        cb_in, ct_req, ptd = inp
        if sts is None:
            sts = [PAIR] * (K + 1)
        # choose step-0 digits
        if sts[0] == PAIR:
            starts = [(B0, T0) for T0 in range(b) for B0 in range(b)]
        elif sts[0] == MID:
            starts = [(m, m) for m in range(b)]
        else:
            starts = [(None, None)]
        for B0, T0 in starts:
            def rec(st, Bs, Ts, cb, ct, td):
                s.nodes += 1
                if st == K:
                    if targetB is not None and (Bs[K] != targetB or Ts[K] != targetT):
                        return
                    yield dict(B=Bs[:], T=Ts[:], cb=cb[:], ct=ct[:], td=td[:], st=sts)
                    return
                cur, nxt = sts[st], sts[st + 1]
                if cur == PAIR:
                    sig = Bs[st] + Ts[st]
                    tb = sig + cb_in[st]
                    bn, cbo = tb % b, tb // b
                    choices = (cbo,) if (closure and closure[st]) else (0, 1)
                    for ci in choices:
                        tt = sig + ci
                        d, co = tt % b, tt // b
                        if co != ct_req[st]:
                            continue
                        tn = ptd[st] if o[st] else d
                        yield from rec(st + 1, Bs + [bn], Ts + [tn], cb + [cbo],
                                       ct + [None if (closure and closure[st]) else ci], td + [d])
                elif cur == MID:
                    m = Bs[st]
                    tb = 2 * m + cb_in[st]
                    nm, co = tb % b, tb // b
                    if co != ct_req[st]:
                        return
                    if nxt == MID:
                        yield from rec(st + 1, Bs + [nm], Ts + [nm], cb + [None], ct + [None], td + [None])
                    else:  # becomes a pair after an overflow
                        yield from rec(st + 1, Bs + [nm], Ts + [ptd[st]], cb + [None], ct + [None], td + [None])
                else:  # ABSENT
                    if nxt == MID:
                        d = ptd[st]
                        yield from rec(st + 1, Bs + [d], Ts + [d], cb + [None], ct + [None], td + [None])
                    else:
                        yield from rec(st + 1, Bs + [None], Ts + [None], cb + [None], ct + [None], td + [None])
            yield from rec(0, [B0], [T0], [], [], [])

    # ---------------- driver ----------------
    def run(s):
        for L0, o in s.level0():
            s.window([L0], o)
            if len(s.sols) >= s.max_sol or s.nodes > s.node_cap:
                break
        return s.sols

    def window(s, levels, o):
        if len(s.sols) >= s.max_sol or s.nodes > s.node_cap:
            return
        last = levels[-1]
        # try to put the blocks right here
        s.try_block(levels, o)
        if len(levels) >= s.Wmax:
            return
        inp = (last['cb'], last['ct'], last['td'])
        for L in s.pair_level(inp, o, None, None):
            if L['B'][s.K] != L['B'][0] or L['T'][s.K] != L['T'][0]:
                continue
            s.window(levels + [L], o)
            if len(s.sols) >= s.max_sol or s.nodes > s.node_cap:
                return

    def try_block(s, levels, o):
        b, K = s.b, s.K
        last = levels[-1]
        for u0 in (b - 1, 0):
            u, v = [u0], [b - 1 - u0]
            tdb, ok = [], True
            for st in range(K):
                cb, ct = last['cb'][st], last['ct'][st]
                if cb == ct:          # blocks must stay complementary
                    ok = False; break
                un, vn = (b - 1 + ct) % b, (b - 1 + cb) % b
                if o[st] and last['td'][st] != un:   # digit slid out of the window must be a block digit
                    ok = False; break
                u.append(un); v.append(vn); tdb.append(un)
            if not ok or u[K] != u[0]:
                continue
            block = dict(u=u, v=v)
            inp = (last['cb'], last['ct'], tdb)
            s.inner(levels, block, [], inp, o)

    def inner(s, levels, block, inn, inp, o, V0=None):
        """inn: inner levels so far; inp: inputs for the next inner level."""
        if len(s.sols) >= s.max_sol or s.nodes > s.node_cap:
            return
        b, K, dl = s.b, s.K, s.delta
        q = len(inn)
        O = [0]
        for st in range(K):
            O.append(O[-1] + o[st])
        if V0 is None:
            # options for the step-0 centre: this level is the middle digit (V0 = 2q+1),
            # this level is the last pair (V0 = 2q+2), or the inner region goes deeper.
            s.inner(levels, block, inn, inp, o, V0=2 * q + 1)
            s.inner(levels, block, inn, inp, o, V0=2 * q + 2)
            if q + 1 >= s.Qmax:
                return
            Vs = None
        if V0 is not None:
            Vs = [V0 + O[st] for st in range(K + 1)]
            if q >= Vs[K] // 2 + (Vs[K] % 2):  # all steps finished -> solution
                s.sols.append(dict(levels=levels, block=block, inner=inn, V0=V0, o=o, K=K, delta=dl))
                return
            sts = [status(q, Vs[st]) for st in range(K + 1)]
            closure = [Vs[st] % 2 == 0 and q == Vs[st] // 2 - 1 for st in range(K)]
        else:
            sts = [PAIR] * (K + 1)
            closure = None
        # cycle target for step K at this level
        if q < dl:
            tB, tT = block['v'][0], block['u'][0]
        else:
            tB, tT = inn[q - dl]['B'][0], inn[q - dl]['T'][0]
        if V0 is not None and sts[K] == ABSENT:
            tB = tT = None
        for L in s.pair_level(inp, o, None, None, sts=sts, closure=closure):
            BK, TK = L['B'][K], L['T'][K]
            if sts[K] == ABSENT:
                if BK is not None:
                    continue
            elif (BK, TK) != (tB, tT):
                continue
            nin = (L['cb'], L['ct'], L['td'])
            s.inner(levels, block, inn + [L], nin, o, V0)
            if len(s.sols) >= s.max_sol or s.nodes > s.node_cap:
                return


SYM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"


def assemble(sol, n, b):
    """Concrete step-0 number (msb first) with block length n."""
    W = sol['levels']
    top = [L['T'][0] for L in W]
    bot = [L['B'][0] for L in W]
    u, v = sol['block']['u'][0], sol['block']['v'][0]
    V0 = sol['V0']; inn = sol['inner']; h = V0 // 2
    itop = [inn[q]['T'][0] for q in range(h)]
    ibot = [inn[q]['B'][0] for q in range(h)]
    mid = [inn[h]['B'][0]] if V0 % 2 else []
    return top + [u] * n + itop + mid + ibot[::-1] + [v] * n + bot[::-1]


def step(d, b):
    n = len(d); out = []; c = 0
    for i in range(n - 1, -1, -1):
        t = d[i] + d[n - 1 - i] + c
        out.append(t % b); c = t // b
    if c:
        out.append(1)
    return out[::-1]


def skeleton(d, long=12):
    r = []
    for x in d:
        if r and r[-1][0] == x: r[-1][1] += 1
        else: r.append([x, 1])
    return [(x, l if l < long else -1) for x, l in r], [l for x, l in r]


def verify(sol, b, n=20, laps=4):
    """Independent check by plain reverse-and-add on a concrete member."""
    K = sol['K']
    d = assemble(sol, n, b)
    sk0, len0 = skeleton(d)
    prev = len0
    for lap in range(laps):
        for _ in range(K):
            if d == d[::-1]:
                return False, "palindrome"
            d = step(d, b)
        sk, ln = skeleton(d)
        if sk != sk0:
            return False, f"skeleton changed at lap {lap}"
        prev = ln
    return True, "ok"


def show(d):
    out, i = [], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]: j += 1
        out.append(SYM[d[i]] * (j - i) if j - i < 8 else f"({SYM[d[i]]}^{j - i})")
        i = j
    return "".join(out)


if __name__ == "__main__":
    b, K = int(sys.argv[1]), int(sys.argv[2])
    delta = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    Wmax = int(sys.argv[4]) if len(sys.argv) > 4 else 12
    Qmax = int(sys.argv[5]) if len(sys.argv) > 5 else 30
    ms = int(sys.argv[6]) if len(sys.argv) > 6 else 3
    S = Search(b, K, delta, Wmax, Qmax, ms)
    sols = S.run()
    print(f"base {b} K={K} delta={delta}: {len(sols)} solution(s), {S.nodes} nodes")
    for sol in sols:
        ok, why = verify(sol, b)
        d = assemble(sol, 10, b)
        print(f"  W={len(sol['levels'])} V0={sol['V0']} verify={why}: {show(d)}")
