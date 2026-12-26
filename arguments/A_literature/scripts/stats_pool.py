# Pooled digit frequencies over the low halves of F^k(196), k = 80000..100000 step 1000,
# split by whether step k was an overflow step; and per-digit deviations.
import collections, sys
ov = {}
for line in open('/home/claude/ideas/A_literature/data/p_len.txt'):
    p = line.split(); ov[int(p[0])] = int(p[2])
tot = {0: collections.Counter(), 1: collections.Counter()}
for k in range(80000, 100001, 1000):
    d = open('/home/claude/ideas/A_literature/data/p_k%d.txt' % k).read().strip()
    h = d[len(d) - len(d) // 2:]
    tot[ov[k]].update(h)
for o in (0, 1):
    c = tot[o]; N = sum(c.values()); e = N / 10
    chi = sum((c[str(i)] - e) ** 2 / e for i in range(10))
    print("overflow=%d iterates pooled, half-digits=%d chi2(9df)=%.1f" % (o, N, chi))
    print("  freq:", " ".join("%d:%.4f" % (i, c[str(i)] / N) for i in range(10)))
