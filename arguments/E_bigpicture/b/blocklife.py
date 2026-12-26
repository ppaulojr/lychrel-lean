"""Block persistence test: X u^a Y v^a Z with random short words X, Y, Z and u + v = b - 1, in base b.
For each random configuration, iterate up to T steps and record the longest run of equal digits over time.
Reports, per base: fraction of configurations reaching a palindrome, and the distribution of the step at which
the longest run first drops below a/3 ("block death"), plus how many still have a run >= a at the end
(blocks that survive/grow).  usage: python3 -B blocklife.py base a T trials seed"""
import random, sys
from family import step

def longest_run(d):
    best = cur = 1
    for i in range(1, len(d)):
        cur = cur + 1 if d[i] == d[i - 1] else 1
        if cur > best: best = cur
    return best

def trial(b, a, T, rng):
    u = rng.randrange(b); v = b - 1 - u
    w = lambda: [rng.randrange(b) for _ in range(rng.randint(2, 6))]
    X = [rng.randrange(1, b)] + w(); Y = w(); Z = w()
    d = X + [u] * a + Y + [v] * a + Z
    death = None
    for k in range(1, T + 1):
        if d == d[::-1]:
            return ("pal", k - 1, longest_run(d))
        d = step(d, b)
        L = longest_run(d)
        if death is None and L < a // 3:
            death = k
    return ("dead" if death else "alive", death, longest_run(d))

if __name__ == "__main__":
    b, a, T, N, seed = map(int, sys.argv[1:6])
    rng = random.Random(seed)
    res = [trial(b, a, T, rng) for _ in range(N)]
    pal = [r for r in res if r[0] == "pal"]
    dead = [r for r in res if r[0] == "dead"]
    alive = [r for r in res if r[0] == "alive"]
    print(f"base {b}, a={a}, T={T}, trials={N}: palindrome {len(pal)} (steps {sorted(r[1] for r in pal)[:12]}), "
          f"blocks died {len(dead)}, blocks alive at T {len(alive)}")
    if dead:
        ds = sorted(r[1] for r in dead)
        print(f"   death step quartiles: {ds[len(ds) // 4]}, {ds[len(ds) // 2]}, {ds[3 * len(ds) // 4]}, max {ds[-1]}")
    if alive:
        print(f"   longest run at T among survivors: {sorted(r[2] for r in alive)}")
