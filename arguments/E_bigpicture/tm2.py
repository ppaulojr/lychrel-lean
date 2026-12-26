"""Exact transfer-matrix rates for P(F^2(X) is a palindrome via a carry-free F(X)), X uniform on n-digit numbers.
Two channels: (no-overflow) y = F(X) has length n; (overflow) y = F(X) has length n+1 and pairs y_i with y_{n-i}.
Both are computed (i) as exact counts for small n by dynamic programming over x's levels (outside in) with
guessed high carries, checked against brute force for n <= 7, and (ii) as the spectral radius of the bulk
transfer matrix (per level, normalised by 100 pairs per level).
Overflow palindromes of F(y) (pair sums in {0,11}) are not included (they are a separate, far rarer channel)."""
import itertools, sys
import numpy as np

mult = [min(s + 1, 19 - s) for s in range(19)]

def F(x):
    return x + int(str(x)[::-1])

def is_cf(y):
    d = str(y); m = len(d)
    if any(int(d[i]) + int(d[m - 1 - i]) > 9 for i in range(m // 2)):
        return False
    return not (m % 2 and 2 * int(d[m // 2]) > 9)

def brute(n):
    lo, hi = 10 ** (n - 1), 10 ** n
    c1 = c2 = 0
    for x in range(lo, hi):
        y = F(x)
        if is_cf(y):
            if len(str(y)) == n: c1 += 1
            else: c2 += 1
    return c1, c2

def dp_count(n, chan):
    """Exact count of n-digit x with F(x) carry-free; chan 1: F(x) no overflow, chan 2: F(x) overflows."""
    h = n // 2; odd = n % 2
    # state: (c_low_in, g = required carry OUT of this level's high position, r = previous level's pair sum or None)
    states = {(0, 0 if chan == 1 else 1, None): 1}
    for i in range(h):
        new = {}
        for (c, g, r), w in states.items():
            for s in range(19):
                ms = mult[s] - (1 if (i == 0 and s <= 9) else 0)     # leading digit a_{n-1} >= 1
                if ms <= 0: continue
                for cin_hi in (0, 1):                                    # guessed carry into this level's high position
                    if (s + cin_hi) // 10 != g: continue
                    ylo = (s + c) % 10
                    if chan == 1:
                        yhi = (s + cin_hi) % 10
                        if ylo + yhi > 9: continue
                        key = ((s + c) // 10, cin_hi, None)
                    else:
                        yhi = 1 if i == 0 else (r + g) % 10              # level i of y: (y_i, y_{n-i}); y_n = 1
                        if ylo + yhi > 9: continue
                        key = ((s + c) // 10, cin_hi, s)
                    new[key] = new.get(key, 0) + w * ms
        states = new
    total = 0
    for (c, g, r), w in states.items():
        if not odd:
            if g != c: continue
            if chan == 2:                                  # middle digit of y (length 2h+1): y_h = (s_{h-1} + c_h) % 10 <= 4
                if (r + c) % 10 > 4: continue
            total += w
        else:
            for a in range(10):
                if (2 * a + c) // 10 != g: continue
                ymid = (2 * a + c) % 10
                if chan == 1:
                    if ymid > 4: continue                  # y has odd length n: middle digit <= 4
                else:
                    yh1 = (r + g) % 10                     # y length 2h+2: innermost level (y_h, y_{h+1})
                    if ymid + yh1 > 9: continue
                total += w
    return total

for n in range(2, 8):
    b = brute(n)
    d = (dp_count(n, 1), dp_count(n, 2))
    print(f"n={n}: brute (no-ovf, ovf) = {b}, DP = {d}", "OK" if b == d else "MISMATCH")

def bulk_matrix(chan):
    idx = {}
    if chan == 1:
        for c in (0, 1):
            for g in (0, 1): idx[(c, g)] = len(idx)
    else:
        for c in (0, 1):
            for g in (0, 1):
                for r in range(19): idx[(c, g, r)] = len(idx)
    M = np.zeros((len(idx), len(idx)))
    for st, j in idx.items():
        c, g = st[0], st[1]
        for s in range(19):
            for cin_hi in (0, 1):
                if (s + cin_hi) // 10 != g: continue
                ylo = (s + c) % 10
                if chan == 1:
                    yhi = (s + cin_hi) % 10; key = ((s + c) // 10, cin_hi)
                else:
                    yhi = (st[2] + g) % 10; key = ((s + c) // 10, cin_hi, s)
                if ylo + yhi > 9: continue
                M[idx[key], j] += mult[s] / 100.0
    return max(abs(np.linalg.eigvals(M)))

r1, r2 = bulk_matrix(1), bulk_matrix(2)
print(f"bulk rate per level: no-overflow channel {r1:.6f}, overflow channel {r2:.6f}")
print(f"per digit: {r1 ** 0.5:.6f}, {r2 ** 0.5:.6f}")
# idealised chain model: digits u_j iid uniform, constraint u_j + u_{j-1} <= 9
T = np.array([[1.0 if a + b <= 9 else 0.0 for b in range(10)] for a in range(10)]) / 10
print(f"idealised chain constraint u_j + u_(j-1) <= 9 (iid uniform digits): rate {max(abs(np.linalg.eigvals(T))):.6f}")
for n in (20, 30, 40, 50, 60):
    tot = 9 * 10 ** (n - 1)
    p1, p2 = dp_count(n, 1) / tot, dp_count(n, 2) / tot
    print(f"n={n}: P(F(X) carry-free, no ovf) = {p1:.4e}  (ovf) = {p2:.4e}   ratio to n-2: ", end="")
    q1, q2 = dp_count(n - 2, 1) / (tot / 100), dp_count(n - 2, 2) / (tot / 100)
    print(f"{p1 / q1:.5f} {p2 / q2:.5f}")
