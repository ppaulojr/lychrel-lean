"""Independent check (pure Python, separate from the C search code) of a windowed fooling witness.

usage: python3 check_witness.py <witness file> <k> <T> <D> <dir with ra dumps x196_k<j>.txt>

Checks that the orbit segment z_0, z_1 = F(z_0), ..., z_T has the same depth-D views as the real
iterates x_{k-T}, ..., x_k (same length; same digits on the outer D levels and the inner D levels),
that z_0 differs from x_{k-T}, and that F(z_T) is a palindrome.  Also recomputes d_no(x_k) and checks
that the depth-D view of x_k has no level with pair sum >= 10.
"""
import sys

def F(d):            # d: list of digits, d[0] = units
    n, c, out = len(d), 0, []
    for i in range(n):
        t = d[i] + d[n - 1 - i] + c
        out.append(t % 10); c = t // 10
    if c: out.append(1)
    return out

def view(d, D):
    n = len(d); L = (n + 1) // 2
    lev = sorted(set(list(range(min(D, L))) + list(range(max(0, L - D), L))))
    return (n, tuple((d[i], d[n - 1 - i]) for i in lev))

def load(path):
    s = open(path).read().strip()
    return [int(ch) for ch in reversed(s)]

wf, k, T, D, dumpdir = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
z = load(wf)
xs = [load(f"{dumpdir}/x196_k{k - T + j}.txt") for j in range(T + 1)]
assert all(len(F(xs[j])) == len(xs[j + 1]) and F(xs[j]) == xs[j + 1] for j in range(T)), "dumps are not consecutive iterates"
ok = True
print("z_0 differs from x_{k-T}:", z != xs[0], "; number of differing digits:", sum(a != b for a, b in zip(z, xs[0])))
for j in range(T + 1):
    if view(z, D) != view(xs[j], D):
        print("view mismatch at j =", j); ok = False; break
    if j < T: z = F(z)
y = F(z)
pal = y == y[::-1]
xk = xs[T]; n = len(xk); L = (n + 1) // 2
dno = min(min(i + 1, L - i) for i in range(L) if xk[i] + xk[n - 1 - i] >= 10)
print(f"k={k} T={T} D={D}: views equal for all j: {ok}; F(z_T) palindrome: {pal} (length {len(y)}, overflow {len(y) > len(z)}); d_no(x_k) = {dno}")
print("VERIFIED" if ok and pal and dno > D else "NOT VERIFIED")
