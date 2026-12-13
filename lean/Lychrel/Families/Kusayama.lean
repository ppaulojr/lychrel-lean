import Lychrel.Families.KusayamaEven
import Lychrel.Families.KusayamaOdd

set_option maxRecDepth 100000
set_option maxHeartbeats 4000000

/-!
# Kusayama's base-9 Lychrel family, in his own parametrization

Yuki Kusayama ("Self-similar reverse-and-add cycles and a base-9 Lychrel family", Zenodo,
first version 11 October 2026) states that, in base 9,

    N(m) = P 8^m C 0^m S,   P = 1012563461128208006630705832188788502108582878207,
                            C = 10581,
                            S = 782087205811204808870238508037588811821254465208

(most significant digit first) is a Lychrel number for every m >= 2, because 10 reverse-and-add
steps take N(m) to N(m+2). Here `Nd m` is the digit list of N(m), least significant digit first.

The proof reuses the two generated files: `KusayamaEven` covers m = 2t + 4 and `KusayamaOdd`
covers m = 2t + 3. The case m = 2 is done here by computing its first 10 iterates, which are
not palindromes and end at N(4).
-/

namespace Lychrel.Families.Kusayama
open Lychrel.Gen List

theorem hb : 2 ≤ 9 := by decide

/-- P, C and S, least significant digit first. -/
def Pr : List Nat := [7, 0, 2, 8, 7, 8, 2, 8, 5, 8, 0, 1, 2, 0, 5, 8, 8, 7, 8, 8, 1, 2, 3, 8, 5, 0, 7, 0, 3, 6, 6, 0, 0, 8, 0, 2, 8, 2, 1, 1, 6, 4, 3, 6, 5, 2, 1, 0, 1]
def Cr : List Nat := [1, 8, 5, 0, 1]
def Sr : List Nat := [8, 0, 2, 5, 6, 4, 4, 5, 2, 1, 2, 8, 1, 1, 8, 8, 8, 5, 7, 3, 0, 8, 0, 5, 8, 3, 2, 0, 7, 8, 8, 0, 8, 4, 0, 2, 1, 1, 8, 5, 0, 2, 7, 8, 0, 2, 8, 7]

/-- The digits of N(m), least significant first. -/
def Nd (m : Nat) : List Nat := Sr ++ replicate m 0 ++ Cr ++ replicate m 8 ++ Pr

theorem even_eq (t : Nat) : KusayamaEven.P0 t = Nd (2 * t + 4) := by
  have h0 : replicate (2 * t + 4) 0 = replicate 4 0 ++ replicate t 0 ++ replicate t 0 := by
    rw [show 2 * t + 4 = 4 + t + t by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]
  have h8 : replicate (2 * t + 4) 8 = replicate t 8 ++ replicate t 8 ++ replicate 4 8 := by
    rw [show 2 * t + 4 = t + t + 4 by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]
  rw [Nd, h0, h8]
  simp only [KusayamaEven.P0, Sr, Cr, Pr, List.append_assoc, List.cons_append, List.nil_append, List.replicate_succ, List.replicate_zero]

theorem odd_eq (t : Nat) : KusayamaOdd.P0 t = Nd (2 * t + 3) := by
  have h0 : replicate (2 * t + 3) 0 = replicate 3 0 ++ replicate t 0 ++ replicate t 0 := by
    rw [show 2 * t + 3 = 3 + t + t by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]
  have h8 : replicate (2 * t + 3) 8 = replicate t 8 ++ replicate t 8 ++ replicate 3 8 := by
    rw [show 2 * t + 3 = t + t + 3 by omega, ← List.replicate_append_replicate, ← List.replicate_append_replicate]
  rw [Nd, h0, h8]
  simp only [KusayamaOdd.P0, Sr, Cr, Pr, List.append_assoc, List.cons_append, List.nil_append, List.replicate_succ, List.replicate_zero]

/-! ## The case m = 2: ten explicit iterates -/

def Q1 : List Nat := [0, 1, 3, 7, 2, 2, 8, 0, 0, 3, 3, 1, 1, 4, 8, 7, 0, 6, 4, 1, 4, 8, 7, 5, 4, 3, 6, 2, 8, 7, 8, 8, 7, 4, 6, 2, 3, 2, 8, 4, 6, 1, 1, 8, 8, 1, 2, 8, 7, 8, 0, 1, 6, 5, 0, 1, 0, 8, 7, 1, 2, 8, 7, 1, 2, 6, 4, 0, 3, 3, 2, 5, 3, 8, 8, 7, 8, 0, 3, 5, 2, 5, 6, 7, 8, 3, 0, 5, 6, 8, 7, 0, 4, 0, 2, 4, 2, 8, 0, 8, 1, 3, 8, 3, 0, 0, 1]
def Q2 : List Nat := [1, 1, 3, 1, 2, 6, 0, 0, 1, 2, 6, 5, 3, 4, 3, 8, 7, 5, 2, 7, 4, 2, 7, 4, 2, 0, 0, 8, 2, 8, 7, 7, 7, 4, 1, 8, 5, 5, 2, 5, 1, 8, 3, 0, 7, 1, 5, 0, 6, 8, 1, 2, 6, 1, 7, 2, 0, 7, 6, 1, 5, 0, 7, 1, 4, 7, 1, 5, 2, 6, 5, 7, 0, 4, 7, 7, 8, 8, 2, 8, 8, 8, 1, 4, 7, 3, 5, 6, 1, 6, 8, 7, 3, 5, 3, 5, 5, 2, 1, 8, 0, 6, 1, 2, 4, 1, 1]
def Q3 : List Nat := [2, 2, 7, 3, 3, 3, 1, 8, 2, 4, 2, 2, 7, 0, 7, 6, 7, 3, 4, 4, 1, 6, 5, 0, 4, 8, 8, 7, 5, 7, 7, 6, 6, 0, 2, 6, 2, 3, 5, 1, 3, 6, 8, 1, 5, 2, 1, 2, 3, 7, 2, 4, 4, 3, 4, 5, 1, 6, 4, 2, 1, 2, 5, 2, 7, 6, 3, 1, 5, 2, 2, 7, 2, 8, 5, 6, 7, 8, 5, 7, 0, 0, 4, 8, 5, 6, 0, 5, 4, 2, 7, 7, 7, 0, 7, 1, 3, 5, 2, 8, 0, 3, 4, 3, 7, 2, 2]
def Q4 : List Nat := [4, 4, 5, 7, 7, 6, 1, 7, 5, 0, 6, 3, 5, 1, 5, 5, 6, 6, 8, 0, 2, 3, 2, 0, 0, 0, 0, 6, 2, 7, 6, 4, 3, 0, 5, 4, 5, 5, 1, 3, 6, 3, 7, 4, 1, 5, 2, 4, 7, 4, 4, 0, 0, 7, 8, 0, 4, 4, 8, 4, 2, 4, 1, 4, 6, 4, 7, 2, 1, 6, 4, 4, 5, 8, 2, 4, 6, 7, 2, 6, 0, 0, 0, 0, 2, 4, 2, 0, 0, 6, 5, 5, 6, 1, 5, 4, 5, 0, 5, 7, 2, 6, 7, 6, 5, 5, 4]
def Q5 : List Nat := [8, 0, 2, 5, 6, 4, 4, 5, 2, 1, 2, 8, 1, 3, 2, 2, 3, 4, 0, 1, 4, 7, 4, 0, 0, 0, 0, 3, 5, 5, 4, 0, 6, 8, 1, 0, 1, 3, 3, 5, 4, 8, 4, 0, 3, 0, 5, 8, 6, 0, 0, 1, 8, 5, 0, 1, 8, 8, 6, 0, 5, 0, 3, 8, 4, 8, 4, 6, 2, 2, 1, 0, 2, 0, 6, 8, 3, 6, 5, 3, 1, 0, 0, 0, 4, 7, 4, 0, 8, 3, 3, 2, 3, 3, 1, 8, 2, 1, 1, 6, 4, 3, 6, 5, 2, 1, 0, 1]
def Q6 : List Nat := [0, 1, 3, 7, 2, 2, 8, 0, 0, 3, 3, 1, 1, 5, 5, 5, 5, 7, 3, 0, 5, 2, 3, 5, 0, 0, 0, 4, 8, 1, 2, 4, 5, 6, 2, 2, 1, 4, 5, 7, 1, 4, 4, 5, 2, 4, 5, 4, 7, 6, 8, 0, 1, 6, 5, 0, 1, 0, 7, 6, 4, 6, 3, 2, 5, 3, 4, 2, 8, 5, 4, 1, 2, 1, 5, 6, 4, 1, 2, 0, 5, 0, 0, 0, 4, 2, 3, 5, 0, 4, 7, 5, 5, 5, 4, 0, 2, 4, 2, 8, 0, 8, 1, 3, 8, 3, 0, 0, 1]
def Q7 : List Nat := [1, 1, 3, 1, 2, 6, 0, 0, 1, 2, 6, 5, 3, 5, 0, 2, 2, 4, 2, 5, 5, 7, 6, 7, 4, 0, 0, 4, 4, 2, 4, 5, 0, 4, 8, 3, 3, 5, 0, 4, 1, 7, 8, 8, 7, 6, 8, 1, 3, 4, 7, 1, 2, 6, 1, 7, 2, 0, 6, 4, 3, 2, 0, 7, 7, 8, 8, 6, 0, 4, 1, 6, 3, 3, 7, 3, 1, 6, 4, 1, 4, 5, 0, 0, 4, 7, 6, 7, 5, 4, 1, 4, 2, 2, 1, 6, 3, 5, 5, 2, 1, 8, 0, 6, 1, 2, 4, 1, 1]
def Q8 : List Nat := [2, 2, 7, 3, 3, 3, 1, 8, 2, 4, 2, 2, 7, 2, 2, 4, 4, 8, 3, 0, 2, 6, 4, 6, 0, 1, 0, 0, 0, 4, 8, 2, 2, 7, 6, 7, 6, 2, 2, 8, 1, 4, 8, 8, 6, 5, 0, 4, 6, 8, 4, 2, 4, 4, 3, 4, 5, 1, 4, 0, 7, 3, 8, 4, 6, 8, 8, 5, 2, 8, 1, 2, 7, 6, 6, 8, 1, 2, 0, 4, 8, 0, 1, 0, 8, 5, 4, 6, 2, 1, 4, 8, 4, 4, 1, 2, 7, 1, 3, 5, 2, 8, 0, 3, 4, 3, 7, 2, 2]
def Q9 : List Nat := [4, 4, 5, 7, 7, 6, 1, 7, 5, 0, 6, 3, 5, 5, 3, 8, 8, 7, 8, 1, 4, 3, 0, 3, 0, 2, 1, 0, 8, 8, 8, 4, 3, 6, 4, 5, 5, 5, 3, 7, 4, 0, 8, 8, 4, 1, 0, 8, 4, 0, 0, 4, 0, 0, 7, 8, 0, 4, 8, 8, 4, 8, 8, 0, 4, 8, 8, 1, 4, 7, 4, 4, 4, 5, 4, 7, 4, 4, 8, 8, 8, 0, 1, 1, 8, 2, 0, 4, 5, 1, 7, 7, 0, 0, 4, 4, 5, 4, 5, 0, 5, 7, 2, 6, 7, 6, 5, 5, 4]

theorem n0 : Normal 9 (Nd 2) := by unfold Normal; decide
theorem n1 : Normal 9 Q1 := by unfold Normal; decide
theorem n2 : Normal 9 Q2 := by unfold Normal; decide
theorem n3 : Normal 9 Q3 := by unfold Normal; decide
theorem n4 : Normal 9 Q4 := by unfold Normal; decide
theorem n5 : Normal 9 Q5 := by unfold Normal; decide
theorem n6 : Normal 9 Q6 := by unfold Normal; decide
theorem n7 : Normal 9 Q7 := by unfold Normal; decide
theorem n8 : Normal 9 Q8 := by unfold Normal; decide
theorem n9 : Normal 9 Q9 := by unfold Normal; decide

theorem s0 : step 9 (ofDigits 9 (Nd 2)) = ofDigits 9 Q1 := by
  rw [step_ofDigits hb n0]; decide
theorem s1 : step 9 (ofDigits 9 Q1) = ofDigits 9 Q2 := by
  rw [step_ofDigits hb n1]; decide
theorem s2 : step 9 (ofDigits 9 Q2) = ofDigits 9 Q3 := by
  rw [step_ofDigits hb n2]; decide
theorem s3 : step 9 (ofDigits 9 Q3) = ofDigits 9 Q4 := by
  rw [step_ofDigits hb n3]; decide
theorem s4 : step 9 (ofDigits 9 Q4) = ofDigits 9 Q5 := by
  rw [step_ofDigits hb n4]; decide
theorem s5 : step 9 (ofDigits 9 Q5) = ofDigits 9 Q6 := by
  rw [step_ofDigits hb n5]; decide
theorem s6 : step 9 (ofDigits 9 Q6) = ofDigits 9 Q7 := by
  rw [step_ofDigits hb n6]; decide
theorem s7 : step 9 (ofDigits 9 Q7) = ofDigits 9 Q8 := by
  rw [step_ofDigits hb n7]; decide
theorem s8 : step 9 (ofDigits 9 Q8) = ofDigits 9 Q9 := by
  rw [step_ofDigits hb n8]; decide
theorem s9 : step 9 (ofDigits 9 Q9) = ofDigits 9 (Nd 4) := by
  rw [step_ofDigits hb n9]; decide

theorem np0 : ¬ IsPal 9 (ofDigits 9 (Nd 2)) := by
  rw [isPal_ofDigits hb n0]; decide
theorem np1 : ¬ IsPal 9 (ofDigits 9 Q1) := by
  rw [isPal_ofDigits hb n1]; decide
theorem np2 : ¬ IsPal 9 (ofDigits 9 Q2) := by
  rw [isPal_ofDigits hb n2]; decide
theorem np3 : ¬ IsPal 9 (ofDigits 9 Q3) := by
  rw [isPal_ofDigits hb n3]; decide
theorem np4 : ¬ IsPal 9 (ofDigits 9 Q4) := by
  rw [isPal_ofDigits hb n4]; decide
theorem np5 : ¬ IsPal 9 (ofDigits 9 Q5) := by
  rw [isPal_ofDigits hb n5]; decide
theorem np6 : ¬ IsPal 9 (ofDigits 9 Q6) := by
  rw [isPal_ofDigits hb n6]; decide
theorem np7 : ¬ IsPal 9 (ofDigits 9 Q7) := by
  rw [isPal_ofDigits hb n7]; decide
theorem np8 : ¬ IsPal 9 (ofDigits 9 Q8) := by
  rw [isPal_ofDigits hb n8]; decide
theorem np9 : ¬ IsPal 9 (ofDigits 9 Q9) := by
  rw [isPal_ofDigits hb n9]; decide

theorem lychrel_m2 : IsLychrel 9 (ofDigits 9 (Nd 2)) := by
  intro k
  by_cases hk : k < 10
  · have : k = 0 ∨ k = 1 ∨ k = 2 ∨ k = 3 ∨ k = 4 ∨ k = 5 ∨ k = 6 ∨ k = 7 ∨ k = 8 ∨ k = 9 := by omega
    rcases this with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl
    · exact np0
    · simp only [Lychrel.Gen.iter, s0]; exact np1
    · simp only [Lychrel.Gen.iter, s0, s1]; exact np2
    · simp only [Lychrel.Gen.iter, s0, s1, s2]; exact np3
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3]; exact np4
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4]; exact np5
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4, s5]; exact np6
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4, s5, s6]; exact np7
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4, s5, s6, s7]; exact np8
    · simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4, s5, s6, s7, s8]; exact np9
  · obtain ⟨j, rfl⟩ : ∃ j, k = j + 10 := ⟨k - 10, by omega⟩
    have h10 : iter (step 9) 10 (ofDigits 9 (Nd 2)) = ofDigits 9 (Nd 4) := by
      simp only [Lychrel.Gen.iter, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9]
    rw [iter_add, h10, show (4 : Nat) = 2 * 0 + 4 from rfl, ← even_eq 0]
    exact KusayamaEven.lychrel_family 0 j

/-- Kusayama's theorem: N(m) is a Lychrel number in base 9 for every m ≥ 2. -/
theorem kusayama (m : Nat) (hm : 2 ≤ m) : IsLychrel 9 (ofDigits 9 (Nd m)) := by
  by_cases h2 : m = 2
  · subst h2; exact lychrel_m2
  · rcases Nat.mod_two_eq_zero_or_one m with h | h
    · obtain ⟨t, rfl⟩ : ∃ t, m = 2 * t + 4 := ⟨(m - 4) / 2, by omega⟩
      rw [← even_eq]; exact KusayamaEven.lychrel_family t
    · obtain ⟨t, rfl⟩ : ∃ t, m = 2 * t + 3 := ⟨(m - 3) / 2, by omega⟩
      rw [← odd_eq]; exact KusayamaOdd.lychrel_family t

/-- The smallest member N(2) (106 base-9 digits, 101 decimal digits), as a number. -/
theorem lychrel_N2 : IsLychrel 9 15934552693951230432673150658604939453454726580180659172717647944825012746040357138556479060985866320 := by
  have h := kusayama 2 (by decide)
  rwa [show ofDigits 9 (Nd 2) = 15934552693951230432673150658604939453454726580180659172717647944825012746040357138556479060985866320 by decide] at h

end Lychrel.Families.Kusayama
