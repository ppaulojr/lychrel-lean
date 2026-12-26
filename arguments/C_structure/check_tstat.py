# Cross-check tstat's per-step records against an independent Python implementation (k <= 1500)
import numpy as np, sys
ts = np.fromfile('runs/x196_ts.bin', dtype=np.int32).reshape(-1, 16)
L = np.loadtxt('../common/x196_len.txt', dtype=np.int64)
assert len(ts) == 100001, len(ts)
assert (ts[:, 0] == L[:, 1]).all() and (ts[:, 1] == L[:, 2]).all(), "len/ov mismatch"
print("length & overflow columns match x196_len.txt for k=0..100000; overflow frac (k=1..1e5):", ts[1:, 1].mean())
x = 196
for k in range(1501):
    s = str(x); n = len(s); a = [int(ch) for ch in reversed(s)]
    h = n // 2; nlev = (n + 1) // 2
    sums = [a[i] + a[n-1-i] for i in range(nlev)]   # middle sum = 2*a[h] if odd
    B = sum(1 for i in range(h) if sums[i] >= 10); N9 = sum(1 for i in range(h) if sums[i] == 9)
    D = next((i for i in range(nlev) if sums[i] >= 10), nlev)
    R = 0; run = 0
    for i in range(nlev):
        if sums[i] <= 9: run += 1; R = max(R, run)
        else: run = 0
    e = [(a[n-1-i] - a[i]) % 10 for i in range(h)]
    y = x + int(s[::-1]); ys = str(y)
    # carries: count positions with carry out
    c = 0; C = 0
    for i in range(n):
        t = a[i] + a[n-1-i] + c; c = t // 10; C += c
    rec = [n, None, B, N9, a[h] if n % 2 else -1, D, R, e.count(0), e.count(1), e.count(9), a[n-1], a[0], a[n-2] if n > 1 else -1, a[1] if n > 1 else -1, C, int(ys == ys[::-1])]
    got = ts[k].tolist()
    for j in range(16):
        if j == 1: continue
        assert got[j] == rec[j], (k, j, got[j], rec[j])
    x = y
print("all 16 columns agree with the Python reference for k = 0..1500")
