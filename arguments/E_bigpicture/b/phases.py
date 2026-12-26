"""Search base-2 trajectories for multi-stage 'counter-like' behaviour.
Start: Sprague family member X 1^n Y 0^n Z (n = 60) with r random digit flips; iterate T steps; every lap (4 steps)
record the long runs (>= 6).  A 'linear phase' = maximal stretch of >= 3 consecutive laps with the same run shape
and the same per-lap change vector.  'Transfer phase' = a linear phase whose change vector has entries of both signs
(some block shrinks while another grows).  Prints a summary and the richest trajectory (most linear phases).
usage: python3 -B phases.py trials T seed"""
import random, sys
from family import parse_sol, member, step

def runs(d, minrun=6):
    out, i, word = [], 0, []
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]:
            j += 1
        if j - i >= minrun:
            out.append(("".join(map(str, word)), d[i], j - i)); word = []
        else:
            word += d[i:j]
        i = j
    return out, "".join(map(str, word))

def analyse(d, T):
    laps, pal = [], None
    for k in range(1, T + 1):
        if d == d[::-1]:
            pal = k - 1; break
        d = step(d, 2)
        if k % 4 == 0:
            r, tail = runs(d)
            laps.append((tuple((w, g) for w, g, _ in r) + (tail,), [L for _, _, L in r], k))
    phases = []          # (start_step, end_step, delta)
    cur = None
    for i in range(1, len(laps)):
        s0, l0, _ = laps[i - 1]; s1, l1, k1 = laps[i]
        key = (s1, tuple(a - b for a, b in zip(l1, l0))) if s0 == s1 else None
        if key is not None and cur is not None and cur[0] == key:
            cur[2] = k1; cur[3] += 1
        else:
            if cur is not None and cur[3] >= 3: phases.append(cur)
            cur = [key, k1, k1, 1] if key is not None else None
    if cur is not None and cur[3] >= 3: phases.append(cur)
    return phases, pal

if __name__ == "__main__":
    trials, T, seed = map(int, sys.argv[1:4])
    rng = random.Random(seed)
    f = parse_sol(open("families.txt").readlines()[4])
    n = 60; base = member(f, n)
    best = None; stats = {"pal": 0, "transfer": 0, "multi": 0}
    hist = {}
    for t in range(trials):
        d = list(base)
        r = rng.randint(1, 4)
        for _ in range(r):
            i = rng.randrange(2, len(d) - 2); d[i] ^= 1
        phases, pal = analyse(d, T)
        if pal is not None: stats["pal"] += 1
        tr = [p for p in phases if any(x > 0 for x in p[0][1]) and any(x < 0 for x in p[0][1])]
        if tr: stats["transfer"] += 1
        if len(phases) >= 3: stats["multi"] += 1
        hist[len(phases)] = hist.get(len(phases), 0) + 1
        score = (len(tr), len(phases))
        if best is None or score > best[0]:
            best = (score, d, phases, pal)
    print(f"trials {trials}, T {T}: palindrome {stats['pal']}, with a transfer phase {stats['transfer']}, "
          f">= 3 linear phases {stats['multi']}; histogram of #phases {dict(sorted(hist.items()))}")
    score, d, phases, pal = best
    print(f"richest: {score[0]} transfer phases, {score[1]} phases, palindrome {pal}")
    print("start:", "".join(map(str, d)))
    for key, a, b, cnt in phases:
        print(f"   steps {a - 4 * (cnt - 1) - 4}..{b}: {len(key[1])} long runs, per-lap change {list(key[1])}")
