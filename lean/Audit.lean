import Lychrel
open Lychrel

/-! Audit file — not part of the library. Run with `lake env lean Audit.lean`. -/

-- 1. Axioms behind the main results (an admitted step would show up as `sorryAx`).
#print axioms lychrel_22
#print axioms lychrel_22'

-- 2. The exact statements and definitions being trusted.
#check (lychrel_22 : IsLychrel 22)
#check (lychrel_22' : ∀ k, iter step (k + 1) 22 ≠ 2 * iter step k 22)
#print IsLychrel
#print IsPal
#print step
#print rev
#print bits
#print ofDigits

-- 3. The definitions compute what they should (compiled evaluation).
def show2 (n : Nat) : String := String.ofList ((bits n).reverse.map (fun b => if b then '1' else '0'))
#eval show2 22                                         -- "10110"
#eval (List.range 9).map (fun k => show2 (iter step k 22))
#eval ((bits 9).reverse == bits 9, (bits 21).reverse == bits 21, (bits 22).reverse == bits 22)
                                                       -- (true, true, false): 1001, 10101 vs 10110

-- 4. `IsLychrel` is not vacuous: 6 = 110₂ → 6 + 3 = 9 = 1001₂, a palindrome.
theorem not_lychrel_6 : ¬ IsLychrel 6 := by
  intro h
  apply h 1
  show IsPal (step (ofDigits [false, true, true]))
  rw [step_lit (l' := [true, false, false, true]) (by decide) (by decide),
    isPal_ofDigits (by decide)]
  decide
#print axioms not_lychrel_6
