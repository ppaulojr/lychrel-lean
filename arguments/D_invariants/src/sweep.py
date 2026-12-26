import sys, json, time, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gfp as G
OUTF = "/home/claude/ideas/D_invariants/out/sweep_part2.jsonl"
done = set()
if os.path.exists(OUTF):
    for line in open(OUTF):
        d = json.loads(line); done.add(d['cfg'])
configs = []
for p in (1, 2, 3, 4, 6):
    for m in (2, 3, 5, 7, 11, 13):
        configs.append(('outer', p, 0, 0, m))
for p in (2, 3, 4, 6):
    for m in (2, 3, 7, 11):
        configs.append(('inner', p, 0, 0, m))
for p in (2, 3):
    for m in (2, 3, 7, 11):
        configs.append(('both', p, 0, 0, m))
for (pp, eo, ei) in ((1, 1, 0), (1, 0, 1), (1, 1, 1), (1, 2, 2), (2, 1, 1)):
    for m in (2, 3, 7, 11):
        configs.append(('outer', pp, eo, ei, m))
t0 = time.time(); budget = float(sys.argv[1]) if len(sys.argv) > 1 else 160
for cfg in configs:
    key = "%s_%d_O%dI%d_m%d" % cfg
    if key in done:
        continue
    if time.time() - t0 > budget:
        break
    kind, p, eo, ei, m = cfg
    with contextlib.redirect_stdout(io.StringIO()):
        info, U, sch = G.run(kind, p, eo, ei, m, 'img', True, per_class=1500, verbose=False)
    info['cfg'] = key; info['secs'] = round(time.time() - t0, 1)
    with open(OUTF, 'a') as f:
        f.write(json.dumps(info) + "\n")
left = sum(1 for c in configs if "%s_%d_O%dI%d_m%d" % c not in done) 
print("configs total", len(configs), "elapsed", round(time.time() - t0, 1))
