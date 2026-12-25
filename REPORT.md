# Base-9 Lychrel numbers: a machine-checked confirmation and an independent family

Pedro Paulo de Magalhães Oliveira Junior · 13 December 2026

Code and Lean proofs: https://github.com/ppaulojr/lychrel-lean · archived at https://doi.org/10.5281/zenodo.25169722

## Summary

- **A machine-checked proof of Kusayama's theorem.** Yuki Kusayama showed that N(m) = P 8^m 10581 0^m S is a Lychrel number in base 9 for every m ≥ 2. His proof is computer-assisted, and expert confirmation is listed as pending. We prove the same statement, in his own parametrization, in Lean 4. The Lean kernel checks it using only the three standard axioms.
- **A second, independent base-9 family.** Our own search found a different family, X 8^{2n} Y 0^{2n} Z, with the same period (10 steps) but much longer fixed parts. Its smallest proved member has 812 base-9 digits. It is also proved in Lean.
- **What is not new.** Base-9 Lychrel numbers were first published by Kusayama on 11 October 2026. The mechanism, families that reproduce themselves with growing blocks, goes back to David Seal (1996).
- **Base 10 is still open.** Our exhaustive searches find no family of this kind in base 10 with period up to 16. Kusayama's searches exclude a narrower class up to period 23.

## Background

Reverse-and-add repeats x → x + reverse(x), with digits in base b. A number is a **Lychrel number** in base b if no iterate, including the number itself, is a palindrome; equivalently, F(x) = 2x never holds along the trajectory.

No base-10 Lychrel number is known. 196 is the smallest candidate, and its trajectory has been followed to numbers with a billion digits without a palindrome ([Wikipedia](https://en.wikipedia.org/wiki/Lychrel_number)).

Every proof known in other bases uses the same mechanism: a family of numbers that returns to its own shape after a fixed number of steps, with long blocks at mirrored positions that grow each lap.

- **Base 2:** 10110 (= 22), attributed to Ronald Sprague.
- **Powers of 2:** a regular family covering all of them.
- **Bases 11, 17, 20 and 26:** families posted by David Seal in 1996 ([MathPages](https://mathpages.com/home/dseal.htm)).
- **Base 9:** a family found by Yuki Kusayama, first published on 11 October 2026 ([Zenodo](https://zenodo.org/records/24581754)).
- **Bases 50, 77, 98, 146, 235, 306, 390 and 467:** added by Kusayama in November 2026; per that record, bases 50, 98 and 146 were proved earlier by mizopl.
- **Base 6:** two families by T. B. Hughes, November 2026, with the construction formalized in Lean ([MathWorld](https://mathworld.wolfram.com/LychrelNumber.html)).

## Kusayama's family, machine-checked

Kusayama's family, with digits written most significant first in base 9:

```
N(m) = P 8^m 10581 0^m S        (m ≥ 2)
P = 1012563461128208006630705832188788502108582878207
S = 782087205811204808870238508037588811821254465208
```

Ten reverse-and-add steps take N(m) to N(m + 2). The theorem we check is his statement, in his parametrization:

```lean
theorem kusayama (m : Nat) (hm : 2 ≤ m) :
    IsLychrel 9 (ofDigits 9 (Nd m))
```

Here `Nd m` is the digit list of N(m), least significant digit first. `IsLychrel 9 n` says that no iterate of n, including n itself, is a palindrome in base 9. Both are defined in about 40 lines of plain Lean (see *Verification*).

The proof has three parts. Because each lap adds two digits to each block, one lap preserves the parity of m, so the family splits into two:

| Lean file | Covers | Fresh kernel replay |
| --- | --- | --- |
| `KusayamaEven.lean` | m = 4, 6, 8, … | 82 s |
| `KusayamaOdd.lean` | m = 3, 5, 7, … | 84 s |
| `Kusayama.lean` | m = 2, plus the link to N(m) | 95 s |

The two parity files come from the same generator that produced our own families. Its input is a five-piece description of the family. The case m = 2 is handled by computing the first ten iterates explicitly: none is a palindrome, and the tenth is N(4), which the even file covers.

The smallest member, N(2), has 106 base-9 digits. It also has its own numeric theorem, `lychrel_N2`. In decimal it is:

```
15934552693951230432673150658604939453454726580180659172717647944825012746040357138556479060985866320
```

As an independent check outside Lean, a direct reverse-and-add computation confirms N(m) → N(m + 2) in ten steps, with no palindromes, for m = 2 to 40.

## An independent base-9 family

Our own search found a second base-9 family before we knew of Kusayama's work:

```
member(n) = X 8^{2n} Y 0^{2n} Z        (n ≥ 1)
|X| = |Z| = 396,   Y = 8670088242881067
```

- Ten steps take member(n) to member(n + 1), so each block grows by two digits per lap, as in Kusayama's family.
- A member has 808 + 4n base-9 digits. The smallest proved member (n = 1) has 812 base-9 digits, or 774 decimal digits.
- X begins 100383180824 and ends 416453652421. Z begins 021434634472 and ends 133008227310. The full strings are in `Base9.lean`.
- It is a different family from Kusayama's. Its fixed outer parts are 396 digits long, against 49 and 48 in his, and its middle word is different.

One 10-step lap of the independent family. In each phase the long blocks hold the digits shown
(upper block | lower block); four of the ten steps add a digit to the number.

```
phase    0     1     2     3     4     5     6     7     8     9     -> phase 0, n -> n+1
blocks  8|0   0|8   0|8   0|8   0|8   8|0   0|8   0|8   0|8   0|8
digit gained on the steps 3->4, 4->5, 8->9 and 9->0
```

In every phase the two long blocks sit at mirrored positions, and their digits add to 8, the largest digit in base 9. A carry that enters a block therefore leaves it unchanged. Four of the ten steps add a digit to the number (+1 in the drawing), and those four digits are what the two blocks gain each lap.

## How the proofs work

All the family proofs share one template, written by a generator, and it runs in four layers:

1. **Phases.** For each of the K phases of a lap (K = 10 here), the file defines the digit list `Pj t` of the j-th iterate of the member with parameter t. It is a few fixed digit strings joined by `replicate t d` blocks.
2. **One step per phase.** A lemma `stepj` says that reverse-and-add takes `Pj t` to `P(j+1) t`, for every t at once. Reversing the list is pure list algebra. The addition becomes an identity between polynomials in 9^t and the repunit (9^t − 1)/8, which Lean's `grind` closes. The last step closes the lap: `P9 t` goes to `P0 (t + 1)`.
3. **No phase is a palindrome.** For each phase, the first digit of the list differs from the first digit of its reverse, for every t. This is checked symbolically, not on examples.
4. **Induction over laps.** Any number of steps k is written as j + 10m with j < 10. After m laps the number is `P0 (t + m)`, and j more steps land on `Pj (t + m)`, which is not a palindrome.

The theorem that ties this to the definitions is `isPal_ofDigits`. For a well-formed digit list (all digits below the base, top digit not zero), the number it represents is a palindrome exactly when the list equals its reverse. So no step of the proof depends on how Lean computes digits of large numbers; the only concrete computations are with the fixed parts.

The generator is an ordinary script, and nothing it produces is trusted: a wrong family description or a bug would make a lemma fail to check, not make a false theorem pass.

## Verification and how to reproduce

Everything was checked with Lean 4.36.0 and its core library only, with no Mathlib. A reader who wants to trust the result has to read about 40 lines: the definitions of `digits`, `ofDigits`, `rev`, `step`, `IsPal`, `iter` and `IsLychrel` in `BaseB.lean`. Everything else is checked by the kernel.

```
cd lean
lake build
lake env lean AuditFamilies.lean
lake env leanchecker --fresh Lychrel.Families.Kusayama
lake env leanchecker --fresh Lychrel.Families.KusayamaEven
lake env leanchecker --fresh Lychrel.Families.KusayamaOdd
lake env leanchecker --fresh Lychrel.Families.Base9
```

- **Axioms.** All 26 main theorems in the project depend only on `propext`, `Classical.choice` and `Quot.sound`, the standard axioms of Lean. None uses `sorry`.
- **Kernel replay.** `leanchecker --fresh` re-runs the kernel from scratch on one module. All four base-9 modules passed on a second Linux machine, separate from the cloud workspace where our family was first built and checked.
- **Outside Lean.** A plain reverse-and-add computation confirms both base-9 laps for many parameter values.

The short check below needs only Python. It confirms Kusayama's lap N(m) → N(m + 2) and that no iterate on the way is a palindrome:

```python
P = "1012563461128208006630705832188788502108582878207"
C = "10581"
S = "782087205811204808870238508037588811821254465208"
N = lambda m: int(P + "8" * m + C + "0" * m + S, 9)

def to9(v):
    s = ""
    while v:
        v, r = divmod(v, 9)
        s = str(r) + s
    return s

for m in range(2, 41):
    x = N(m)
    for _ in range(10):
        s = to9(x)
        assert s != s[::-1]
        x += int(s[::-1], 9)
    assert x == N(m + 2)
print("ok")
```

File fingerprints (SHA-256):

| File | SHA-256 |
| --- | --- |
| `BaseB.lean` | `824f0ea58207e43882a96fc6b16e677506ab3c6a7ee9a78e80df9f8e10bbe066` |
| `Kusayama.lean` | `d593dff1021f2fb52e3776addfaed387867bf8c313b2942610e5b530d6a236a3` |
| `KusayamaEven.lean` | `5849db7b4b236280bce2184c594576d46674fb8c14c11d59ddf97d26385f2fb0` |
| `KusayamaOdd.lean` | `907a4050baaa7bb42e1f6a05c9eb105d551846025d290533cb2fe26943436abf` |
| `Base9.lean` | `66afa8e49451580e9ba103076df84d4961e79a90c59aaee508a73c8fff9cc59a` |

## Search method and negative results

The families come from a search that builds a candidate from the outside in, one pair of mirrored digits at a time. At each level it guesses the carries that come up from the inner digits and prunes as soon as a guess fails. A candidate is accepted when, after K steps, every level returns to its own pattern shifted by the block growth. The search allows up to four pairs of blocks, any block digit that passes a carry unchanged, and growth of up to four digits per block per lap.

When the search finishes without cutting any branch, its result is exhaustive: no family of that kind exists, of any size. That is what the "none" entries below mean.

- **Base 10:** none for periods K = 2 to 16, with no limit on the number of block pairs or on how the growth is split among them. This comes from a backward search (`search/back.c`) that starts from every interface where a block can fit and works outwards, run over every overflow pattern (which steps carry out of the top digit). It settles every pattern but one, at K = 11, which the outside-in search finishes. K = 16 took about 24 hours of CPU time. Details in `verification/base10-k2-16.md`.
- **Bases 3, 5, 7, 13, 15, 19, 21, 22, 23 and 25:** none, in a smaller class (at most two block pairs, growth at most two, K ≤ 12).
- **Base 9:** at K = 10 the search finds both Kusayama's family and ours.
- **Bases 11, 17, 20, 26 and the powers of 2:** families found and proved in Lean. In bases 11 and 26 the search found Seal's families exactly.
- **Open (search capped):** bases 6, 12, 14, 18, 24, 27 to 31 and 33 to 36, at some periods up to 12. Base 6 has since been settled by Hughes, with a family of period 12.

Two controls support the exhaustiveness claims. A brute-force enumeration in base 4 found the same 13 small families as the search. In base 3 it found none among 6.6 million candidates, and in base 10 none among 1.09 billion.

In base 10 the search always fails at the outermost pair of digits. The top digits grow in a Fibonacci-like way and cannot settle into a cycle. We have not turned this observation into a proof.

Kusayama reports a complementary result: base 10 has no two-run cycles (his class) for periods 2 to 23. His class is narrower than ours and his periods go further.

## Priority, credits and requests

**Priority.** The first base-9 Lychrel family is Yuki Kusayama's, published on Zenodo on 11 October 2026. Our base-9 family was found independently, but later in publication order. We claim only two things as ours: the Lean proof of Kusayama's statement, and a second base-9 family with its own Lean proof.

**Credits.**

- Ronald Sprague: the base-2 example 10110.
- David Seal: the families in bases 11, 17, 20 and 26, and the mechanism used throughout.
- Yuki Kusayama: the first base-9 family, and further bases.
- mizopl: bases 50, 98 and 146.
- T. B. Hughes: base 6, with a Lean formalization.
- The search code, the proof generator and this write-up were produced with an AI assistant (Claude), under the author's direction.

**Requests to readers.**

- An independent replay of the Lean files on another machine and Lean installation.
- Any earlier base-9 result we missed. Our first literature check was too narrow, and the corrected priority above came from a second, wider search.
- To Kusayama: we would be glad to share both Lean proofs, and to compare notes on base 10.

**Sources.** Kusayama: [Zenodo record](https://zenodo.org/records/24581754) and [code](https://github.com/dew-web/lychrel-self-similar). Seal: [MathPages](https://mathpages.com/home/dseal.htm). Hughes and other bases: [MathWorld, "Lychrel Number"](https://mathworld.wolfram.com/LychrelNumber.html). Background: [Wikipedia](https://en.wikipedia.org/wiki/Lychrel_number) and [OEIS A060382](https://oeis.org/A060382).
