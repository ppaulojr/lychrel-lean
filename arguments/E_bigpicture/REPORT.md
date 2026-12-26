# Agent E: "almost all" theorems and universality

Independent checks: |F(D_n)| for n = 2..7, the run lengths in F^100000(196) (longest run of one
digit 5, of equal pair sums 7), and the base-2 timer. Correction: the timer enters Sprague's
family cycle after exactly 2(a - b) steps (checked for five (a, b) pairs counting all four
phases of the cycle), two steps later than the 2(a - b - 1) stated below.

## 1. Ideas examined
- (a) A Tao-style "almost all" theorem: injectivity of F, shrinkage of images, the heuristic chance of a palindrome, whether levels of F^k(x) behave like a product measure, what equidistribution would suffice.
- (b) Whether reverse-and-add can simulate a counter machine, in base 2, base 10 and other bases.

## 2. Results

**(a) Almost-all theorems**
- PROVED: F(x) determines the pair-sum vector s(x). Hence |F(D_n)| = 18*19^(floor(n/2)-1)*10^[n odd], where D_n is the set of n-digit numbers. CHECKED for n <= 11 (`fibres.cpp`).
- CHECKED: trajectories merge for about 2.5-3n steps, then stop merging (distinct F^k(x) for x in D_n: 33,429 for n = 8; 403,960 for n = 10; about 2.79*10^6 for n = 11).
- PROVED (transfer matrix, matches brute force for n <= 7): P(F^2(X) is a palindrome) = Theta(0.810^n).
- CHECKED: the product-measure picture is wrong at the exponential scale. After an overflow step neighbouring levels share a digit (correlation +0.20) and "all levels carry-free" decays at 0.641 per level (0.56 after non-overflow steps), for random starts and along 196 up to k = 2*10^5.
- CHECKED: a heuristic model calibrated on these rates matches simulation (fraction of n-digit numbers reaching a palindrome, model vs Monte Carlo: n = 8, 0.686 vs 0.702; n = 16, 0.155 vs 0.153; n = 30, 0.0065 vs 0.0064). Expected palindromes along 196: 3.4 from step 1, 1.3*10^-4 from step 100, 10^-40 from step 1000, 10^-4006 after step 10^5.
- PROVED counting fact: the law of F^k(X) has atoms of mass at least 1/|D_n| on at most about 10^(0.56n) points; once the model probability falls below that (k about 10-23n), any bound reduces to statements about individual trajectories.

**(b) Universality**
- PROVED ("length blindness"): a run of levels with constant pair sum maps to a constant run except one digit; only the carry crosses it. Counters must be block lengths and zero tests must be collisions.
- CHECKED in base 2: timer (10 1^a 01 0^b with a >= b+2: upper block frozen, lower grows by 1 every 2 steps), transfer with equality test (8-block number switching pattern when two blocks reach equal length), halting (10 1^30 01 0^33 becomes a palindrome at step 45). Files in `b/`.
- CHECKED: base-2 dynamics run down quickly (at most 3 phases of linear growth in random seeds).
- CHECKED: structures are fragile in other bases; in base 10 a block of length a dies after about 1.12a steps. F^(10^5)(196) has no long runs.

## 3. Verdicts
- (a) Dead as a route to 196 or any specific number. The sufficient statement P(F^k(X) palindrome) <= C*theta^(n+k) would imply that a base-10 Lychrel number exists, itself open. Beyond about 20n steps no randomness is left to average over. Plausible first lemma (provable, says nothing about Lychrel numbers): P(some F^k(x), k <= K, is a palindrome) = O(0.8103^n) for each fixed K (PROVED for K = 2).
- (b) Base 10: dead for now (no persistent counter). Base 2: alive as a separate question; universality perhaps 10-30% (SPECULATION).

## 4. Next step proposed
Settle whether base-2 reverse-and-add is universal: extend the family search to shrinking blocks and two-phase laps, and look for a number whose phase sequence depends non-periodically on a block length. Either outcome is a theorem (undecidability in base 2, or eventual periodicity of structured base-2 numbers).
