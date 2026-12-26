# Which early Lychrel candidates (MathWorld 196-Algorithm list) join 196's trajectory, and when.
def F(x): return x + int(str(x)[::-1])
traj = {}
x = 196
for k in range(60):
    traj.setdefault(x, k); x = F(x)
for s in [295, 394, 493, 592, 689, 691, 788, 790, 879, 887, 1997, 7059]:
    y = s; hit = None
    for j in range(60):
        if y in traj: hit = (j, traj[y]); break
        y = F(y)
    print(s, "joins 196 trajectory" if hit else "no join within 60 steps",
          ("after %d step(s), at F^%d(196)=%d" % (hit[0], hit[1], y)) if hit else "")
