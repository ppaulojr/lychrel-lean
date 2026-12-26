# Digit-frequency chi-square on the low half only (mirror digits are correlated by L2).
import collections
ov = {}
for line in open('/home/claude/ideas/common/x196_len.txt'):
    p = line.split()
    if p[0] in ('1000', '10000', '100000'): ov[int(p[0])] = p[2]
for k in (1000, 10000, 100000):
    d = open('/home/claude/ideas/common/x196_k%d.txt' % k).read().strip()
    n = len(d); h = d[n - n // 2:]          # low-order half (units side)
    c = collections.Counter(h); e = len(h) / 10
    chi = sum((c[str(i)] - e) ** 2 / e for i in range(10))
    print("k=%d n=%d overflow_at_step_k=%s half-length=%d chi2(9df)=%.1f" % (k, n, ov.get(k), len(h), chi))
