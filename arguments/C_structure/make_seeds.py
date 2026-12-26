import numpy as np
jobs = []
for size in (50, 200, 500, 2000):
    for r in range(12):
        rng = np.random.default_rng(1000 * size + r)
        d = rng.integers(0, 10, size); d[0] = rng.integers(1, 10)
        name = f"r{size}_{r:02d}"
        open(f"seeds/{name}.txt", "w").write("".join(map(str, d)) + "\n")
        jobs.append(name)
for s in (879, 1997, 7059, 9999, 10553, 10563, 10577, 10583, 10585, 10638, 10663, 10668):
    name = f"t{s}"; open(f"seeds/{name}.txt", "w").write(f"{s}\n"); jobs.append(name)
open("jobs.txt", "w").write("\n".join(jobs) + "\n")
print(len(jobs), "jobs")
