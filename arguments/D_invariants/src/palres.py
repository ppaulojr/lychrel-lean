"""Residues of palindromes mod m (part 1).

I_n(m) = residues mod m of length-n digit palindromes with leading zeros allowed,
R_n(m) = residues mod m of genuine n-digit palindromes (leading digit 1..9).
Predicted (Theorem 1):  for n large,
   R_n(m) = { r : (10 | m  =>  r mod 10 != 0)  and  (11 | m and n even  =>  r mod 11 == 0) }.
Induction (see report): if I_n and I_{n+1} are 'full' (all of Z/m, or 11Z/m for even length when 11 | m),
then I_{n'} is full and R_{n'} equals the prediction for every n' >= n+2.
We compute, for each m <= M, n0(m) = smallest n with I_n, I_{n+1} full, check R_n = prediction for n0..n0+1+2,
and record the largest n0.
"""
import sys, json

def rot(S, s, m, mask):
    s %= m
    if s == 0:
        return S
    return ((S << s) | (S >> (m - s))) & mask

def addset(S, u, m, mask, digits):
    T = 0
    for a in digits:
        T |= rot(S, a * u, m, mask)
    return T

def I_set(n, m, mask, first=range(10)):
    """residues of length-n digit palindromes; digits of the outermost level taken from `first`"""
    h = n // 2
    S = 1
    if n == 1:
        return addset(S, 1, m, mask, first)
    for i in range(h):
        u = (pow(10, i, m) + pow(10, n - 1 - i, m)) % m
        S = addset(S, u, m, mask, first if i == 0 else range(10))
    if n % 2:
        S = addset(S, pow(10, h, m), m, mask, range(10))
    return S

def R_set(n, m, mask):
    return I_set(n, m, mask, first=range(1, 10))

def full_I(n, m):
    if n % 2 == 0 and m % 11 == 0:
        return sum(1 << r for r in range(0, m, 11))
    return (1 << m) - 1

def pred_R(n, m):
    S = 0
    for r in range(m):
        if m % 10 == 0 and r % 10 == 0:
            continue
        if m % 11 == 0 and n % 2 == 0 and r % 11 != 0:
            continue
        S |= 1 << r
    return S

if __name__ == "__main__":
    M = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    worst = (0, None)
    res = {}
    for m in range(1, M + 1):
        mask = (1 << m) - 1
        I = {}
        n = 1
        while True:
            for nn in (n, n + 1):
                if nn not in I:
                    I[nn] = I_set(nn, m, mask)
            if I[n] == full_I(n, m) and I[n + 1] == full_I(n + 1, m):
                break
            n += 1
            if n > 80:
                raise SystemExit(f"m={m}: not full by n=80")
        n0 = n
        # direct check of R for n0+2 .. n0+5 (covered by the induction, checked anyway)
        for nn in range(n0 + 2, n0 + 6):
            assert R_set(nn, m, mask) == pred_R(nn, m), (m, nn)
        # smallest n from which R_n == prediction for all n up to n0+5
        nr = n0 + 2
        while nr > 1 and R_set(nr - 1, m, mask) == pred_R(nr - 1, m):
            nr -= 1
        res[m] = (n0, nr)
        if n0 > worst[0]:
            worst = (n0, m)
    json.dump(res, open(f"/home/claude/ideas/D_invariants/out/palres_n0_M{M}.json", "w"))
    mx = max(v[1] for v in res.values())
    print(f"m <= {M}: I_n, I_(n+1) full from n0(m) <= {worst[0]} (worst m = {worst[1]});"
          f" R_n(m) = prediction for all n >= {mx} (all m <= {M}); verified directly for n up to n0+5")
    bad = [m for m, v in res.items() if v[1] > 13]
    print("m with R_n = prediction only from n > 13:", bad[:50], len(bad))
