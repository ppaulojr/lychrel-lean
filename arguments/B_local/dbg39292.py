import sys
def F(d):
    n, c, out = len(d), 0, []
    for i in range(n):
        t = d[i] + d[n-1-i] + c; out.append(t % 10); c = t // 10
    if c: out.append(1)
    return out
def load(p): return [int(ch) for ch in reversed(open(p).read().strip())]
x0 = load("ra_dump2/x196_k39291.txt"); x1 = load("ra_dump2/x196_k39292.txt")
n = len(x1); L = (n+1)//2
D = 12
print("n_{k-1} =", len(x0), " n_k =", n)
# pair sums of x_k in the view and just outside
print("x_k outer levels s:", [x1[i]+x1[n-1-i] for i in range(16)])
print("x_k inner levels s (from middle out):", [x1[L-1-t]+x1[n-1-(L-1-t)] for t in range(16)])
n0 = len(x0); L0 = (n0+1)//2
print("x_{k-1} outer s:", [x0[i]+x0[n0-1-i] for i in range(16)])
print("x_{k-1} inner s:", [x0[L0-1-t]+x0[n0-1-(L0-1-t)] for t in range(16)])
