/-!
# Reverse-and-add in an arbitrary base `b ≥ 2`

Lean 4 core only (no Mathlib). Digit lists are least significant digit first.

* `digits b n`     — base-`b` digits of `n` (`digits b 0 = []`).
* `ofDigits b l`   — value of a digit list.
* `rev b n`        — reverse the base-`b` digits of `n`.
* `step b n`       — one reverse-and-add step, `n + rev b n`.
* `IsPal b n`      — the base-`b` representation of `n` is a palindrome.
* `IsLychrel b n`  — no iterate `step b`^[k] n, k = 0, 1, 2, …, is a palindrome.

`isPal_iff_step` shows `IsPal b n ↔ step b n = 2 * n`, the usual formal definition.
-/

namespace Lychrel.Gen

/-- Base-`b` digits of `n`, least significant first (empty for `n = 0`; junk for `b < 2`). -/
def digits (b n : Nat) : List Nat :=
  if h : 2 ≤ b ∧ 0 < n then n % b :: digits b (n / b) else []
termination_by n
decreasing_by exact Nat.div_lt_self h.2 h.1

/-- Value of a digit list (least significant first) in base `b`. -/
def ofDigits (b : Nat) : List Nat → Nat
  | [] => 0
  | d :: l => d + b * ofDigits b l

def rev (b n : Nat) : Nat := ofDigits b (digits b n).reverse

def step (b n : Nat) : Nat := n + rev b n

def IsPal (b n : Nat) : Prop := (digits b n).reverse = digits b n

def iter (f : Nat → Nat) : Nat → Nat → Nat
  | 0, x => x
  | k + 1, x => iter f k (f x)

def IsLychrel (b n : Nat) : Prop := ∀ k, ¬ IsPal b (iter (step b) k n)

/-- A digit list that is the representation of its value: digits `< b`, top digit `≠ 0`. -/
def Normal (b : Nat) (l : List Nat) : Prop :=
  l.all (fun d => decide (d < b)) = true ∧ l.getLast?.getD 0 ≠ 0

/-- The repunit `11…1` (n ones) in base `b`. -/
def repunit (b n : Nat) : Nat := ofDigits b (List.replicate n 1)

/-! ## Digits -/

variable {b : Nat}

theorem digits_zero : digits b 0 = [] := by
  rw [digits]; simp

theorem digits_of_pos (hb : 2 ≤ b) {n : Nat} (hn : 0 < n) :
    digits b n = n % b :: digits b (n / b) := by
  rw [digits]; simp [hb, hn]

theorem ofDigits_digits (hb : 2 ≤ b) (n : Nat) : ofDigits b (digits b n) = n := by
  induction n using Nat.strongRecOn with
  | ind n ih =>
    rcases Nat.eq_zero_or_pos n with h | h
    · subst h; simp [digits_zero, ofDigits]
    · rw [digits_of_pos hb h, ofDigits, ih (n / b) (Nat.div_lt_self h hb)]
      exact Nat.mod_add_div n b

theorem digits_all_lt (hb : 2 ≤ b) (n : Nat) : (digits b n).all (fun d => decide (d < b)) = true := by
  induction n using Nat.strongRecOn with
  | ind n ih =>
    rcases Nat.eq_zero_or_pos n with h | h
    · subst h; simp [digits_zero]
    · rw [digits_of_pos hb h, List.all_cons, ih (n / b) (Nat.div_lt_self h hb)]
      simp [Nat.mod_lt n (by omega : b > 0)]

theorem ofDigits_pos (hb : 0 < b) {l : List Nat} (h : l.getLast?.getD 0 ≠ 0) : 0 < ofDigits b l := by
  induction l with
  | nil => simp at h
  | cons d t ih =>
    cases t with
    | nil => simp at h; simp [ofDigits]; omega
    | cons c t' =>
      have ht : (c :: t').getLast?.getD 0 ≠ 0 := by simpa [List.getLast?_cons] using h
      have := ih ht
      simp only [ofDigits] at this ⊢
      have : 0 < b * (c + b * ofDigits b t') := Nat.mul_pos hb this
      omega

/-- On a normal digit list, `digits` inverts `ofDigits`. -/
theorem digits_ofDigits (hb : 2 ≤ b) {l : List Nat} (h : Normal b l) : digits b (ofDigits b l) = l := by
  induction l with
  | nil => simp [Normal] at h
  | cons d t ih =>
    obtain ⟨hall, hlast⟩ := h
    simp only [List.all_cons, Bool.and_eq_true, decide_eq_true_eq] at hall
    obtain ⟨hd, ht⟩ := hall
    cases t with
    | nil =>
      simp at hlast
      have hval : ofDigits b [d] = d := by simp [ofDigits]
      rw [hval, digits_of_pos hb (by omega), Nat.mod_eq_of_lt hd, Nat.div_eq_of_lt hd, digits_zero]
    | cons c t' =>
      have hn : Normal b (c :: t') := ⟨ht, by simpa [List.getLast?_cons] using hlast⟩
      have hpos : 0 < ofDigits b (c :: t') := ofDigits_pos (by omega) hn.2
      have hval : ofDigits b (d :: c :: t') = d + b * ofDigits b (c :: t') := rfl
      rw [hval, digits_of_pos hb (by have := Nat.mul_pos (by omega : 0 < b) hpos; omega)]
      have hmod : (d + b * ofDigits b (c :: t')) % b = d := by
        rw [Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hd]
      have hdiv : (d + b * ofDigits b (c :: t')) / b = ofDigits b (c :: t') := by
        rw [Nat.add_mul_div_left _ _ (by omega), Nat.div_eq_of_lt hd, Nat.zero_add]
      rw [hmod, hdiv, ih hn]

theorem rev_ofDigits (hb : 2 ≤ b) {l : List Nat} (h : Normal b l) :
    rev b (ofDigits b l) = ofDigits b l.reverse := by
  simp [rev, digits_ofDigits hb h]

theorem step_ofDigits (hb : 2 ≤ b) {l : List Nat} (h : Normal b l) :
    step b (ofDigits b l) = ofDigits b l + ofDigits b l.reverse := by
  simp [step, rev_ofDigits hb h]

theorem isPal_ofDigits (hb : 2 ≤ b) {l : List Nat} (h : Normal b l) :
    IsPal b (ofDigits b l) ↔ l.reverse = l := by
  simp [IsPal, digits_ofDigits hb h]

/-! ## Arithmetic of digit lists -/

theorem ofDigits_nil : ofDigits b [] = 0 := rfl
theorem ofDigits_cons (d : Nat) (l : List Nat) : ofDigits b (d :: l) = d + b * ofDigits b l := rfl

theorem ofDigits_append (l₁ l₂ : List Nat) :
    ofDigits b (l₁ ++ l₂) = ofDigits b l₁ + b ^ l₁.length * ofDigits b l₂ := by
  induction l₁ with
  | nil => simp [ofDigits]
  | cons d t ih =>
    simp only [List.cons_append, ofDigits, ih, List.length_cons, Nat.pow_succ]
    grind

theorem ofDigits_replicate (n d : Nat) : ofDigits b (List.replicate n d) = d * repunit b n := by
  induction n with
  | zero => simp [repunit, ofDigits]
  | succ n ih =>
    simp only [repunit, List.replicate_succ, ofDigits] at ih ⊢
    rw [ih]; grind

theorem repunit_spec (hb : 1 ≤ b) (n : Nat) : repunit b n * (b - 1) + 1 = b ^ n := by
  induction n with
  | zero => simp [repunit, ofDigits]
  | succ n ih =>
    simp only [repunit, List.replicate_succ, ofDigits] at ih ⊢
    obtain ⟨c, rfl⟩ : ∃ c, b = c + 1 := ⟨b - 1, by omega⟩
    simp only [Nat.add_sub_cancel] at ih ⊢
    rw [Nat.pow_succ, ← ih]
    grind

/-- Equal-length digit lists (digits `< b`) with the same value are equal. -/
theorem ofDigits_inj : ∀ {l₁ l₂ : List Nat},
    l₁.all (fun d => decide (d < b)) = true → l₂.all (fun d => decide (d < b)) = true →
    l₁.length = l₂.length → ofDigits b l₁ = ofDigits b l₂ → l₁ = l₂
  | [], [], _, _, _, _ => rfl
  | d₁ :: t₁, d₂ :: t₂, h₁, h₂, hl, hv => by
    simp only [List.all_cons, Bool.and_eq_true, decide_eq_true_eq] at h₁ h₂
    simp only [ofDigits] at hv
    have hb : 0 < b := by omega
    have hd : d₁ = d₂ := by
      have e := congrArg (· % b) hv
      simp only [Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt h₁.1, Nat.mod_eq_of_lt h₂.1] at e
      exact e
    subst hd
    have ht : ofDigits b t₁ = ofDigits b t₂ := by
      have := Nat.eq_of_mul_eq_mul_left hb (by omega : b * ofDigits b t₁ = b * ofDigits b t₂)
      exact this
    rw [ofDigits_inj h₁.2 h₂.2 (by simpa using hl) ht]

theorem isPal_iff_rev (hb : 2 ≤ b) (n : Nat) : IsPal b n ↔ rev b n = n := by
  constructor
  · intro h
    simp only [IsPal] at h
    simp only [rev, h, ofDigits_digits hb]
  · intro h
    simp only [rev] at h
    apply ofDigits_inj (b := b) _ (digits_all_lt hb n) (by simp)
    · rw [h, ofDigits_digits hb]
    · have := digits_all_lt hb n
      simpa [List.all_reverse] using this

/-- The usual formal definition: `n` is a palindrome iff reverse-and-add doubles it. -/
theorem isPal_iff_step (hb : 2 ≤ b) (n : Nat) : IsPal b n ↔ step b n = 2 * n := by
  rw [isPal_iff_rev hb, step]; omega

/-! ## Iteration and non-palindromes -/

theorem iter_add (f : Nat → Nat) (m n x : Nat) : iter f (m + n) x = iter f m (iter f n x) := by
  induction n generalizing x with
  | zero => rfl
  | succ n ih => exact ih (f x)

theorem iter_succ' (f : Nat → Nat) (k x : Nat) : iter f (k + 1) x = f (iter f k x) := by
  rw [Nat.add_comm, iter_add]; rfl

theorem rev_ne_of_take {l : List Nat} (m : Nat) (h : l.reverse.take m ≠ l.take m) : l.reverse ≠ l :=
  fun e => h (by rw [e])

/-- `IsLychrel` in the form used in the literature. -/
theorem lychrel_iff (hb : 2 ≤ b) (n : Nat) :
    IsLychrel b n ↔ ∀ k, iter (step b) (k + 1) n ≠ 2 * iter (step b) k n := by
  simp only [IsLychrel, isPal_iff_step hb, iter_succ']

end Lychrel.Gen

namespace Lychrel.Gen
theorem repunit_zero (b : Nat) : repunit b 0 = 0 := rfl
theorem repunit_succ (b n : Nat) : repunit b (n + 1) = 1 + b * repunit b n := by
  simp [repunit, List.replicate_succ, ofDigits]
end Lychrel.Gen
