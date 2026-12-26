# Agent C: hidden structure in the 196 trajectory

Independent checks: overflow fraction 0.41487 for k <= 10^5 and maximal runs 4 (no overflow)
and 3 (overflow) from the shared length file; F1, F3 and F6 re-derived by hand.

## 1. Ideas examined
- Is the 196 trajectory statistically different from trajectories of random large seeds? About 1,200 statistics: digits near the ends versus the middle, pair sums, carries, dependence between neighbouring levels and inside a level, run lengths, the overflow sequence, compressibility, closeness to palindromes, early regime.
- Which structure does F force on every trajectory, and could an invariant use any of it?
- Which small seeds belong to 196's thread.

## 2. Results

**Method.** `tstat.c` records 16 statistics per step plus end and bulk tables (checked against `ra` and two independent Python checks). Trajectories of 10^5 steps for 196, 48 random seeds (12 each of 50, 200, 500 and 2000 digits) and the 12 smallest other Lychrel-candidate threads. Windows E = steps 10^3-10^4 and L = 5*10^4-10^5, split by overflow history.

**196 is typical (CHECKED).** Reference A: 24 trajectories matched in length. Reference B: all 60, late window only. The main test compares 196's largest |z| with each reference trajectory's largest |z| scored against the others.

| Comparison | 196 | References | p |
|---|---|---|---|
| A, largest abs z | 4.83 | median 4.47 (3.42-8.45) | 0.44 |
| A, number of abs z > 3 | 5 | median 9 | 0.88 |
| A, smallest Holm q | 0.081 | | |
| B, largest abs z | 2.85 | median 3.44 | 0.87 |
| B, smallest Holm q | 1.0 | | |

Follow-ups on the largest deviations (outer carry-free depth 30 at step 9776, compressibility, a parity cell) do not survive. Overflow fraction for k <= 10^5: 0.41487 against 0.41380 +- 0.00076.

**Structure forced on every trajectory.**
- **F1, end automaton (PROVED).** With t = top digit + bottom digit and c the carry into the top position: overflow iff t + c >= 10; without overflow the next t is 2t + c; after overflow it is t - 9, or 10 when t = 9. Hence at most 4 non-overflow steps and at most 3 overflow steps in a row; length grows by 1/5 to 3/4 digit per step.
- **F2, boundary layer (CHECKED).** Digit distributions differ from uniform only within 3-4 digits of each end. The leading digit is 1 in 46.6% of iterates.
- **F3, carry mirror (PROVED).** The carry into high position n-1-i equals the carry into low position i+2 unless s_{i+1} = 9. Consequences: correlation -0.42 between level differences two apart; partial sums of differences stay within about 0.42*sqrt(h).
- **F4, after an overflow step (CHECKED).** Neighbouring pair sums correlate 0.37; runs of carry-free levels shrink by 0.635 per level (transfer matrix: 0.641), against 0.565 after non-overflow steps. 77% of the 493 distinct first palindromes (>= 8 digits) reached from x < 10^6 come from an iterate produced by an overflow step, while overflow steps are 41% of all steps.
- **F5, bulk (CHECKED).** Uniform digits, nearly independent neighbours; general compressors do no better than on a shuffled copy.
- **F6, residues (PROVED).** F(x) = 2x mod 9; F(x) = 0 mod 11 for even length and 2x mod 11 for odd length. So F^k(196) = 7*2^k mod 9, never divisible by 3. This excludes nothing.

**196's thread (CHECKED; `threads.py`).** 173 threads among the 115,965 numbers <= 10^6 that reach no palindrome within 300 steps. 196's thread has 516 members <= 10^6 (196, 295, 394, 493, 592, 689, 691, 788, 790, 887, 986, 1495, ...). Other threads start 879, 1997, 7059, 9999, 10553, 10563, ...

## 3. Verdicts
- 196-specific statistical structure: dead for k <= 10^5.
- F-forced structure as the basis of an invariant: dead on its own (every exact constraint also holds on trajectories that reach palindromes).
- "The trajectory eventually falls into structure": no support.
- F3 and F4 as tools: alive; they describe where palindromes come from.

## 4. Next step proposed
An exact automaton for "an overflow step followed by a carry-free iterate", the route of 77% of observed palindromes, giving the set one step before a palindrome that any invariant must avoid.
