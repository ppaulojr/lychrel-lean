# Looking for an argument for 196 (December 2026)

After the family searches excluded single-digit-block families in base 10 for periods 2 to 16,
we asked a different question: is there any argument, other than a growing family, that could
show 196 is a Lychrel number? Five AI agents (Claude) each took one angle, under a common brief
(`BRIEF.md`). Their key claims were re-checked independently before being accepted. A sixth
computation, the two-step window test, followed up the one lead that looked alive.

Labels: **PROVED** (argument given and checked), **CHECKED** (computation), **CONJECTURE**,
**SPECULATION**.

Scripts were run in a scratch layout (`ideas/<agent>/`); some contain absolute paths that need
adjusting. Large data files (iterate dumps, run directories) were left out; every result can be
regenerated from the code here.

## Summary

None of the angles gives a route to a proof for 196. Several routes are now closed with proofs,
and the obstacle is sharp: the trajectory of 196 behaves like a random one, and every argument
that uses a bounded amount of information is refuted or blocked.

### Closed

| Route | Status | Where |
|---|---|---|
| Congruences, any modulus | PROVED impossible for every seed: of any two consecutive long iterates, one is congruent to a palindrome of its own length | `D_invariants/` |
| Additive counting invariants | CHECKED: nothing new in 74 classes (only mod 3/9 and mod 11) | `D_invariants/` |
| Sets decided by the outer 3 levels | PROVED: none is an invariant, for any seed; along 196, views up to depth 27 are refuted | `D_invariants/`, `B_local/` |
| Local arguments, single view | PROVED obstruction; needed depth grows about like ln k (max 13 by k = 35,276) | `B_local/` |
| Local arguments, windows | CHECKED: a 14,635-digit number agrees with 196's trajectory on the 12 outer and 12 inner pair sums for 32 consecutive steps and then reaches a palindrome | `B_local/witness_196_k35276_T32_D12.txt` |
| Two-step windows | CHECKED: lower the needed depth in 1.85% of steps, never at the record steps | `window/` |
| Hidden structure in 196 | CHECKED: typical in about 1,200 statistics against matched random trajectories | `C_structure/` |
| "Almost all numbers are Lychrel" | Would imply a base-10 Lychrel number exists, itself open; averaging runs out after about 10-23n steps | `E_bigpicture/` |
| Universality in base 10 | Blocks die at constant speed; no persistent counters | `E_bigpicture/` |
| Literature | Every known Lychrel proof (all in other bases) uses growing families | `A_literature/` |

### Still open

- **Regular invariants (automata over levels).** Possible in principle. A SAT learner shows that
  any such invariant containing the first 12 iterates of 196 needs at least 9 states. Next:
  watch whether this bound grows with more iterates.
- **Base 2 universality.** All the gadgets of a counter machine appear in base 2 (timers,
  transfer with equality test, halting). Composing them would make the Lychrel property
  undecidable in base 2; failing that, structured base-2 numbers may be eventually periodic.
  Either is a theorem; neither touches 196.
- **Base-10 families with longer blocks.** Not yet searched.

### Useful facts found on the way

- **PROVED, carry identity.** Let y = F(x) and E the carry string of the addition read in
  reverse. Without overflow, y - rev(y) = 99E, so y is a palindrome only when there is no
  carry at all. With overflow, rev(y) = 10y - 99(10E + 1), so y is a palindrome exactly when
  y = 11(10E + 1), with every digit 0, 1 or 2. Checked on 220,000 cases.
- **PROVED, overflow palindromes.** F(x) is a palindrome with overflow iff every pair sum is
  0 or 11, pair sum 0 is 11, and the middle digit is 0 when the length is odd. There are
  8 * 9^(floor(n/2) - 1) such n-digit x (1,456 below 10^7). Kruppa's condition, re-proved.
- **PROVED.** F(x) determines the pair-sum vector of x; |F(D_n)| = 18 * 19^(floor(n/2) - 1) * 10^[n odd].
- **PROVED.** End automaton: with t = top + bottom digit, at most 4 steps without overflow and
  at most 3 with overflow in a row; length grows by 1/5 to 3/4 digit per step.
- **PROVED, digit sums.** 9 * (number of carries) = 2S(x) - S(F(x)); a palindromic image forces
  the ratio S(F(x))/S(x) to be 2 or 4/11. Along 196 it stays in [0.95, 1.04] once n >= 10^4.
- **CHECKED, palindrome risk.** After an overflow step, neighbouring levels are coupled and the
  chance that all levels are carry-free decays at about 0.64 per level, not 0.5; 77% of first
  palindromes reached from x < 10^6 come through this route. The calibrated heuristic gives
  about 10^-4000 expected palindromes for 196 after step 10^5.

## Folders

| Folder | Angle |
|---|---|
| `A_literature/` | Literature and prior art |
| `B_local/` | Exact palindrome conditions and the limits of local arguments |
| `C_structure/` | Hidden structure in the 196 trajectory |
| `D_invariants/` | Invariant hunting |
| `E_bigpicture/` | "Almost all" theorems and universality |
| `common/` | Shared iterator (`ra.c`) and lemma checks |
| `window/` | Two-step window test (exact automaton, brute-force validation, results) |

Each agent folder has a `REPORT.md`.
