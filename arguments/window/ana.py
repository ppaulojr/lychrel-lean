import sys, math
def load(f):
    return [tuple(map(int, l.split())) for l in open(f)]
def summary(name, rows):
    N = len(rows)
    d0 = [r[3] for r in rows]; d1 = [r[4] for r in rows]; ov = [r[2] for r in rows]
    red = sum(1 for a, b in zip(d0, d1) if b < a)
    print("== %s: %d steps; window lowers the depth in %.2f%% of steps" % (name, N, 100.0 * red / N))
    mx = max(d0)
    print("   D:        " + " ".join("%7d" % D for D in range(1, mx + 1)))
    for lab, d in (("P(d0>=D)", d0), ("P(d1>=D)", d1)):
        print("   %s " % lab + " ".join("%7.4f" % (sum(1 for x in d if x >= D) / N) for D in range(1, mx + 1)))
    for lab, d in (("count d0>=D", d0), ("count d1>=D", d1)):
        print("   %s " % lab + " ".join("%7d" % sum(1 for x in d if x >= D) for D in range(1, mx + 1)))
    for o in (0, 1):
        idx = [i for i in range(N) if ov[i] == o]
        r = sum(1 for i in idx if d1[i] < d0[i])
        hi = [i for i in idx if d0[i] >= 6]
        rh = sum(1 for i in hi if d1[i] < d0[i])
        print("   step k %s: %d steps, lowered in %.2f%%; with d0>=6: %d steps, lowered in %d" % (
            "overflowed" if o else "no overflow", len(idx), 100.0 * r / max(1, len(idx)), len(hi), rh))
    for lab, d in (("d0", d0), ("d1", d1)):
        best = 0; rec = []
        for r_, x in zip(rows, d):
            if x > best: best = x; rec.append("%d@%d" % (x, r_[0]))
        print("   records %s: %s" % (lab, " ".join(rec)))
    big = [(r[0], r[3], r[4]) for r in rows if r[3] >= 10]
    print("   steps with d0>=10 (k, d0, d1):", big)
for f in sys.argv[1:]:
    summary(f, load(f))
