"""Part 3: (a) palindromic outer/inner depth of the 196 iterates; (b) depth-D 'view' invariants:
nondeterministic dynamics of the outer D levels (free carry bit from inside); does every view reach a palindromic view?"""
import numpy as np, json
st = np.loadtxt("/home/claude/ideas/D_invariants/out/x196_stats.txt", dtype=np.int64)
k, n, ovf, pal, units, top, od, idp, ncf = st.T
res = {}
for lo in (1000, 50000):
    sel = k >= lo
    res[f"k>={lo}"] = dict(max_outer=int(od[sel].max()), argmax_outer=int(k[sel][od[sel].argmax()]),
                           max_inner=int(idp[sel].max()), argmax_inner=int(k[sel][idp[sel].argmax()]),
                           max_min_both=int(np.minimum(od, idp)[sel].max()))
sel = k >= 1000
prev_ovf = ovf  # flag of the step that produced x_k
for f in (0, 1):
    s2 = sel & (prev_ovf == f)
    res[f"P(outer depth>=D | produced with ovf={f}) D=1..6"] = [round(float((od[s2] >= D).mean()), 4) for D in range(1, 7)]
    res[f"P(inner depth>=D | ovf={f}) D=1..6"] = [round(float((idp[s2] >= D).mean()), 4) for D in range(1, 7)]
print(json.dumps(res))

def view_dyn(D):
    axes = [np.arange(10)] * D + [np.arange(1, 10)] + [np.arange(10)] * (D - 1)
    grids = np.meshgrid(*axes, indexing='ij')
    b = np.stack([g.ravel() for g in grids[:D]], axis=1); t = np.stack([g.ravel() for g in grids[D:]], axis=1)
    N = len(b)
    def code(bb, tt):
        idx = np.zeros(len(bb), dtype=np.int64)
        for i in range(D): idx = idx * 10 + bb[:, i]
        idx = idx * 9 + (tt[:, 0] - 1)
        for i in range(1, D): idx = idx * 10 + tt[:, i]
        return idx
    assert np.array_equal(code(b, t), np.arange(N))
    s = b + t; succ = []
    for beta in (0, 1):
        c = np.zeros(N, dtype=np.int64); B = np.zeros((N, D), dtype=np.int64)
        for i in range(D):
            v = s[:, i] + c; B[:, i] = v % 10; c = v // 10
        g = np.full(N, beta, dtype=np.int64); T = np.zeros((N, D), dtype=np.int64)
        for i in range(D - 1, -1, -1):
            v = s[:, i] + g; T[:, i] = v % 10; g = v // 10
        ov = g == 1; nt = T.copy()
        nt[ov, 0] = 1
        if D > 1:
            nt[ov, 1:] = T[ov, :-1]
        assert (nt[:, 0] >= 1).all()
        succ.append(code(B, nt))
    palv = np.all(b == t, axis=1)
    reach = palv.copy(); steps = 0
    while True:
        new = reach | reach[succ[0]] | reach[succ[1]]
        if np.array_equal(new, reach): break
        reach = new; steps += 1
    # also: views from which EVERY bit sequence avoids palindromic views forever (the largest closed pal-free set)
    safe = ~palv
    while True:
        new = safe & safe[succ[0]] & safe[succ[1]]
        if np.array_equal(new, safe): break
        safe = new
    return dict(D=D, views=int(N), palindromic=int(palv.sum()), can_reach_pal=int(reach.sum()),
                max_steps=steps, largest_closed_palfree_set=int(safe.sum()))
for D in (1, 2, 3):
    print(json.dumps(view_dyn(D)), flush=True)
