# Agent D: invariant hunting

Goal: a set S closed under F, containing no palindrome and containing the tail of 196's
trajectory. Independent checks: the carry identities (derived by hand and tested on 220,000
cases), x_k = 0 mod 11 and x_k = 7*2^k mod 9 at k = 10^3, 10^4, 10^5.

## 1. Ideas examined
- (a) Congruences: x mod m, allowed to depend on the length.
- (b) Pair congruences: (x mod m, rev(x) mod m).
- (c) Additive counting invariants: a sum over levels of a weight table, plus a middle-digit term, mod m.
- (d) Bounded-view sets: decided by only the outer (or inner) D levels.
- (e) General regular invariants: an automaton reading levels from the outside in.

## 2. Results

**Congruences**
- PROVED: F(x) mod m (and rev(x) mod m) is a function of (x mod m, length) only when m divides 99.
- PROVED, CHECKED for m <= 3000 and n >= 33: the residues mod m of n-digit palindromes are all r, except that if 10 | m then r is not divisible by 10, and if 11 | m and n is even then r is divisible by 11 (`src/palres.py`).
- PROVED: once some iterate has even length, every later iterate is 0 mod 11; if x_k ends in 0, x_{k+1} does not. For 196: x_k = 0 mod 11 for k >= 3; last digit 0 in 5.6% of steps, never twice in a row.
- **Corollary, PROVED.** For every modulus and every seed, at least one of any two consecutive long iterates is congruent to a palindrome of its own length. No congruence argument can separate any trajectory from palindromes.
- **Carry identity, PROVED.** With E the carry string read in reverse: without overflow, y - rev(y) = 99E (a one-line proof of L1); with overflow, rev(y) = 10y - 99(10E + 1), so an overflow image is a palindrome exactly when y = 11(10E + 1), every digit 0, 1 or 2 (`src/ovpal.c`).
- Pair congruences, CHECKED: for every m <= 3000, some x_k with k <= 10^5 lands in a class that palindromes occupy.

**Additive invariants (CHECKED).** 74 configurations: weight tables keyed by level position from the outside (period 1-6), from the middle, or both, with special tables for the outermost/innermost levels; moduli 2, 3, 5, 7, 11, 13; tables allowed to depend on the overflow flag; vector-valued. Linear filter by `src/nullsp.c`, then refinement on 18,000 random iterates (`src/gfp.py`), validated on 9,000 fresh ones. Nothing survives beyond length-only weights, identities true of every image, digit sum mod 3 and x mod 11 (`out/sweep_part2.jsonl`). Prime powers (4, 8, 9, 25, 27) not run.

Byproduct, PROVED: in odd-length images without overflow, (#levels with top = bottom + 1) - (#levels with bottom = top + 1), wrapping pairs excluded, is 1 if the middle digit is odd and 0 otherwise.

**Regular invariants**
- Bounded views, PROVED by exhaustive computation (`src/views.py`): with the inner carry free, every view of the outer D <= 3 levels reaches a palindromic view (within 2, 8 and 14 steps); the largest closed palindrome-free view set is empty.
- CHECKED for 196: iterates with k >= 5*10^4 have palindromic outer views up to depth 27 (k = 97,495) and inner views up to depth 23.
- Pumping, PROVED: an N-state invariant yields families X U^j Y V^j Z inside S for all j; no checkable contradiction since Y is random-looking.
- SAT learner, CHECKED: with positives F^0..F^11 of 196, every automaton with up to 8 states is unsatisfiable (2,335 palindrome counterexamples, 6,540 closure implications, 111 s). Any regular invariant containing these 12 iterates needs at least 9 states.

## 3. Verdicts
- Congruences: dead in general (proved).
- Pair congruences: dead for 196 up to m = 3000 (SPECULATION: dead for all m).
- Additive invariants: dead in the 74 classes searched.
- Bounded views: dead.
- General regular invariants: alive in principle, unpromising.

## 4. Next step proposed
Re-run the SAT learner with tail positives and a growing number of iterates (12, 24, 48) and record the state lower bound each time.
