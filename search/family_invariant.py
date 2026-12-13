"""
Independent re-verification of the search families with the automaton checker (phase 3).

For a family with one block pair, the folded word of phase j at parameter t is
    prefix_j  l_j^(c_j + delta*t)  suffix_j
(the block pair is a single repeated letter). The union over the K phases is a regular
language; we build its DFA directly and check with the exact product construction that
  - it is closed under the reverse-and-add transducer,
  - it contains no palindrome,
  - it contains the smallest member.
That re-proves "every member is Lychrel" by a method independent of the Lean proofs.

Usage: python3 family_invariant.py <families file> [index ...]
"""
import sys
from collections import deque
from family import parse_sol, parse_sol2, member, step
from regular import fold, unfold, Transducer


def phase_shape(f, j, N):
    words = []
    for t in range(4):
        d = member(f, N + t)
        for _ in range(j):
            d = step(d, f["b"])
        words.append(fold(d, f["b"]))
    F0, F1 = words[0], words[1]
    p = 0
    while p < min(len(F0), len(F1)) and F0[p] == F1[p]:
        p += 1
    s = 0
    while s < min(len(F0), len(F1)) - p and F0[-1 - s] == F1[-1 - s]:
        s += 1
    m0, m1 = F0[p:len(F0) - s], F1[p:len(F1) - s]
    letters = set(m0) | set(m1)
    assert len(letters) == 1, ("not a single repeated letter", j)
    ell = letters.pop()
    c, dl = len(m0), len(m1) - len(m0)
    # back off the prefix/suffix so they do not end/start with ell (canonical) -- optional
    for t, W in enumerate(words):
        assert W == F0[:p] + [ell] * (c + dl * t) + F0[len(F0) - s:], ("shape breaks", j, t)
    return F0[:p], ell, c, dl, F0[len(F0) - s:]


def build_nfa(shapes):
    """NFA states: (phase, position) ; returns adjacency and accepting set."""
    trans = {}   # state -> list of (letter, state)
    acc = set()
    start = ("S",)
    def add(a, x, bb):
        trans.setdefault(a, []).append((x, bb))
    for j, (pre, ell, c, dl, suf) in enumerate(shapes):
        cur = start
        for i, x in enumerate(pre):
            nxt = (j, "p", i); add(cur, x, nxt); cur = nxt
        for i in range(c):
            nxt = (j, "c", i); add(cur, ell, nxt); cur = nxt
        loop_entry = cur
        # optional extra blocks of dl letters
        if dl > 0:
            prev = loop_entry
            for i in range(dl):
                nxt = (j, "l", i) if i < dl - 1 else loop_entry
                add(prev, ell, nxt); prev = nxt
        cur = loop_entry
        for i, x in enumerate(suf):
            nxt = (j, "s", i); add(cur, x, nxt); cur = nxt
        acc.add(cur)
    return start, trans, acc


def determinize(start, trans, acc):
    S0 = frozenset([start])
    idx = {S0: 0}; dq = deque([S0]); delta = {}; dacc = set()
    while dq:
        S = dq.popleft()
        i = idx[S]
        if S & acc:
            dacc.add(i)
        out = {}
        for st in S:
            for x, nb in trans.get(st, []):
                out.setdefault(x, set()).add(nb)
        for x, T in out.items():
            T = frozenset(T)
            if T not in idx:
                idx[T] = len(idx); dq.append(T)
            delta[(i, x)] = idx[T]
    return delta, dacc, len(idx)


def check(delta, acc, b):
    T = Transducer(b)
    out = {}
    for (q, a), p in delta.items():
        out.setdefault(q, []).append((a, p))
    def go(q, a):
        return delta.get((q, a), -1)
    def run(q, tail):
        for a in tail:
            q = go(q, a)
            if q < 0: return -1
        return q
    # palindromes: BFS over (d,d) letters
    seen = set([0]); dq = deque([(0, 0)])
    while dq:
        q, depth = dq.popleft()
        for a, p in out.get(q, []):
            if a >= b * b:
                if p in acc and (depth > 0 or a != b * b):
                    return "accepts a palindrome (odd)"
                continue
            B, Tp = divmod(a, b)
            if B != Tp or (depth == 0 and Tp == 0):
                continue
            if p in acc:
                return "accepts a palindrome (even)"
            if p not in seen:
                seen.add(p); dq.append((p, depth + 1))
    # closure
    seen = set(); dq = deque()
    for r0 in T.initial:
        k = (0, r0, 0, 0); seen.add(k); dq.append(k)
    nst = 0
    while dq:
        q, r, q1, started = dq.popleft(); nst += 1
        if started and q in acc:
            for tail in T.end(r):
                if run(q1, tail) not in acc:
                    return "closure fails (even end)"
        for a, q2 in out.get(q, []):
            if a >= b * b:
                m = a - b * b
                if not started and m == 0: continue
                if q2 in acc:
                    for tail in T.middle(r, m):
                        if run(q1, tail) not in acc:
                            return "closure fails (middle)"
                continue
            if not started and a % b == 0:
                continue
            for r2, y in T.pair(r, a):
                q12 = go(q1, y)
                k = (q2, r2, q12, 1)
                if k not in seen:
                    seen.add(k); dq.append(k)
    return f"OK (product states explored: {nst})"


if __name__ == "__main__":
    from gen_lean import plan
    lines = [l for l in open(sys.argv[1]) if l.startswith("SOL")]
    idxs = [int(x) for x in sys.argv[2:]] or range(len(lines))
    for i in idxs:
        l = lines[i]
        f = parse_sol2(l) if l.startswith("SOL2") else parse_sol(l)
        N, _ = plan(f)
        shapes = [phase_shape(f, j, N) for j in range(f["K"])]
        start, trans, acc = build_nfa(shapes)
        delta, dacc, n = determinize(start, trans, acc)
        seedw = fold(member(f, N), f["b"])
        q = 0
        for a in seedw:
            q = delta.get((q, a), -1)
        assert q in dacc, "smallest member not accepted"
        res = check(delta, dacc, f["b"])
        print(f"base {f['b']:2d} K={f['K']:2d}: DFA {n} states -> {res}", flush=True)
