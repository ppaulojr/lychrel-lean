# Agent B: exact palindrome conditions, and why local arguments fail

Independent checks: the overflow theorem's count (1,456 below 10^7), the depth 13 at k = 35276
and k = 39292 (middle digit counted as a level), and the fooling segment at k = 35276
(re-run from scratch: all 33 views agree on length, the 12 outer and 12 inner pair sums and the
middle digit, and F(z_32) is a palindrome). Views here are pair sums, not digits. The rigidity
case at k = 39292 was later confirmed exactly by `../window/` (d1 = 11).

## 1. Ideas examined
- (a) Exact conditions on the pair sums for F(x), and for F(F(x)), to be a palindrome.
- (b) A certificate depth d(x): how many outer and inner levels are needed to prove F(x) is not a palindrome.
- (c) Whether any argument that sees a bounded number of levels at the ends, possibly over a window of T steps, can prove 196 is Lychrel.
- (d) Non-local quantities: the digit-sum ratio, and carry chains forced after an overflow step.

## 2. What I proved or tested

**L1 (PROVED).** Without overflow, F(x) is a palindrome iff c_i = c_{n-1-i} for all i (because s is symmetric). Then c_{i+1} = c_{n-i}, which gives c_m = c_{m-2} for all m. Since c_0 = c_{n-1} = 0 and c_n = 0, every carry is 0.

**L2 (PROVED).** Both digits of a level equal (s_i + a carry) mod 10, so they differ by at most 1 mod 10.

**Overflow theorem (PROVED).** F(x) is a palindrome with c_n = 1 iff s_0 = 11 and every s_i is 0 or 11. For odd n this forces the middle digit to be 0. Then F(x) = 11*T, where T = sum of [s_i = 11]*10^i is a palindrome in digits 0 and 1.
- Proof: y_0 = y_n forces s_0 = 11. With L_i = c_i and H_i = c_{n-i}, the condition y_i = y_{n-i} reads s_i + L_i = s_{i-1} + H_i (mod 10). If s_{i-1} is 0 or 11, then L_i = [s_{i-1} = 11], so s_i = H_i (mod 10), which forces s_i to be 0 or 11. Induct from i = 1.
- Number of such n-digit x: 8*9^(floor(n/2)-1).
- CHECKED (`char_check.c`, `char_check_out14.txt`): all x <= 10^7; every x with at most 14 digits by exhaustive pair-sum enumeration (counts equal the closed forms); 80,000 random cases up to 3,000 digits.
- Corollary (PROVED): after an overflow step the leading digit is 1, so the next image cannot be an overflow palindrome.

**F^(-2)(palindromes)** (PROVED; CHECKED for all w <= 10^7 and all w with up to 12 digits by `f2_check.c`).
- If the first step does not overflow, each level of w must satisfy one of: c_i = c_{n-1-i} and (s_i + c_i) mod 10 <= 4; or c_i != c_{n-1-i} and s_i mod 10 in {0..4, 9}.
- If the first step overflows, neighbouring levels are coupled: (s_i + c_i) mod 10 + (s_{i-1} + c_{n-i}) mod 10 <= 9.
- Exact decay rates per two digits (`f2_dp.c`): 0.540 without the first overflow, 0.657 with it. A Monte Carlo at n = 30 and 31 agrees (`f2_mc.c`).

**Certificate depth (formula PROVED).** Let delta(i) = min(i+1, L-i), where L is the number of levels. Then d = max(d_no, d_ov), with d_no the smallest delta(i) over levels with s_i >= 10 and d_ov the smallest delta(i) over levels with s_i not in {0, 11}.

**Depth statistics for k <= 10^5 (CHECKED; `depth.c`, `r196_depth.txt`, `depth_null.txt`).**

| d | share of 196 iterates |
|---|---|
| 1 | 68.0% |
| 2 | 21.3% |
| 3 | 6.5% |
| 4 | 2.7% |

- Maximum 13, at k = 35276 and k = 39292. Records: 8 at k = 93, 9 at 10513, 10 at 12682, 13 at 35276.
- Each extra level keeps about 39% of the cases (30% for i.i.d. digits). Running maximum fits about 1.06 ln k + 0.8.
- Five random 300-digit starting numbers give the same histograms, with maxima of 12 and 13.
- Looking at one end only needs far more depth: up to 31 from the outside, up to 27 from the inside.

**Meta-theorem (PROVED, elementary).** Let V_D(x) be the length of x plus its outer D and inner D levels. Any abstraction that depends only on V_D and over-approximates the real transitions can exclude palindromes only if d(x_k) <= D for every k. For windows of T steps the same holds with d_T, the least D such that every orbit segment z_0..z_T with V_D(z_j) = V_D(x_{k-T+j}) has F(z_T) non-palindromic.

**Fooling segment (CHECKED).** At k = 35276, with D = 12 and T = 32: z_0 differs from x_35244 in 13,115 digits; all 33 depth-12 views agree with the real ones; F(z_32) is a palindrome (`witness_196_k35276_T32_D12.txt`, `check_witness.py`). Hence no argument with depth <= 12 and window <= 32 can prove 196 Lychrel. More fooling segments: T = 32 at k = 60377, 64671, 91412 (D = 10), and T = 24 at k = 53144. The search is heuristic; it failed at T = 32 for k = 65658 and 66727, and at T >= 40 for k = 35276.

**Rigidity at k = 39292.** Here d = 13 but a window of two steps certifies at depth 11: the step 39291 -> 39292 overflowed; the views force a carry of 0 out of the first middle level next to a 9, which forces every middle pair sum of x_39291 to be 9, a chain through about 8,140 levels that contradicts the inner view.

**Digit-sum ratio.** By Kummer's carry count, 9*(number of carries) = 2S(x) - S(F(x)). A palindrome forces S(F(x))/S(x) = 2 (no overflow) or 4/11 (overflow). CHECKED (`dsum_out.txt`): the ratio stays in [0.58, 1.73] for all k >= 1 and in [0.95, 1.04] once n >= 10^4; the density S/n stays in [3.75, 5.47] once n >= 100.

## 3. Verdicts
- Single-view local arguments: dead (obstruction proved; d grows like ln k, as for random seeds; unbounded d is a CONJECTURE).
- Windowed local arguments: dead for D <= 12 and T <= 32 (CHECKED).
- Digit-sum ratio: a clean reformulation, alive only as a target.
- Carry chains forced after an overflow: the only non-local exclusion mechanism found. Followed up in `../window/`: it acts in 1.85% of steps and never at the record depths.
