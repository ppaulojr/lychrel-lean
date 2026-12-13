"""
Folded representation and the reverse-and-add transducer (phase 2), and regular-invariant
checks used by the learner (phase 3).

Folded word of a number with digits d (msb first), length L, h = L // 2:
    letters  (B_p, T_p)  for p = 0..h-1   with B_p = d[L-1-p] (from the bottom), T_p = d[p]
    plus     ('M', m)    if L is odd      (the middle digit)
read from the outside in. Letters are encoded as ints:  pair (B,T) -> B*b + T,  middle m -> b*b + m.

Transducer state (cb, need, o, dprev):
    cb    carry entering the bottom digit of the current level (from outside)
    need  carry that the top digit of the current level must send outwards
    o     overflow bit of this step (guessed at the start, = carry out of the top digit of level 0)
    dprev top-result digit of the previous level (slides one level in when o = 1; 1 before level 0)
On a pair (B,T): sigma = B+T; bottom digit (sigma+cb) % b, carry (sigma+cb)//b goes inwards;
    guess ci (carry from the next level into this top digit); need == (sigma+ci)//b;
    top result d = (sigma+ci) % b; output top digit = dprev if o else d.
End of word (even L): the bottom carry crosses the centre into the top: need == cb;
    if o, the length becomes odd and the slid digit dprev becomes the new middle.
Middle letter m (odd L): (2m + cb) % b, carry must equal need; if o the middle becomes a pair
    (new middle digit at the bottom, slid digit dprev on top).
"""
import random
from functools import lru_cache


def fold(d, b):
    L = len(d); h = L // 2
    w = [d[L - 1 - p] * b + d[p] for p in range(h)]
    if L % 2:
        w.append(b * b + d[h])
    return w


def unfold(w, b):
    pairs = [x for x in w if x < b * b]
    mid = [x - b * b for x in w if x >= b * b]
    top = [x % b for x in pairs]
    bot = [x // b for x in pairs]
    return top + mid + bot[::-1]


def step_digits(d, b):
    n = len(d); out = []; c = 0
    for i in range(n - 1, -1, -1):
        t = d[i] + d[n - 1 - i] + c
        out.append(t % b); c = t // b
    if c:
        out.append(1)
    return out[::-1]


class Transducer:
    """Reverse-and-add in base b as a finite transducer on folded words."""

    def __init__(self, b):
        self.b = b
        # states: (cb, need, o, dprev) with dprev in 0..b-1
        self.states = [(cb, nd, o, dp) for cb in (0, 1) for nd in (0, 1) for o in (0, 1) for dp in range(b)]
        self.index = {s: i for i, s in enumerate(self.states)}
        self.initial = [self.index[(0, o, o, 1)] for o in (0, 1)]

    @lru_cache(maxsize=None)
    def pair(self, si, letter):
        """Transitions on a pair letter: list of (next_state, output_letter)."""
        b = self.b
        cb, need, o, dprev = self.states[si]
        B, T = divmod(letter, b)
        sig = B + T
        tb = sig + cb
        Bn, cbn = tb % b, tb // b
        out = []
        for ci in (0, 1):
            tt = sig + ci
            if tt // b != need:
                continue
            d = tt % b
            Tn = dprev if o else d
            out.append((self.index[(cbn, ci, o, d)], Bn * b + Tn))
        return out

    @lru_cache(maxsize=None)
    def end(self, si):
        """End of an even-length word: list of output tails (each a tuple of letters)."""
        b = self.b
        cb, need, o, dprev = self.states[si]
        if need != cb:
            return []
        return [(b * b + dprev,)] if o else [()]

    @lru_cache(maxsize=None)
    def middle(self, si, m):
        """Middle letter (odd length, last letter): list of output tails."""
        b = self.b
        cb, need, o, dprev = self.states[si]
        tb = 2 * m + cb
        nm, carry = tb % b, tb // b
        if carry != need:
            return []
        return [(nm * b + dprev,)] if o else [(b * b + nm,)]

    def run(self, w):
        """All outputs of the transducer on folded word w (should be exactly one)."""
        b = self.b
        results = []
        def go(i, si, acc):
            if i == len(w):
                for tail in self.end(si):
                    results.append(acc + list(tail))
                return
            x = w[i]
            if x >= b * b:
                assert i == len(w) - 1
                for tail in self.middle(si, x - b * b):
                    results.append(acc + list(tail))
                return
            for sj, y in self.pair(si, x):
                go(i + 1, sj, acc + [y])
        for s0 in self.initial:
            go(0, s0, [])
        return results


def validate(trials=20000, seed=1):
    rng = random.Random(seed)
    bad = 0
    for t in range(trials):
        b = rng.choice([2, 3, 4, 7, 10, 11, 16, 26, 36])
        L = rng.choice([1, 2, 3, 4, 5, 6, 7, 8, 13, 20, 41])
        d = [rng.randrange(1, b)] + [rng.randrange(b) for _ in range(L - 1)]
        # bias towards carries: sometimes use many high digits
        if t % 3 == 0:
            d = [rng.randrange(1, b)] + [rng.choice([b - 1, b - 1, rng.randrange(b)]) for _ in range(L - 1)]
        T = Transducer(b)
        outs = T.run(fold(d, b))
        want = fold(step_digits(d, b), b)
        if len(outs) != 1 or outs[0] != want:
            bad += 1
            if bad <= 5:
                print("MISMATCH", b, d, outs, want)
        assert unfold(fold(d, b), b) == d
    return bad


if __name__ == "__main__":
    bad = validate()
    print("mismatches:", bad)
