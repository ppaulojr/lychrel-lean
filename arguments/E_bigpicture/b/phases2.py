"""Like phases.py but with random structured seeds: W0 1^a W1 0^b W2 1^c W3 0^d W4 (random short words, random
block lengths 20..60), base 2.  usage: python3 -B phases2.py trials T seed"""
import random, sys
from phases import analyse
trials, T, seed = map(int, sys.argv[1:4])
rng = random.Random(seed)
hist = {}; best = None; ntr = 0; npal = 0
for t in range(trials):
    w = lambda: [rng.randrange(2) for _ in range(rng.randint(1, 8))]
    d = [1, 0] + w()
    nb = rng.randint(2, 4)
    for j in range(nb):
        d += [1 - (j % 2)] * rng.randint(20, 60) + w()
    phases, pal = analyse(d, T)
    if pal is not None: npal += 1
    tr = [p for p in phases if any(x > 0 for x in p[0][1]) and any(x < 0 for x in p[0][1])]
    ntr += bool(tr)
    hist[len(phases)] = hist.get(len(phases), 0) + 1
    score = (len(phases), len(tr))
    if best is None or score > best[0]: best = (score, d, phases, pal)
print(f"trials {trials}: palindrome {npal}, with transfer phase {ntr}, #phases histogram {dict(sorted(hist.items()))}")
score, d, phases, pal = best
print(f"richest: {score[0]} phases ({score[1]} transfer), palindrome {pal}; start: {''.join(map(str, d))}")
for key, a, b, cnt in phases:
    print(f"   ends at step {b} after {cnt} laps: {len(key[1])} long runs, per-lap change {list(key[1])}")
