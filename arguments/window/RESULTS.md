# Two-step window test (26 Dec 2026)

Question: does looking at two consecutive iterates (x_{k-1}, x_k) bound the number of
levels needed to rule out that F(x_k) is a palindrome? (Agent B's "carry-chain
rigidity" lead.)

Definitions (agent B's convention): V_D(x) = length, pair sums of the D outermost and D
innermost levels (the middle digit counts as the innermost level when the length is odd).
d0(x_k) = least D such that V_D(x_k) alone rules out a palindrome.
d1(x_k) = least D such that V_D(x_{k-1}) and V_D(x_k) together rule it out.

Method: `win.c`, exact. Reads the hidden levels of z0 from the outside in with state
(low carry, high carry, previous high digit), 40 states, both palindrome modes; long
hidden stretches use powers of the one-level relation.

Validation:
- `bf.py`: 1,200 small cases against full enumeration, 0 mismatches.
- d0 equals agent B's depth on all 100,000 steps of 196.
- Self-check at every step: the window finds no witness at D = d0.
- k = 35276: d1 = 13, as forced by agent B's 32-step fooling segment.
- k = 39292: d1 = 11 (d0 = 13), agent B's rigidity case.

Results for 196, k = 1..100,000 (`w196.txt`, columns k n ov d0 d1):
- The window lowers the depth in 1.85% of steps: 4.45% of steps that overflowed,
  0 of the 58,513 steps that did not.
- Records are identical for d0 and d1: 8 at k=93, 9 at 10513, 10 at 12682, 13 at 35276.
- Of the 20 steps with d0 >= 10, the window helps in 2 (39292: 13 -> 11; 66727: 11 -> 10).
- Tails: P(d >= D) for D = 2..10: d0 0.320 0.108 0.042 0.015 0.0060 0.0025 0.0009 0.0004 0.0002;
  d1 0.316 0.097 0.039 0.014 0.0054 0.0022 0.0009 0.0004 0.0002. Both lose about 60% per level.
- Three random 300-digit seeds (`wrnd1-3.txt`, seeds in `seeds.txt`): lowered in 1.79-1.89%
  of steps, same tails, maxima 12-13, records of d1 equal or one below those of d0.

Verdict: the carry-chain mechanism is real but rare and misses the deep steps. With a
two-step window the needed depth grows like d0 (about ln k), so it gives no bounded
certificate. Together with the 32-step fooling segments, fixed-window local arguments
are closed in practice (evidence, not a proof that the records grow forever).
