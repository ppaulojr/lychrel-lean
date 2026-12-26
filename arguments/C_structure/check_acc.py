import numpy as np, subprocess
from acc_layout import load_acc, M, NB
subprocess.run(['./tstat', '196', '3000', 'runs/chk', '1000', '2000', '10', '2000', '3001', '50'], check=True)
A = load_acc('runs/chk_acc.bin')
ref = [dict(nsteps=np.zeros(3,int), lev=np.zeros((3,M,10,10),int), nsamp=np.zeros(3,int), posbin=np.zeros((3,NB,10),int),
            blev=np.zeros((3,10,10),int), mlev=np.zeros((3,10,10),int), shist=np.zeros((3,19),int), ss=np.zeros((3,19,19),int),
            dd=np.zeros((3,10,10),int), adj=np.zeros((3,10,10),int), runs=np.zeros((3,32),int), carrybin=np.zeros((3,NB,2),int)) for _ in range(2)]
win = [(1000, 2000, 10), (2000, 3001, 50)]
x = 196; prevn = None; ovprev = 0
for k in range(3001):
    s = str(x); n = len(s); a = [int(ch) for ch in reversed(s)]; h = n // 2
    ov = int(prevn is not None and n > prevn); g = 0 if ov else (1 if ovprev else 2)
    for w, (wa, wb, ws) in enumerate(win):
        if not (wa <= k < wb): continue
        R = ref[w]; R['nsteps'][g] += 1
        for j in range(M): R['lev'][g, j, a[j], a[n-1-j]] += 1
        if (k - wa) % ws: continue
        R['nsamp'][g] += 1
        for i in range(n): R['posbin'][g, i*NB//n, a[i]] += 1
        lo, hi = M, h - M
        for i in range(lo, hi):
            R['blev'][g, a[i], a[n-1-i]] += 1; R['shist'][g, a[i]+a[n-1-i]] += 1
            if i + 1 < hi:
                R['ss'][g, a[i]+a[n-1-i], a[i+1]+a[n-2-i]] += 1
                R['dd'][g, (a[n-1-i]-a[i]) % 10, (a[n-2-i]-a[i+1]) % 10] += 1
        for i in range(max(M, h - M), h): R['mlev'][g, a[i], a[n-1-i]] += 1
        for i in range(n-1): R['adj'][g, a[i], a[i+1]] += 1
        run = 1
        for i in range(1, n+1):
            if i < n and a[i] == a[i-1]: run += 1
            else: R['runs'][g, min(run, 31)] += 1; run = 1
        c = 0
        for i in range(n):
            t = a[i] + a[n-1-i] + c; c = t // 10; R['carrybin'][g, i*NB//n, c] += 1
    prevn = n; ovprev = ov; x = x + int(s[::-1])
for w in range(2):
    for key in ref[w]:
        assert (A[w][key] == ref[w][key]).all(), (w, key)
    assert (A[w]['lowcnt'] == A[w]['lev'].sum(axis=3)).all() and (A[w]['highcnt'] == A[w]['lev'].sum(axis=2)).all()
print("acc tables agree with Python reference (both windows, all groups)")
