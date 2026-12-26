"""
Family utilities: parse famdfs output, build members, verify by plain reverse-and-add.

A family is  member(n) = X u^n Y v^n Z  (most significant first).
"""
import sys

SYM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"


def parse_sol(line):
    head, top, bot, itop, mid, ibot = line.split("|")
    _, b, K, delta, W, V0, u0 = head.split()
    b, K, delta, W, V0, u0 = map(int, (b, K, delta, W, V0, u0))
    ints = lambda s: [int(x) for x in s.split()]
    top, bot, itop, ibot = ints(top), ints(bot), ints(itop), ints(ibot)
    mid = [] if mid.strip() == "-" else ints(mid)
    X = top
    Y = itop + mid + ibot[::-1]
    Z = bot[::-1]
    return dict(b=b, K=K, delta=delta, X=X, u=u0, Y=Y, v=b - 1 - u0, Z=Z)


def parse_sol2(line):
    """SOL2 b K | L:d,d | B:d:delta | ...  (msb first)."""
    parts = [x.strip() for x in line.split("|")]
    _, b, K = parts[0].split()
    pieces = []
    for p in parts[1:]:
        if p.startswith("L:"):
            body = p[2:]
            pieces.append(("L", [int(x) for x in body.split(",")] if body else []))
        else:
            _, d, dl = p.split(":")
            pieces.append(("B", int(d), int(dl)))
    return dict(b=int(b), K=int(K), pieces=pieces, delta=1)


def member(f, n):
    if "pieces" in f:
        out = []
        for pc in f["pieces"]:
            out.extend(pc[1] if pc[0] == "L" else [pc[1]] * (pc[2] * n))
        return out
    return f["X"] + [f["u"]] * n + f["Y"] + [f["v"]] * n + f["Z"]


def step(d, b):
    n = len(d); out = []; c = 0
    for i in range(n - 1, -1, -1):
        t = d[i] + d[n - 1 - i] + c
        out.append(t % b); c = t // b
    if c:
        out.append(1)
    return out[::-1]


def iterate(d, b, k):
    for _ in range(k):
        d = step(d, b)
    return d


def check(f, n):
    """member(n) -> K steps -> member(n + delta), no palindrome on the way."""
    b, K = f["b"], f["K"]
    d = member(f, n)
    for _ in range(K):
        if d == d[::-1]:
            return False
        d = step(d, b)
    return d == member(f, n + f["delta"])


def min_n(f, upto=60):
    """Smallest n0 such that check holds for every n in [n0, upto]."""
    ok = [check(f, n) for n in range(upto + 1)]
    if not ok[-1]:
        return None
    n0 = upto
    while n0 > 0 and ok[n0 - 1]:
        n0 -= 1
    return n0


def show(d, b=None):
    out, i = [], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]:
            j += 1
        out.append(SYM[d[i]] * (j - i) if j - i < 6 else f"({SYM[d[i]]}^{j - i})")
        i = j
    return "".join(out)


def pattern(f):
    s = lambda ds: "".join(SYM[x] for x in ds)
    if "pieces" in f:
        return " ".join(s(pc[1]) if pc[0] == "L" else f"({SYM[pc[1]]}^{'' if pc[2] == 1 else pc[2]}n)"
                        for pc in f["pieces"] if pc[0] == "B" or pc[1])
    return f"{s(f['X'])} ({SYM[f['u']]}^n) {s(f['Y'])} ({SYM[f['v']]}^n) {s(f['Z'])}"


if __name__ == "__main__":
    for line in sys.stdin:
        if not line.startswith("SOL"):
            continue
        f = parse_sol2(line) if line.startswith("SOL2") else parse_sol(line)
        n0 = min_n(f)
        print(f"base {f['b']} K={f['K']} n0={n0} digits={len(member(f, 0))}+2n : {pattern(f)}")
