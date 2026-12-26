# Brief: looking for an ARGUMENT that 196 is a Lychrel number (base 10)

You are one of five agents working in parallel, each on a different angle. A coordinator will
combine the reports. Read this whole file before starting.

## The problem
F(x) = x + rev(x) in base 10 (rev = digit reversal). x is a Lychrel number if no F^k(x), k >= 0,
is a palindrome. Open problem: is 196 a Lychrel number? Its trajectory has been followed by others
to numbers with over a billion digits without a palindrome (we have not checked those runs).

Notation. x = a_{n-1} ... a_1 a_0 (a_0 = units digit). Pair sums s_i = a_i + a_{n-1-i}; note s is
symmetric, s_i = s_{n-1-i}. Carries c_0 = 0, c_{i+1} = floor((s_i + c_i)/10). F(x) has digits
(s_i + c_i) mod 10 for i < n, plus a leading 1 when c_n = 1 (an "overflow" step: the length grows
by one). "Level i" pairs digit i with digit n-1-i. The single carry chain runs inward along the
low half, through the middle, and outward along the high half.

## Facts checked by brute force for every x <= 10^7 (you may use them; re-derive if you rely on them)
- L1. If F(x) has no overflow, F(x) is a palindrome iff no carry occurs at all (every s_i <= 9).
- L2. If y = F(w) with no overflow, every level of y holds two equal digits or two digits that differ
  by 1 mod 10 (both are (s_i + carry) mod 10 with the same s_i). After an overflow step the pairing
  shifts by one position and L2 does not apply.
- For x <= 10^7: 831,875 values give a palindrome F(x) without overflow, only 1,456 with overflow.
  (program: /home/claude/ideas/common/check_lemmas.c)

## What the project has already established (do not redo)
- Every Lychrel proof we know of, in any base, uses a self-reproducing family: numbers like
  X u^n Y v^n Z that return to the same shape, longer, after K steps, with long blocks at mirrored
  positions. Known: base 2 (Sprague), powers of 2, base 6 (Hughes, 2026), base 9 (Kusayama 2026,
  plus an independent family of ours), bases 11, 17, 20, 26 (Seal 1996), several others.
- Base 10: computer searches exclude such families with single-digit blocks for periods K = 2..16,
  with no limit on the number of block pairs (repo /home/claude/lychrel-lean: search/back.c,
  search/centre.c, verification/base10-k2-16.md). Kusayama reports no "two-run" cycles for
  periods 2..23.
- 196's iterates look like random digit strings (no long blocks), so a proof for 196 needs a
  mechanism OTHER than self-reproduction, or a proof that the trajectory eventually falls into
  some structure.
- Regular (finite-automaton) invariants: a SAT-based learner found them for small base-2 cases but
  failed already in base 4 (repo: search/regular.py, search/learn.py, search/check_invariant.py).
- Why everyone believes 196 is Lychrel: by L1, a palindrome at step k+1 without overflow needs all
  ~n/2 pair sums of F^k(196) to be <= 9 (about 0.55^(n/2) for random digits, about 0.5^(n/2) given L2);
  overflow palindromes are rarer still; and n grows by ~0.415 digits per step. Turning "the iterates
  behave randomly" into a proof is the whole difficulty.

## Shared, validated data (read-only; copy what you need into your folder)
- /home/claude/ideas/common/ra.c (binary ./ra): reverse-and-add iterator.
  `./ra <seed> <K> <prefix> [k1 k2 ...]` writes <prefix>_len.txt (lines "k length overflow palindrome")
  and <prefix>_k<k>.txt (digits of F^k, most significant first). 10^5 steps of 196 take about 4 s.
- /home/claude/ideas/common/x196_len.txt: k = 0..100000 for 196. x196_k1000.txt, x196_k10000.txt,
  x196_k100000.txt: full digits of F^k(196).
- Check values: F^1.. of 196 = 887, 1675, 7436, 13783, 52514, 94039, 187088, 1067869, 10755470,
  18211171, 35322452, 60744805. Lengths: k=1000: 411 digits, k=10000: 4159, k=100000: 41490.
  Fraction of overflow steps for k <= 10^5: 0.41487.

## Rules for every agent
- The machine has 2 CPU cores and 8 GB of memory shared by five agents at once. Keep every
  computation single-threaded and under ~3 minutes; never use more than ~1.5 GB. Write hot loops in C.
- Work only in your own folder under /home/claude/ideas/. Treat /home/claude/lychrel-lean as
  read-only. No git, no pushes, no emails, no posting anywhere.
- Be rigorous and honest. Label every claim PROVED (give the proof or a sketch precise enough to
  check), CHECKED (say which computation, with the file path), CONJECTURE, or SPECULATION.
  A clear negative result ("this kind of argument cannot work, because ...") is valuable.
  Do not claim novelty for anything.
- Final report (your final message): at most ~900 words, in English, with these parts:
  1. Ideas examined.
  2. What you proved or tested (with file paths).
  3. Verdict for each idea: dead / alive / promising, and why.
  4. The single most promising next step.
