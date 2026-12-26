# Per-iterate check: is the excess of digits 0 and 9 consistent across the 21 iterates?
import collections
up0 = up9 = 0; f0s = []; f9s = []; f1s = []
for k in range(80000, 100001, 1000):
    d = open('/home/claude/ideas/A_literature/data/p_k%d.txt' % k).read().strip()
    h = d[len(d) - len(d) // 2:]; c = collections.Counter(h); N = len(h)
    f0s.append(c['0'] / N); f9s.append(c['9'] / N); f1s.append(c['1'] / N)
    up0 += c['0'] / N > 0.1; up9 += c['9'] / N > 0.1
print("iterates with freq(0)>0.1: %d/21, freq(9)>0.1: %d/21" % (up0, up9))
print("mean f0=%.4f f9=%.4f f1=%.4f; min f0=%.4f min f9=%.4f" % (sum(f0s)/21, sum(f9s)/21, sum(f1s)/21, min(f0s), min(f9s)))
