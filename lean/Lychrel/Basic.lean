/-!
# Reverse-and-add in base 2: definitions and general lemmas

Everything here uses only the Lean 4 core library (no Mathlib).

* `bits n`      — the binary digits of `n`, least significant first (`bits 0 = []`).
* `ofDigits l`  — the number whose binary digits (least significant first) are `l`.
* `rev n`       — the number obtained by reversing the binary digits of `n`.
* `step n`      — one reverse-and-add step: `n + rev n`.
* `IsPal n`     — the binary representation of `n` is a palindrome.
* `IsLychrel n` — no iterate `step^[k] n` (k = 0, 1, 2, …) is a palindrome.

We also prove `isPal_iff_step : IsPal n ↔ step n = 2 * n`, so `IsLychrel` agrees with the
usual formal definition "there is no `i` with `F^(i+1)(n) = 2 · F^i(n)`".
-/

namespace Lychrel

/-- Binary digits of `n`, least significant first. `bits 0 = []`. -/
def bits (n : Nat) : List Bool :=
  if h : n = 0 then [] else (n % 2 == 1) :: bits (n / 2)
termination_by n
decreasing_by omega

/-- Value of a list of binary digits, least significant first. -/
def ofDigits : List Bool → Nat
  | [] => 0
  | b :: l => b.toNat + 2 * ofDigits l

/-- Reverse the binary digits of `n`. -/
def rev (n : Nat) : Nat := ofDigits (bits n).reverse

/-- One reverse-and-add step in base 2. -/
def step (n : Nat) : Nat := n + rev n

/-- The binary representation of `n` reads the same in both directions. -/
def IsPal (n : Nat) : Prop := (bits n).reverse = bits n

/-- `iter f k x` applies `f` to `x` exactly `k` times. -/
def iter (f : Nat → Nat) : Nat → Nat → Nat
  | 0, x => x
  | k + 1, x => iter f k (f x)

/-- `n` is a Lychrel number in base 2: no iterate of reverse-and-add is a palindrome. -/
def IsLychrel (n : Nat) : Prop := ∀ k, ¬ IsPal (iter step k n)

/-! ## `bits` and `ofDigits` -/

theorem bits_zero : bits 0 = [] := by
  rw [bits]; simp

theorem bits_of_ne_zero {n : Nat} (h : n ≠ 0) : bits n = (n % 2 == 1) :: bits (n / 2) := by
  rw [bits]; simp [h]

theorem ofDigits_bits (n : Nat) : ofDigits (bits n) = n := by
  induction n using Nat.strongRecOn with
  | ind n ih =>
    by_cases h : n = 0
    · subst h; simp [bits_zero, ofDigits]
    · rw [bits_of_ne_zero h, ofDigits, ih (n / 2) (by omega)]
      rcases Nat.mod_two_eq_zero_or_one n with h2 | h2 <;> simp [h2] <;> omega

theorem ofDigits_pos {l : List Bool} (h : l.getLast? = some true) : 0 < ofDigits l := by
  induction l with
  | nil => simp at h
  | cons b t ih =>
    cases t with
    | nil => simp at h; subst h; simp [ofDigits]
    | cons c t' =>
      have ht : (c :: t').getLast? = some true := by
        simpa [List.getLast?_cons] using h
      have := ih ht
      simp only [ofDigits] at this ⊢
      omega

/-- On a digit list whose most significant digit is `1`, `bits` inverts `ofDigits`. -/
theorem bits_ofDigits {l : List Bool} (h : l.getLast? = some true) : bits (ofDigits l) = l := by
  induction l with
  | nil => simp at h
  | cons b t ih =>
    cases t with
    | nil =>
      simp at h; subst h
      have h1 : ofDigits [true] = 1 := rfl
      rw [h1, bits_of_ne_zero (by decide)]
      simp [bits_zero]
    | cons c t' =>
      have ht : (c :: t').getLast? = some true := by
        simpa [List.getLast?_cons] using h
      have hpos := ofDigits_pos ht
      have hval : ofDigits (b :: c :: t') = b.toNat + 2 * ofDigits (c :: t') := rfl
      rw [hval, bits_of_ne_zero (by omega)]
      have hdiv : (b.toNat + 2 * ofDigits (c :: t')) / 2 = ofDigits (c :: t') := by
        cases b <;> simp <;> omega
      have hmod : ((b.toNat + 2 * ofDigits (c :: t')) % 2 == 1) = b := by
        cases b <;> simp <;> omega
      rw [hdiv, hmod, ih ht]

theorem rev_ofDigits {l : List Bool} (h : l.getLast? = some true) :
    rev (ofDigits l) = ofDigits l.reverse := by
  simp [rev, bits_ofDigits h]

theorem step_ofDigits {l : List Bool} (h : l.getLast? = some true) :
    step (ofDigits l) = ofDigits l + ofDigits l.reverse := by
  simp [step, rev_ofDigits h]

theorem isPal_ofDigits {l : List Bool} (h : l.getLast? = some true) :
    IsPal (ofDigits l) ↔ l.reverse = l := by
  simp [IsPal, bits_ofDigits h]

/-! ## Arithmetic of digit lists -/

theorem ofDigits_append (l₁ l₂ : List Bool) :
    ofDigits (l₁ ++ l₂) = ofDigits l₁ + 2 ^ l₁.length * ofDigits l₂ := by
  induction l₁ with
  | nil => simp [ofDigits]
  | cons b t ih =>
    simp only [List.cons_append, ofDigits, ih, List.length_cons, Nat.pow_succ]
    grind

theorem ofDigits_replicate_false (n : Nat) : ofDigits (List.replicate n false) = 0 := by
  induction n with
  | zero => rfl
  | succ n ih => simp [List.replicate_succ, ofDigits, ih]

theorem ofDigits_replicate_true (n : Nat) : ofDigits (List.replicate n true) + 1 = 2 ^ n := by
  induction n with
  | zero => rfl
  | succ n ih => simp only [List.replicate_succ, ofDigits, Bool.toNat_true, Nat.pow_succ]; omega

/-- Equal-length digit lists with the same value are equal. -/
theorem ofDigits_inj : ∀ {l₁ l₂ : List Bool},
    l₁.length = l₂.length → ofDigits l₁ = ofDigits l₂ → l₁ = l₂
  | [], [], _, _ => rfl
  | b₁ :: t₁, b₂ :: t₂, hl, hv => by
    simp only [ofDigits] at hv
    have hb : b₁ = b₂ := by cases b₁ <;> cases b₂ <;> simp at hv ⊢ <;> omega
    subst hb
    have ht : ofDigits t₁ = ofDigits t₂ := by omega
    rw [ofDigits_inj (by simpa using hl) ht]

/-- Palindromes are exactly the fixed points of `rev`. -/
theorem isPal_iff_rev (n : Nat) : IsPal n ↔ rev n = n := by
  constructor
  · intro h
    simp only [IsPal] at h
    simp only [rev, h, ofDigits_bits]
  · intro h
    apply ofDigits_inj (by simp)
    simp only [rev] at h
    rw [h, ofDigits_bits]

/-- The usual formal definition: `n` is a palindrome iff `F(n) = 2 n`. -/
theorem isPal_iff_step (n : Nat) : IsPal n ↔ step n = 2 * n := by
  rw [isPal_iff_rev, step]; omega

/-! ## Iteration -/

theorem iter_add (f : Nat → Nat) (m n x : Nat) : iter f (m + n) x = iter f m (iter f n x) := by
  induction n generalizing x with
  | zero => rfl
  | succ n ih => exact ih (f x)

theorem iter_succ' (f : Nat → Nat) (k x : Nat) : iter f (k + 1) x = f (iter f k x) := by
  rw [Nat.add_comm, iter_add]; rfl

end Lychrel
