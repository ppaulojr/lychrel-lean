"""Brute-force check of win.c's window test on small numbers.

For each case (xprev, D) it enumerates every z0 that has the same depth-D view as
xprev (all pair sums 0..18 at the hidden levels), computes z1 = F(z0) and
F(z1) directly with integers, and records whether some z1 has the same view as
F(xprev) and makes F(z1) a palindrome without overflow (mode A) or with it
(mode B).  Then it compares with `win test`.
"""
import itertools
import random
import subprocess
import sys


def F(x):
    return x + int(str(x)[::-1])


def view(x, D):
    s = str(x)
    n = len(s)
    a = [int(c) for c in reversed(s)]
    L = n // 2
    lam = L + n % 2
    v = [n]
    for j in range(L):
        if j < D or j >= lam - D:
            v.append((j, a[j] + a[n - 1 - j]))
    if n % 2:
        v.append(("mid", a[L]))
    return v


def free_levels(n0, D):
    L0 = n0 // 2
    lam0 = L0 + n0 % 2
    return [j for j in range(L0) if not (j < D or j >= lam0 - D)]


def exists_bf(xp, D):
    s = str(xp)
    n0 = len(s)
    a = [int(c) for c in reversed(s)]
    vk = view(F(xp), D)
    free = free_levels(n0, D)
    found = [0, 0]
    for sig in itertools.product(range(19), repeat=len(free)):
        b = a[:]
        for j, sg in zip(free, sig):
            lo = min(sg, 9)
            b[j] = lo
            b[n0 - 1 - j] = sg - lo
        z0 = int("".join(str(d) for d in reversed(b)))
        z1 = F(z0)
        if view(z1, D) != vk:
            continue
        t = str(F(z1))
        if t == t[::-1]:
            found[1 if len(t) > len(str(z1)) else 0] = 1
            if found == [1, 1]:
                break
    return found


def main():
    random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
    cases = []
    while len(cases) < 1200:
        n0 = random.randint(4, 12)
        D = random.randint(1, 4)
        if len(free_levels(n0, D)) > 3:
            continue
        xp = random.randint(10 ** (n0 - 1), 10 ** n0 - 1)
        if len(cases) % 2 == 0:
            # half the cases: F(xprev) starts a possible overflow palindrome (pair sum 0 is 11)
            y = str(F(xp))
            if int(y[0]) + int(y[-1]) != 11:
                continue
        cases.append((xp, D))
    inp = "".join("%d %d\n" % c for c in cases)
    out = subprocess.run(["./win", "test"], input=inp, capture_output=True, text=True).stdout.split("\n")
    bad = 0
    tally = {}
    for (xp, D), line in zip(cases, out):
        got = [int(t) for t in line.split()]
        want = exists_bf(xp, D)
        key = (tuple(want), len(free_levels(len(str(xp)), D)) > 0, len(str(F(xp))) - len(str(xp)))
        tally[key] = tally.get(key, 0) + 1
        if got != want:
            bad += 1
            if bad <= 10:
                print("MISMATCH", xp, D, "win", got, "brute", want)
    print("cases", len(cases), "mismatches", bad)
    print("coverage (existsA, existsB), has hidden levels, first step overflow -> count:")
    for k in sorted(tally):
        print("  ", k, tally[k])


if __name__ == "__main__":
    main()
