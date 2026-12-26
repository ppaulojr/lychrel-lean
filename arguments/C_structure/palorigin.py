"""Where do palindromes actually appear?  For every x < 10^6 whose trajectory reaches its first palindrome
P = F^k(x) at some k >= 2 with P of at least 8 digits, record whether the step F^{k-2} -> F^{k-1} was an
overflow step (i.e. the carry-free number F^{k-1} came from an overflow) and whether F^{k-1} -> P overflowed."""
from collections import Counter
cnt = Counter(); seen = set()
for x in range(1, 10 ** 6):
    traj = [x]; y = x
    for k in range(1, 300):
        y = y + int(str(y)[::-1]); traj.append(y)
        s = str(y)
        if s == s[::-1]: break
    else: continue
    if k < 2 or len(s) < 8 or y in seen: continue
    seen.add(y)                                    # count each distinct palindrome once
    prev, prev2 = traj[-2], traj[-3]
    from_ov = len(str(prev)) > len(str(prev2)); pal_ov = len(s) > len(str(prev))
    cnt[(from_ov, pal_ov)] += 1
tot = sum(cnt.values())
print(f"distinct first palindromes with >= 8 digits reached at step >= 2 from x < 10^6: {tot}")
for key, v in sorted(cnt.items()):
    print(f"  F^(k-1) produced by an overflow step: {key[0]!s:5s}; palindrome step overflowed: {key[1]!s:5s}: {v} ({v / tot:.3f})")
print("for comparison, fraction of overflow steps along long trajectories: 0.414")
