import sys
P = "1012563461128208006630705832188788502108582878207"; C = "10581"; S = "782087205811204808870238508037588811821254465208"
B = 9
def lsb(s): return [int(c) for c in reversed(s)]
def nd(m): return lsb(S) + [0]*m + lsb(C) + [8]*m + lsb(P)
def val(l): return sum(d * B**i for i, d in enumerate(l))
def digs(v):
    out = []
    while v: v, r = divmod(v, B); out.append(r)
    return out
def L(l): return "[" + ", ".join(map(str, l)) + "]"
orbit = [nd(2)]
for j in range(10):
    x = orbit[-1]; orbit.append(digs(val(x) + val(x[::-1])))
assert orbit[10] == nd(4), "N(2) não chega a N(4) em 10 passos"
assert all(o[::-1] != o for o in orbit[:10])
N2 = val(nd(2))
o = []
w = o.append
w("import Lychrel.Families.KusayamaEven\nimport Lychrel.Families.KusayamaOdd\n")
w("set_option maxRecDepth 100000\nset_option maxHeartbeats 4000000\n")
w('''/-!
# Kusayama's base-9 Lychrel family, in his own parametrization

Yuki Kusayama ("Self-similar reverse-and-add cycles and a base-9 Lychrel family", Zenodo,
first version 11 October 2026) states that, in base 9,

    N(m) = P 8^m C 0^m S,   P = %s,
                            C = %s,
                            S = %s

(most significant digit first) is a Lychrel number for every m >= 2, because 10 reverse-and-add
steps take N(m) to N(m+2). Here `Nd m` is the digit list of N(m), least significant digit first.

The proof reuses the two generated files: `KusayamaEven` covers m = 2t + 4 and `KusayamaOdd`
covers m = 2t + 3. The case m = 2 is done here by computing its first 10 iterates, which are
not palindromes and end at N(4).
-/
''' % (P, C, S))
w("namespace Lychrel.Families.Kusayama\nopen Lychrel.Gen List\n")
w("theorem hb : 2 ≤ 9 := by decide\n")
w("/-- P, C and S, least significant digit first. -/")
w("def Pr : List Nat := " + L(lsb(P)))
w("def Cr : List Nat := " + L(lsb(C)))
w("def Sr : List Nat := " + L(lsb(S)) + "\n")
w("/-- The digits of N(m), least significant first. -/")
w("def Nd (m : Nat) : List Nat := Sr ++ replicate m 0 ++ Cr ++ replicate m 8 ++ Pr\n")
for name, mod, k, fix in (("even_eq", "KusayamaEven", "2 * t + 4", 4), ("odd_eq", "KusayamaOdd", "2 * t + 3", 3)):
    w(f"theorem {name} (t : Nat) : {mod}.P0 t = Nd ({k}) := by")
    w(f"  have h0 : replicate ({k}) 0 = replicate {fix} 0 ++ replicate t 0 ++ replicate t 0 := by")
    w(f"    rw [show {k} = {fix} + t + t by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]")
    w(f"  have h8 : replicate ({k}) 8 = replicate t 8 ++ replicate t 8 ++ replicate {fix} 8 := by")
    w(f"    rw [show {k} = t + t + {fix} by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]")
    w(f"  rw [Nd, h0, h8]")
    w(f"  simp only [{mod}.P0, Sr, Cr, Pr, List.append_assoc, List.cons_append, List.nil_append, List.replicate_succ, List.replicate_zero]\n")
w("/-! ## The case m = 2: ten explicit iterates -/\n")
for j in range(1, 10):
    w(f"def Q{j} : List Nat := " + L(orbit[j]))
w("")
names = ["(Nd 2)"] + [f"Q{j}" for j in range(1, 10)] + ["(Nd 4)"]
for j in range(10):
    w(f"theorem n{j} : Normal 9 {names[j]} := by unfold Normal; decide")
w("")
for j in range(10):
    w(f"theorem s{j} : step 9 (ofDigits 9 {names[j]}) = ofDigits 9 {names[j+1]} := by\n  rw [step_ofDigits hb n{j}]; decide")
w("")
for j in range(10):
    w(f"theorem np{j} : ¬ IsPal 9 (ofDigits 9 {names[j]}) := by\n  rw [isPal_ofDigits hb n{j}]; decide")
w("")
w("theorem lychrel_m2 : IsLychrel 9 (ofDigits 9 (Nd 2)) := by")
w("  intro k")
w("  by_cases hk : k < 10")
w("  · have : k = 0 ∨ k = 1 ∨ k = 2 ∨ k = 3 ∨ k = 4 ∨ k = 5 ∨ k = 6 ∨ k = 7 ∨ k = 8 ∨ k = 9 := by omega")
w("    rcases this with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl")
w("    · exact np0")
for j in range(1, 10):
    w(f"    · simp only [Lychrel.Gen.iter, {', '.join(f's{i}' for i in range(j))}]; exact np{j}")
w("  · obtain ⟨j, rfl⟩ : ∃ j, k = j + 10 := ⟨k - 10, by omega⟩")
w("    have h10 : iter (step 9) 10 (ofDigits 9 (Nd 2)) = ofDigits 9 (Nd 4) := by")
w(f"      simp only [Lychrel.Gen.iter, {', '.join(f's{i}' for i in range(10))}]")
w("    rw [iter_add, h10, show (4 : Nat) = 2 * 0 + 4 from rfl, ← even_eq 0]")
w("    exact KusayamaEven.lychrel_family 0 j\n")
w("/-- Kusayama's theorem: N(m) is a Lychrel number in base 9 for every m ≥ 2. -/")
w("theorem kusayama (m : Nat) (hm : 2 ≤ m) : IsLychrel 9 (ofDigits 9 (Nd m)) := by")
w("  by_cases h2 : m = 2")
w("  · subst h2; exact lychrel_m2")
w("  · rcases Nat.mod_two_eq_zero_or_one m with h | h")
w("    · obtain ⟨t, rfl⟩ : ∃ t, m = 2 * t + 4 := ⟨(m - 4) / 2, by omega⟩")
w("      rw [← even_eq]; exact KusayamaEven.lychrel_family t")
w("    · obtain ⟨t, rfl⟩ : ∃ t, m = 2 * t + 3 := ⟨(m - 3) / 2, by omega⟩")
w("      rw [← odd_eq]; exact KusayamaOdd.lychrel_family t\n")
w(f"/-- The smallest member N(2) ({len(nd(2))} base-9 digits, {len(str(N2))} decimal digits), as a number. -/")
w(f"theorem lychrel_N2 : IsLychrel 9 {N2} := by")
w("  have h := kusayama 2 (by decide)")
w(f"  rwa [show ofDigits 9 (Nd 2) = {N2} by decide] at h\n")
w("end Lychrel.Families.Kusayama")
open(sys.argv[1], "w").write("\n".join(o) + "\n")
print("ok", N2)
