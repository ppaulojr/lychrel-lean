"""Check the 4-step cycle A(n) -> B(n) -> C(n) -> D(n) -> A(n+1) of 22 in base 2."""
from trajectory import step, is_pal

def b(s): return int(s, 2)
def A(n): return b("10" + "1"*n + "1101" + "0"*n + "00")
def B(n): return b("11" + "0"*n + "1" + "000" + "1"*n + "01")
def C(n): return b("10" + "1"*n + "1101" + "0"*n + "000")
def D(n): return b("11" + "0"*(n+2) + "10" + "1"*(n+1) + "01")

x = 22
for _ in range(4):
    assert not is_pal(x, 2); x = step(x, 2)
assert x == A(0)
N = 2000
for n in range(N):
    for P, Q in ((A, B), (B, C), (C, D)):
        assert step(P(n), 2) == Q(n) and not is_pal(P(n), 2)
    assert step(D(n), 2) == A(n + 1) and not is_pal(D(n), 2)
print(f"ciclo verificado para n = 0..{N-1} (trajetoria ate {4*N+4} iteracoes)")
