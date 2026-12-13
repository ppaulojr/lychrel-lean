"""Run a published Seal family through our own reverse-and-add and print skeletons."""
import sys
SYM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
def parse(s): return [SYM.index(c) for c in s]
def step(d, b):  # d msb-first
    n = len(d); out = []; c = 0
    for i in range(n - 1, -1, -1):
        s = d[i] + d[n - 1 - i] + c
        out.append(s % b); c = s // b
    if c: out.append(1)
    return out[::-1]
def rle(d):
    r = []
    for x in d:
        if r and r[-1][0] == x: r[-1][1] += 1
        else: r.append([x, 1])
    return r
def show(d, long=20):
    return " ".join(f"{SYM[x]}^{l}" if l >= long else SYM[x] * l for x, l in rle(d))
if __name__ == "__main__":
    b = int(sys.argv[1]); X, B1, Y, B2, Z = sys.argv[2:7]; n = int(sys.argv[7]); steps = int(sys.argv[8])
    d = parse(X) + [SYM.index(B1)] * n + parse(Y) + [SYM.index(B2)] * n + parse(Z)
    for i in range(steps + 1):
        print(i, len(d), d == d[::-1], show(d))
        d = step(d, b)
