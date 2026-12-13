"""Reverse-and-add trajectories in an arbitrary base.

Usage:
    python3 trajectory.py <seed> <base> <steps>

Prints each iterate in the given base (msb first) and flags palindromes.
"""
import sys


def to_digits(x: int, b: int) -> list[int]:
    """Digits of x in base b, most significant first."""
    if x == 0:
        return [0]
    out = []
    while x:
        x, r = divmod(x, b)
        out.append(r)
    return out[::-1]


def from_digits(ds: list[int], b: int) -> int:
    v = 0
    for d in ds:
        v = v * b + d
    return v


def rev(x: int, b: int) -> int:
    return from_digits(to_digits(x, b)[::-1], b)


def step(x: int, b: int) -> int:
    return x + rev(x, b)


def is_pal(x: int, b: int) -> bool:
    ds = to_digits(x, b)
    return ds == ds[::-1]


def trajectory(seed: int, b: int, steps: int):
    x = seed
    for i in range(steps + 1):
        yield i, x
        x = step(x, b)


if __name__ == "__main__":
    seed, b, steps = (int(a) for a in sys.argv[1:4])
    sym = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    for i, x in trajectory(seed, b, steps):
        s = "".join(sym[d] for d in to_digits(x, b))
        print(f"{i:4d} {'PAL ' if is_pal(x, b) else '    '}{s}")
