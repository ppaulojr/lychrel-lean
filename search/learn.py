"""
Phase 3: learn a regular invariant for reverse-and-add with SAT + exact checking (ICE loop).

An invariant is a DFA A over folded words (see regular.py) such that
  (1) A accepts the folded seed,
  (2) closure: for every valid word w accepted by A, fold(step(w)) is accepted by A,
  (3) A accepts no palindrome.
Then every number accepted by A -- in particular the seed and all its iterates -- is Lychrel.

Learner: smallest DFA consistent with positive words, negative words and implications
(u accepted => v accepted), via the APTA "direct" SAT encoding (Heule & Verwer).
Teacher: exact check of (2) on the product A x Transducer x A and of (3) on A, returning a
shortest counterexample, which becomes a new implication or negative sample.

Usage: python3 learn.py <base> <seed> [n_pos_iterates=8] [nmax=40] [time_limit_s=3000]
"""
import sys, time, itertools
from collections import deque
from pysat.solvers import Solver
from regular import fold, unfold, step_digits, Transducer

SINK = -1


def to_digits(x, b):
    d = []
    while x:
        d.append(x % b); x //= b
    return d[::-1] or [0]


def is_pal_word(w, b):
    d = unfold(w, b)
    return d == d[::-1]


class Learner:
    def __init__(self, b):
        self.b = b
        self.pos, self.neg, self.imp = [], [], []

    def solve(self, n):
        words = self.pos + self.neg + [u for u, v in self.imp] + [v for u, v in self.imp]
        # prefix tree
        node = {(): 0}
        children = []  # (parent, letter, child)
        for w in words:
            cur = ()
            for a in w:
                nxt = cur + (a,)
                if nxt not in node:
                    node[nxt] = len(node)
                    children.append((node[cur], a, node[nxt]))
                cur = nxt
        letters = sorted({a for w in words for a in w})
        N = len(node)
        vid = itertools.count(1)
        x = [[next(vid) for q in range(n)] for v in range(N)]
        z = [next(vid) for q in range(n)]
        y = {(q, a, p): next(vid) for q in range(n) for a in letters for p in range(n)}
        S = Solver(name="cadical153")
        S.add_clause([x[0][0]])
        for v in range(N):
            S.add_clause([x[v][q] for q in range(n)])
            for q in range(n):
                for p in range(q + 1, n):
                    S.add_clause([-x[v][q], -x[v][p]])
        for q in range(n):
            for a in letters:
                for p in range(n):
                    for p2 in range(p + 1, n):
                        S.add_clause([-y[(q, a, p)], -y[(q, a, p2)]])
        for (v, a, c) in children:
            for q in range(n):
                for p in range(n):
                    S.add_clause([-x[v][q], -x[c][p], y[(q, a, p)]])
                    S.add_clause([-x[v][q], -y[(q, a, p)], x[c][p]])
        end = lambda w: node[tuple(w)]
        for w in self.pos:
            for q in range(n): S.add_clause([-x[end(w)][q], z[q]])
        for w in self.neg:
            for q in range(n): S.add_clause([-x[end(w)][q], -z[q]])
        for u, v in self.imp:
            for q in range(n):
                for p in range(n):
                    S.add_clause([-x[end(u)][q], -z[q], -x[end(v)][p], z[p]])
        if not S.solve():
            return None
        model = set(l for l in S.get_model() if l > 0)
        delta = {}
        for (q, a, p), var in y.items():
            if var in model:
                delta[(q, a)] = p
        acc = {q for q in range(n) if z[q] in model}
        return dict(n=n, delta=delta, acc=acc)


class IncLearner:
    """Incremental version: one SAT solver per state count n; new samples only add clauses."""
    def __init__(self, b, n, samples):
        self.b, self.n = b, n
        self.S = Solver(name="cadical153")
        self.nv = 0
        self.node = {(): 0}
        self.x = {}
        self.z = [self.new() for q in range(n)]
        self.y = {}
        self.letters = set()
        self._node_vars(0)
        self.S.add_clause([self.x[0][0]])
        self.pos, self.neg, self.imp = [], [], []
        for w in samples.pos: self.add_pos(w)
        for w in samples.neg: self.add_neg(w)
        for u, v in samples.imp: self.add_imp(u, v)
    def new(self):
        self.nv += 1; return self.nv
    def _node_vars(self, v):
        n = self.n
        self.x[v] = [self.new() for q in range(n)]
        self.S.add_clause(self.x[v][:])
        for q in range(n):
            for p in range(q + 1, n):
                self.S.add_clause([-self.x[v][q], -self.x[v][p]])
    def _letter(self, a):
        if a in self.letters: return
        self.letters.add(a); n = self.n
        for q in range(n):
            for p in range(n):
                self.y[(q, a, p)] = self.new()
            for p in range(n):
                for p2 in range(p + 1, n):
                    self.S.add_clause([-self.y[(q, a, p)], -self.y[(q, a, p2)]])
    def word(self, w):
        cur = ()
        for a in w:
            nxt = cur + (a,)
            if nxt not in self.node:
                self._letter(a)
                v, c = self.node[cur], len(self.node)
                self.node[nxt] = c
                self._node_vars(c)
                for q in range(self.n):
                    for p in range(self.n):
                        self.S.add_clause([-self.x[v][q], -self.x[c][p], self.y[(q, a, p)]])
                        self.S.add_clause([-self.x[v][q], -self.y[(q, a, p)], self.x[c][p]])
            cur = nxt
        return self.node[cur]
    def add_pos(self, w):
        e = self.word(w); self.pos.append(w)
        for q in range(self.n): self.S.add_clause([-self.x[e][q], self.z[q]])
    def add_neg(self, w):
        e = self.word(w); self.neg.append(w)
        for q in range(self.n): self.S.add_clause([-self.x[e][q], -self.z[q]])
    def add_imp(self, u, v):
        eu, ev = self.word(u), self.word(v); self.imp.append((u, v))
        for q in range(self.n):
            for p in range(self.n):
                self.S.add_clause([-self.x[eu][q], -self.z[q], -self.x[ev][p], self.z[p]])
    def solve(self):
        if not self.S.solve():
            return None
        model = set(l for l in self.S.get_model() if l > 0)
        delta = {(q, a): p for (q, a, p), var in self.y.items() if var in model}
        acc = {q for q in range(self.n) if self.z[q] in model}
        return dict(n=self.n, delta=delta, acc=acc)


def dstep(A, q, a):
    if q == SINK:
        return SINK
    return A["delta"].get((q, a), SINK)


def check_palindromes(A, b):
    """Shortest accepted palindrome (valid number), or None."""
    acc = A["acc"]
    start = [(dstep(A, 0, d * b + d), [d * b + d]) for d in range(1, b)]
    for m in range(1, b):  # one-digit numbers
        if dstep(A, 0, b * b + m) in acc:
            return [b * b + m]
    seen = set()
    dq = deque()
    for q, w in start:
        if q != SINK and q not in seen:
            seen.add(q); dq.append((q, w))
    while dq:
        q, w = dq.popleft()
        if q in acc:
            return w
        for m in range(b):
            if dstep(A, q, b * b + m) in acc:
                return w + [b * b + m]
        for d in range(b):
            q2 = dstep(A, q, d * b + d)
            if q2 != SINK and q2 not in seen:
                seen.add(q2); dq.append((q2, w + [d * b + d]))
    return None


def check_closure(A, T, b, limit=1):
    """Up to `limit` shortest valid words w accepted by A with fold(step(w)) not accepted."""
    found = []
    acc = A["acc"]
    pairs = [B * b + Tp for B in range(b) for Tp in range(b)]
    def run_tail(q, tail):
        for a in tail:
            q = dstep(A, q, a)
        return q
    parent = {}
    dq = deque()
    for r0 in T.initial:
        key = (0, r0, 0, 0)  # (q, r, q', depth-flag: 0 = nothing read yet)
        parent[key] = None
        dq.append(key)
    while dq:
        key = dq.popleft()
        q, r, q1, started = key
        if started:
            # word ends here (even length)
            if q in acc:
                for tail in T.end(r):
                    if run_tail(q1, tail) not in acc:
                        found.append(rebuild(parent, key))
                        if len(found) >= limit: return found
        # middle letter (odd length, last)
        for m in range(b):
            if not started and m == 0:
                continue
            a = b * b + m
            if dstep(A, q, a) in acc:
                for tail in T.middle(r, m):
                    if run_tail(q1, tail) not in acc:
                        found.append(rebuild(parent, key) + [a])
                        if len(found) >= limit: return found
        for a in pairs:
            if not started and a % b == 0:  # leading digit must be nonzero
                continue
            q2 = dstep(A, q, a)
            if q2 == SINK:
                continue
            for r2, out in T.pair(r, a):
                q12 = dstep(A, q1, out)
                nk = (q2, r2, q12, 1)
                if nk not in parent:
                    parent[nk] = (key, a)
                    dq.append(nk)
    return found or None


def rebuild(parent, key):
    w = []
    while parent[key] is not None:
        key, a = parent[key]
        w.append(a)
    return w[::-1]


def learn(b, seed, npos=8, nmax=40, tlimit=3000, verbose=True, batch=30):
    T = Transducer(b)
    samples = Learner(b)
    d = to_digits(seed, b)
    for _ in range(npos):
        assert d != d[::-1], "seed trajectory hits a palindrome"
        samples.pos.append(fold(d, b))
        d = step_digits(d, b)
    n, it, t0 = 1, 0, time.time()
    L = IncLearner(b, n, samples)
    while n <= nmax and time.time() - t0 < tlimit:
        A = L.solve()
        it += 1
        if A is None:
            if verbose:
                print(f"  n={n}: UNSAT with {len(samples.pos)}+/{len(samples.neg)}-/{len(samples.imp)}=> samples "
                      f"({time.time() - t0:.0f}s)", flush=True)
            n += 1
            L = IncLearner(b, n, samples)
            continue
        w = check_palindromes(A, b)
        if w is not None:
            samples.neg.append(w); L.add_neg(w)
            continue
        ws = check_closure(A, T, b, limit=batch)
        if ws:
            for w in ws:
                v = fold(step_digits(unfold(w, b), b), b)
                samples.imp.append((w, v)); L.add_imp(w, v)
                if is_pal_word(v, b):
                    samples.neg.append(v); L.add_neg(v)
            continue
        if verbose:
            print(f"INVARIANT FOUND: {n} states, {it} SAT calls, {time.time() - t0:.1f}s, "
                  f"samples {len(samples.pos)}+/{len(samples.neg)}-/{len(samples.imp)}=>", flush=True)
        return A, samples
    if verbose:
        print(f"no invariant with <= {min(n, nmax)} states within limits ({it} SAT calls, {time.time() - t0:.0f}s)")
    return None, samples


if __name__ == "__main__":
    b, seed = int(sys.argv[1]), int(sys.argv[2])
    npos = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    nmax = int(sys.argv[4]) if len(sys.argv) > 4 else 40
    tl = int(sys.argv[5]) if len(sys.argv) > 5 else 3000
    A, L = learn(b, seed, npos, nmax, tl)
    if A:
        import json
        out = dict(base=b, seed=seed, n=A["n"], accept=sorted(A["acc"]),
                   delta=[[q, a, p] for (q, a), p in sorted(A["delta"].items())])
        fn = f"invariant_b{b}_{seed}.json"
        json.dump(out, open(fn, "w"))
        print("saved", fn)
