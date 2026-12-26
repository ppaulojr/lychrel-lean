"""Watch the run-length structure of a reverse-and-add trajectory.
usage: python3 -B watch.py base digits(msb first, letters for >9) steps every [minrun]
Prints, every `every` steps, the state with runs of length >= minrun compressed as [d^len]."""
import sys
from family import step, SYM

def desc(d, minrun):
    out, i = [], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i]:
            j += 1
        out.append(SYM[d[i]] * (j - i) if j - i < minrun else f"[{SYM[d[i]]}^{j - i}]")
        i = j
    return "".join(out)

if __name__ == "__main__":
    b = int(sys.argv[1]); d = [SYM.index(c) for c in sys.argv[2]]
    steps, every = int(sys.argv[3]), int(sys.argv[4]); minrun = int(sys.argv[5]) if len(sys.argv) > 5 else 5
    print(f"   0 len {len(d)}: {desc(d, minrun)}")
    for k in range(1, steps + 1):
        if d == d[::-1]:
            print(f"palindrome at step {k - 1}"); break
        d = step(d, b)
        if k % every == 0:
            print(f"{k:4d} len {len(d)}: {desc(d, minrun)}")
