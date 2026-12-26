# Agent A: literature and prior art (summary)

The agent's full report was delivered as a message and is summarized here; its working notes
with the sources it opened are in `notes_sources.txt`.

- Every known proof that a number is Lychrel (base 2 by Sprague; bases 11, 17, 20, 26 by Seal;
  powers of 2; base 9 and others by Kusayama; base 6 by Hughes) uses a growing family: blocks
  of repeated digits that lengthen by a fixed amount each period. No other proof technique was
  found.
- The palindrome condition with overflow (every pair sum 0 or 11) is credited to J. Kruppa on
  p196.org; we re-proved it (see `../B_local/REPORT.md`).
- Computational records for 196 go up to Dolbeau (2015), about 10^9 digits.
- No AI-assisted attack on 196 itself was found.
- Digit statistics of 196's iterates (fewer zeros than uniform, pair sums of 9 about 0.111)
  are explained by the lemma that mirrored digits differ by at most 1.
- Precedent: in base 2 some trajectories wander chaotically before entering a family.
- Suggested reading not reachable from the agent's tools: Kusayama's Zenodo record and
  MathOverflow question 117277.

Scripts: `scripts/` (overflow palindrome checks and digit statistics of the shared iterates).
