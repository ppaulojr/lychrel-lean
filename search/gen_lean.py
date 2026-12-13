"""
Generate a Lean 4 proof that every member of a self-reproducing family is a Lychrel number.

    python3 gen_lean.py <SOL line file> <index> <ModuleName>

The family member(n) = X u^n Y v^n Z (msb first) satisfies, for n >= n0,
    member(n) --K steps--> member(n + 1)
We parametrise n = N + t (t >= 0) and describe each phase j = 0..K-1 (the j-th iterate) as a
list of segments, least significant digit first: literal digit lists and `replicate t d`.
Everything is re-checked here by plain reverse-and-add before any Lean is written:
  * each phase pattern equals the actual iterate for t = 0..6 (values are polynomials of
    degree <= 2 in b^t, so agreement on 3+ points already pins the identity down),
  * each phase is distinguishable from its reverse on a fixed prefix (non-palindrome).
"""
from pathlib import Path
import sys
from family import parse_sol, parse_sol2, member, step, min_n, pattern, SYM


def runs_lsb(d):
    """d msb-first -> list of [digit, length] least significant first."""
    r = []
    for x in reversed(d):
        if r and r[-1][0] == x:
            r[-1][1] += 1
        else:
            r.append([x, 1])
    return r


def phase_runs(f, N, j, probes=4):
    """Runs of the j-th iterate as (digit, length at t=0, growth per t), or None if unstable."""
    seqs = []
    for i in range(probes):
        d = member(f, N + i)
        for _ in range(j):
            d = step(d, f["b"])
        seqs.append(runs_lsb(d))
    if len({len(s) for s in seqs}) != 1:
        return None
    out = []
    for r in range(len(seqs[0])):
        digs = {s[r][0] for s in seqs}
        if len(digs) != 1:
            return None
        lens = [s[r][1] for s in seqs]
        c = lens[1] - lens[0]
        if c < 0 or any(lens[i + 1] - lens[i] != c for i in range(probes - 1)):
            return None
        out.append((seqs[0][r][0], lens[0], c))
    return out


def segments(runs):
    """Runs -> segments. Lowest growing run: literal part first; others: replicate first."""
    grow = [i for i, (_, _, c) in enumerate(runs) if c > 0]
    first = grow[0] if grow else None
    segs = []
    def lit(ds):
        if not ds: return
        if segs and segs[-1][0] == "lit": segs[-1][1].extend(ds)
        else: segs.append(["lit", list(ds)])
    for i, (d, a, c) in enumerate(runs):
        if c == 0:
            lit([d] * a)
        elif i == first:
            lit([d] * a)
            for _ in range(c): segs.append(["rep", d])
        else:
            for _ in range(c): segs.append(["rep", d])
            lit([d] * a)
    return segs


def build(segs, t):
    out = []
    for kind, x in segs:
        out.extend(x if kind == "lit" else [x] * t)
    return out  # lsb first


def rev_segs(segs):
    return [[k, (x[::-1] if k == "lit" else x)] for k, x in reversed(segs)]


def notpal_prefix(segs):
    """Smallest m with fixed, different length-m prefixes of the list and its reverse."""
    r = rev_segs(segs)
    if segs[0][0] != "lit" or r[0][0] != "lit":
        return None
    a, bb = segs[0][1], r[0][1]
    for m in range(1, min(len(a), len(bb)) + 1):
        if a[:m] != bb[:m]:
            return m
    return None


def lean_list(segs):
    parts = []
    for kind, x in segs:
        parts.append("[" + ", ".join(map(str, x)) + "]" if kind == "lit" else f"replicate t {x}")
    return " ++ ".join(parts)


def plan(f):
    b, K = f["b"], f["K"]
    n0 = min_n(f)
    assert n0 is not None, "family does not check"
    for N in range(n0, n0 + 40):
        phases, ok = [], True
        for j in range(K):
            runs = phase_runs(f, N, j)
            if runs is None: ok = False; break
            segs = segments(runs)
            m = notpal_prefix(segs)
            if m is None: ok = False; break
            phases.append(dict(segs=segs, m=m))
        if not ok:
            continue
        # independent re-check of every phase against real iterates
        for t in range(7):
            d = member(f, N + t)
            for j in range(K):
                assert build(phases[j]["segs"], t) == d[::-1], (N, t, j)
                assert d != d[::-1]
                d = step(d, b)
            assert d == member(f, N + t + 1)
        return N, phases
    raise RuntimeError("no stable parametrisation found")


SIMP = ("ofDigits_append, ofDigits_replicate, List.length_append, List.length_replicate, "
        "List.length_cons, List.length_nil, ofDigits_cons, ofDigits_nil, List.append_assoc, "
        "repunit_succ, Nat.pow_add, Nat.pow_one, Nat.reduceAdd, Nat.reduceMul, Nat.reducePow")


def emit(f, N, phases, mod):
    b, K = f["b"], f["K"]
    smallest = member(f, N)
    val = 0
    for x in smallest:
        val = val * b + x
    sym = lambda ds: "".join(SYM[x] for x in ds)
    L = []
    w = L.append
    w("import Lychrel.BaseB")
    w("")
    w("set_option maxRecDepth 100000")
    w("set_option maxHeartbeats 4000000")
    w("")
    w("/-!")
    w(f"# A self-reproducing reverse-and-add family in base {b} (period {K})")
    w("")
    w("Family (most significant digit first, base-%d symbols 0-9A-Z):" % b)
    w("")
    w(f"    member(n) = {pattern(f)}")
    w("")
    w(f"After {K} reverse-and-add steps member(n) becomes member(n+1); the long blocks sit at")
    w("mirrored positions and grow every lap. Non-palindromicity of every phase is proved below.")
    w("Below, `P{j} t` is the j-th iterate of member(N + t), least significant digit")
    w(f"first, with N = {N}. Generated by `search/gen_lean.py`; checked by the Lean kernel.")
    w("")
    w(f"Smallest member proved: {sym(smallest)} (base {b}), {len(smallest)} digits.")
    w("-/")
    w("")
    w(f"namespace Lychrel.Families.{mod}")
    w("open Lychrel.Gen List")
    w("")
    w(f"theorem hb : 2 ≤ {b} := by decide")
    w("")
    for j, ph in enumerate(phases):
        w(f"def P{j} (t : Nat) : List Nat :=")
        w(f"  {lean_list(ph['segs'])}")
        w("")
    for j, ph in enumerate(phases):
        w(f"theorem P{j}_normal (t : Nat) : Normal {b} (P{j} t) := by")
        w(f"  refine ⟨by simp [P{j}], ?_⟩")
        w(f"  unfold P{j}; rw [List.getLast?_append]; simp")
        w("")
        w(f"theorem P{j}_rev (t : Nat) : (P{j} t).reverse =")
        w(f"    {lean_list(rev_segs(ph['segs']))} := by")
        w(f"  simp only [P{j}, List.reverse_append, List.reverse_replicate, List.append_assoc]; rfl")
        w("")
        w(f"theorem P{j}_not_pal (t : Nat) : ¬ IsPal {b} (ofDigits {b} (P{j} t)) := by")
        w(f"  rw [isPal_ofDigits hb (P{j}_normal t)]")
        w(f"  apply rev_ne_of_take {ph['m']}")
        w(f"  rw [P{j}_rev]; simp [P{j}]")
        w("")
    for j in range(K):
        nxt = f"P{j + 1} t" if j + 1 < K else "P0 (t + 1)"
        nname = f"P{j + 1}" if j + 1 < K else "P0"
        w(f"theorem step{j} (t : Nat) : step {b} (ofDigits {b} (P{j} t)) = ofDigits {b} ({nxt}) := by")
        w(f"  rw [step_ofDigits hb (P{j}_normal t), P{j}_rev]")
        w(f"  simp only [P{j}, {nname}, {SIMP}]")
        w(f"  have h := repunit_spec (b := {b}) (by decide) t")
        w(f"  generalize repunit {b} t = r at *")
        w(f"  generalize ({b} : Nat) ^ t = p at *")
        w("  grind")
        w("")
    chain = "ofDigits %d (P0 t)" % b
    for _ in range(K):
        chain = f"step {b} ({chain})"
    w(f"theorem cycle (t : Nat) : iter (step {b}) {K} (ofDigits {b} (P0 t)) = ofDigits {b} (P0 (t + 1)) := by")
    w(f"  show {chain} = _")
    w("  rw [" + ", ".join(f"step{j}" for j in range(K)) + "]")
    w("")
    w(f"theorem orbit (t m : Nat) : iter (step {b}) ({K} * m) (ofDigits {b} (P0 t)) = ofDigits {b} (P0 (t + m)) := by")
    w("  induction m with")
    w("  | zero => rfl")
    w(f"  | succ m ih => rw [show {K} * (m + 1) = {K} + {K} * m by omega, iter_add, ih, cycle]; rfl")
    w("")
    w(f"/-- Every member of the family (n = {N} + t) is a Lychrel number in base {b}. -/")
    w(f"theorem lychrel_family (t : Nat) : IsLychrel {b} (ofDigits {b} (P0 t)) := by")
    w("  intro k")
    w(f"  obtain ⟨m, j, hj, rfl⟩ : ∃ m j, j < {K} ∧ k = j + {K} * m :=")
    w(f"    ⟨k / {K}, k % {K}, Nat.mod_lt _ (by decide), by omega⟩")
    w("  rw [iter_add, orbit]")
    w(f"  have : " + " ∨ ".join(f"j = {j}" for j in range(K)) + " := by omega")
    w("  rcases this with " + " | ".join("rfl" for _ in range(K)))
    for j in range(K):
        if j == 0:
            w(f"  · exact P0_not_pal _")
        else:
            c = "ofDigits %d (P0 (t + m))" % b
            for _ in range(j):
                c = f"step {b} ({c})"
            w(f"  · show ¬ IsPal {b} ({c})")
            w("    rw [" + ", ".join(f"step{i}" for i in range(j)) + f"]; exact P{j}_not_pal _")
    w("")
    w(f"/-- The smallest member, as a number: it is a Lychrel number in base {b}. -/")
    w(f"theorem lychrel_min : IsLychrel {b} {val} := by")
    w(f"  have h := lychrel_family 0")
    w(f"  rwa [show ofDigits {b} (P0 0) = {val} by decide] at h")
    w("")
    w(f"end Lychrel.Families.{mod}")
    return "\n".join(L) + "\n"


if __name__ == "__main__":
    path, idx, mod = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    sols = [l for l in open(path) if l.startswith("SOL")]
    f = parse_sol2(sols[idx]) if sols[idx].startswith("SOL2") else parse_sol(sols[idx])
    N, phases = plan(f)
    out = str(Path(__file__).resolve().parent.parent / "lean" / "Lychrel" / "Families" / f"{mod}.lean")
    import os
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, "w").write(emit(f, N, phases, mod))
    print(f"{mod}: base {f['b']} K={f['K']} N={N} -> {out}")
