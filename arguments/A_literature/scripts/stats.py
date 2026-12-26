# Digit frequencies and pair-sum distribution of F^k(196), k = 10^4, 10^5 (shared validated data).
import sys, collections
for k in (10000, 100000):
    d = open('/home/claude/ideas/common/x196_k%d.txt' % k).read().strip()
    n = len(d)
    cnt = collections.Counter(d)
    exp = n / 10
    chi = sum((cnt[str(i)] - exp) ** 2 / exp for i in range(10))
    s = collections.Counter(int(d[i]) + int(d[n - 1 - i]) for i in range(n // 2))
    m = n // 2
    le9 = sum(v for t, v in s.items() if t <= 9) / m
    print("k=%d digits=%d chi2(9 df) digit freq=%.1f" % (k, n, chi))
    print("  pair sums (fraction):", " ".join("%d:%.3f" % (t, s[t] / m) for t in range(19)))
    print("  fraction of pair sums <= 9: %.4f ; mode = %d" % (le9, max(s, key=s.get)))
