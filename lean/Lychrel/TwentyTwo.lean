import Lychrel.Basic

/-!
# 22 = 10110₂ is a Lychrel number in base 2

Starting from 22 the reverse-and-add trajectory is (most significant digit first)

    10110 → 100011 → 1010100 → 1101001 → 10110100 = A(0)

and from then on it cycles through four shapes, with the blocks growing by one digit per lap:

    A(n) = 10 1ⁿ 1101 0ⁿ 00
    B(n) = 11 0ⁿ 1 000 1ⁿ 01
    C(n) = 10 1ⁿ 1101 0ⁿ 000          (= 2·A(n))
    D(n) = 11 0ⁿ⁺² 10 1ⁿ⁺¹ 01
    D(n) → A(n+1)

None of the four shapes is a palindrome (look at the first two and last two digits), so no
iterate ever is. This is the classical argument (attributed to Ronald Sprague; the family was described by D. Seal
in rec.puzzles, 1996); here every step
is checked by the Lean kernel.

In the code the lists are written least significant digit first, i.e. reversed with respect
to the notation above.
-/

namespace Lychrel

open List (replicate)

/-! ## The four shapes -/

def A (n : Nat) : List Bool :=
  [false, false] ++ replicate n false ++ [true, false, true, true] ++ replicate n true ++
    [false, true]

def B (n : Nat) : List Bool :=
  [true, false] ++ replicate n true ++ [false, false, false, true] ++ replicate n false ++
    [true, true]

def C (n : Nat) : List Bool := false :: A n

def D (n : Nat) : List Bool :=
  [true, false, true] ++ replicate n true ++ [false, true, false, false] ++ replicate n false ++
    [true, true]

/-! ## Leading digit is 1 (so these lists really are `bits` of their value) -/

theorem A_last (n : Nat) : (A n).getLast? = some true := by
  unfold A; rw [List.getLast?_append]; rfl
theorem B_last (n : Nat) : (B n).getLast? = some true := by
  unfold B; rw [List.getLast?_append]; rfl
theorem C_last (n : Nat) : (C n).getLast? = some true := by
  show ([false] ++ A n).getLast? = _
  rw [List.getLast?_append, A_last]; rfl
theorem D_last (n : Nat) : (D n).getLast? = some true := by
  unfold D; rw [List.getLast?_append]; rfl

/-! ## Reversals -/

theorem A_rev (n : Nat) : (A n).reverse =
    [true, false] ++ replicate n true ++ [true, true, false, true] ++ replicate n false ++
      [false, false] := by
  simp [A]

theorem B_rev (n : Nat) : (B n).reverse =
    [true, true] ++ replicate n false ++ [true, false, false, false] ++ replicate n true ++
      [false, true] := by
  simp [B]

theorem C_rev (n : Nat) : (C n).reverse = (A n).reverse ++ [false] := by
  simp [C]

theorem D_rev (n : Nat) : (D n).reverse =
    [true, true] ++ replicate n false ++ [false, false, true, false] ++ replicate n true ++
      [true, false, true] := by
  simp [D]

/-! ## One reverse-and-add step moves to the next shape -/

theorem step_A (n : Nat) : step (ofDigits (A n)) = ofDigits (B n) := by
  rw [step_ofDigits (A_last n), A_rev]
  simp only [A, B, ofDigits_append, List.append_assoc, List.cons_append, List.nil_append,
    ofDigits, Bool.toNat_true, Bool.toNat_false, List.length_replicate, ofDigits_replicate_false]
  have h := ofDigits_replicate_true n
  generalize ofDigits (replicate n true) = r at *
  generalize 2 ^ n = p at *
  subst h
  grind

theorem step_B (n : Nat) : step (ofDigits (B n)) = ofDigits (C n) := by
  rw [step_ofDigits (B_last n), B_rev]
  simp only [A, B, C, ofDigits_append, List.append_assoc, List.cons_append, List.nil_append,
    ofDigits, Bool.toNat_true, Bool.toNat_false, List.length_replicate, ofDigits_replicate_false]
  have h := ofDigits_replicate_true n
  generalize ofDigits (replicate n true) = r at *
  generalize 2 ^ n = p at *
  subst h
  grind

theorem step_C (n : Nat) : step (ofDigits (C n)) = ofDigits (D n) := by
  rw [step_ofDigits (C_last n), C_rev, A_rev]
  simp only [A, C, D, ofDigits_append, List.append_assoc, List.cons_append, List.nil_append,
    ofDigits, Bool.toNat_true, Bool.toNat_false, List.length_replicate, ofDigits_replicate_false]
  have h := ofDigits_replicate_true n
  generalize ofDigits (replicate n true) = r at *
  generalize 2 ^ n = p at *
  subst h
  grind

theorem step_D (n : Nat) : step (ofDigits (D n)) = ofDigits (A (n + 1)) := by
  rw [step_ofDigits (D_last n), D_rev]
  simp only [A, D, List.replicate_succ, ofDigits_append, List.append_assoc, List.cons_append,
    List.nil_append, ofDigits, Bool.toNat_true, Bool.toNat_false, List.length_replicate,
    ofDigits_replicate_false]
  have h := ofDigits_replicate_true n
  generalize ofDigits (replicate n true) = r at *
  generalize 2 ^ n = p at *
  subst h
  grind

/-- Four steps take `A n` to `A (n + 1)`. -/
theorem cycle (n : Nat) : iter step 4 (ofDigits (A n)) = ofDigits (A (n + 1)) := by
  show step (step (step (step (ofDigits (A n))))) = _
  rw [step_A, step_B, step_C, step_D]

theorem iter_A (n : Nat) : iter step (4 * n) (ofDigits (A 0)) = ofDigits (A n) := by
  induction n with
  | zero => rfl
  | succ n ih => rw [show 4 * (n + 1) = 4 + 4 * n by omega, iter_add, ih, cycle]

/-! ## None of the four shapes is a palindrome -/

theorem rev_ne_of_take {l : List Bool} (h : l.reverse.take 2 ≠ l.take 2) : l.reverse ≠ l :=
  fun e => h (by rw [e])

theorem A_not_pal (n : Nat) : ¬ IsPal (ofDigits (A n)) := by
  rw [isPal_ofDigits (A_last n)]
  apply rev_ne_of_take
  rw [A_rev]; simp [A]

theorem B_not_pal (n : Nat) : ¬ IsPal (ofDigits (B n)) := by
  rw [isPal_ofDigits (B_last n)]
  apply rev_ne_of_take
  rw [B_rev]; simp [B]

theorem C_not_pal (n : Nat) : ¬ IsPal (ofDigits (C n)) := by
  rw [isPal_ofDigits (C_last n)]
  apply rev_ne_of_take
  rw [C_rev, A_rev]; simp [C, A]

theorem D_not_pal (n : Nat) : ¬ IsPal (ofDigits (D n)) := by
  rw [isPal_ofDigits (D_last n)]
  apply rev_ne_of_take
  rw [D_rev]; simp [D]

/-! ## The first four steps: 10110 → 100011 → 1010100 → 1101001 → A(0) -/

def L₀ : List Bool := [false, true, true, false, true]               -- 10110   = 22
def L₁ : List Bool := [true, true, false, false, false, true]        -- 100011  = 35
def L₂ : List Bool := [false, false, true, false, true, false, true] -- 1010100 = 84
def L₃ : List Bool := [true, false, false, true, false, true, true]  -- 1101001 = 105

theorem step_lit {l l' : List Bool} (h : l.getLast? = some true)
    (h' : ofDigits l + ofDigits l.reverse = ofDigits l') : step (ofDigits l) = ofDigits l' := by
  rw [step_ofDigits h, h']

theorem bits_22 : bits 22 = L₀ := bits_ofDigits (l := L₀) (by decide)

theorem step₀ : step (ofDigits L₀) = ofDigits L₁ := step_lit (by decide) (by decide)
theorem step₁ : step (ofDigits L₁) = ofDigits L₂ := step_lit (by decide) (by decide)
theorem step₂ : step (ofDigits L₂) = ofDigits L₃ := step_lit (by decide) (by decide)
theorem step₃ : step (ofDigits L₃) = ofDigits (A 0) := step_lit (by decide) (by decide)

theorem first_four : iter step 4 22 = ofDigits (A 0) := by
  show step (step (step (step (ofDigits L₀)))) = _
  rw [step₀, step₁, step₂, step₃]

/-! ## Main theorem -/

/-- **22 (= 10110₂) is a Lychrel number in base 2**: no iterate of reverse-and-add,
starting with 22 itself, is a binary palindrome. -/
theorem lychrel_22 : IsLychrel 22 := by
  intro k
  rcases Nat.lt_or_ge k 4 with hk | hk
  · have : k = 0 ∨ k = 1 ∨ k = 2 ∨ k = 3 := by omega
    rcases this with rfl | rfl | rfl | rfl
    · show ¬ IsPal (ofDigits L₀)
      rw [isPal_ofDigits (by decide)]; decide
    · show ¬ IsPal (step (ofDigits L₀))
      rw [step₀, isPal_ofDigits (by decide)]; decide
    · show ¬ IsPal (step (step (ofDigits L₀)))
      rw [step₀, step₁, isPal_ofDigits (by decide)]; decide
    · show ¬ IsPal (step (step (step (ofDigits L₀))))
      rw [step₀, step₁, step₂, isPal_ofDigits (by decide)]; decide
  · obtain ⟨n, j, hj, rfl⟩ : ∃ n j, j < 4 ∧ k = j + 4 * n + 4 :=
      ⟨(k - 4) / 4, (k - 4) % 4, Nat.mod_lt _ (by decide), by omega⟩
    rw [iter_add, iter_add, first_four, iter_A]
    have : j = 0 ∨ j = 1 ∨ j = 2 ∨ j = 3 := by omega
    rcases this with rfl | rfl | rfl | rfl
    · exact A_not_pal n
    · show ¬ IsPal (step (ofDigits (A n)))
      rw [step_A]; exact B_not_pal n
    · show ¬ IsPal (step (step (ofDigits (A n))))
      rw [step_A, step_B]; exact C_not_pal n
    · show ¬ IsPal (step (step (step (ofDigits (A n)))))
      rw [step_A, step_B, step_C]; exact D_not_pal n

/-- The same statement in the form used in the literature: there is no `k` with
`F^(k+1)(22) = 2 · F^k(22)`, where `F` is reverse-and-add. -/
theorem lychrel_22' (k : Nat) : iter step (k + 1) 22 ≠ 2 * iter step k 22 := by
  intro h
  rw [iter_succ'] at h
  exact lychrel_22 k ((isPal_iff_step _).2 h)

end Lychrel
