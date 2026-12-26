"""Brute-force checks of the two structural lemmas used in the report.
(M) carry mirror: with c_0 = 0, c_{j+1} = [s_j + c_j >= 10], s_j = a_j + a_{n-1-j}:
    for every 0 <= i <= n-2:  c_{n-1-i} = c_{i+2}  unless s_{i+1} = 9.
(E) end dynamics: t = top + bottom digit, c = carry into the top position; overflow iff t + c >= 10;
    no overflow -> t' = 2t + c; overflow -> t' = t - 9 (t >= 10) or 10 (t = 9).
Checked for all 2 <= n-digit x < 10^6 and for 3000 random numbers of 20..400 digits."""
import random
def check(x):
    s = str(x); n = len(s); a = [int(ch) for ch in reversed(s)]
    if n < 2: return 0
    S = [a[j] + a[n - 1 - j] for j in range(n)]
    c = [0] * (n + 1)
    for j in range(n): c[j + 1] = 1 if S[j] + c[j] >= 10 else 0
    bad = 0
    for i in range(0, n - 1):
        if i + 2 <= n and S[i + 1] != 9 and c[n - 1 - i] != c[i + 2]: bad += 1
    y = x + int(s[::-1]); ys = str(y); t = a[n - 1] + a[0]; cc = c[n - 1]
    ov = len(ys) > n
    if ov != (t + cc >= 10): bad += 1
    t2 = int(ys[0]) + int(ys[-1])
    if not ov and t2 != 2 * t + cc: bad += 1
    if ov and t2 != (t - 9 if t >= 10 else 10): bad += 1
    return bad
tot = sum(check(x) for x in range(10, 10 ** 6))
random.seed(5)
tot2 = sum(check(random.randrange(10 ** (L - 1), 10 ** L)) for L in [random.randint(20, 400) for _ in range(3000)])
print("violations: x < 10^6:", tot, "; random large:", tot2)
