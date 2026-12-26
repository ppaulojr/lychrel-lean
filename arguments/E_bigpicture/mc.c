/* mc.c -- Monte Carlo: palindrome hazard of reverse-and-add trajectories of random n-digit numbers.
 *   ./mc n N K seed
 * For N uniform random n-digit x: iterate F up to K steps, stop at the first palindrome F^k(x), k >= 1.
 * Accumulates, by the length m of the current iterate y = F^(k-1)(x) (k >= 1) and by the type of y
 *   type 0: y = x (k = 1);  type 1: y = F(w) without overflow;  type 2: y = F(w) with overflow,
 * trials[type][m] (alive y of length m) and hits[type][m] (F(y) palindrome), split also by whether
 * F(y) overflows (hits_ovf).  Prints "type m trials hits hits_ovf" and a summary line
 * "n N K frac_pal_by_K" plus the histogram of first-palindrome steps (k: count). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static uint64_t S;
static inline uint64_t rnd(void) { S ^= S >> 12; S ^= S << 25; S ^= S >> 27; return S * 2685821657736338717ULL; }
#define MMAX 4096
static long long trials[3][MMAX], hits[3][MMAX], hitso[3][MMAX];
int main(int argc, char **argv) {
    int n = atoi(argv[1]); long N = atol(argv[2]); int K = atoi(argv[3]); S = strtoull(argv[4], 0, 10) * 0x9E3779B97F4A7C15ULL + 1;
    int cap = n + K + 8; uint8_t *a = malloc(cap), *b = malloc(cap);
    long long *firstk = calloc(K + 2, sizeof(long long));
    long npal = 0;
    for (long t = 0; t < N; t++) {
        int m = n;
        a[m - 1] = 1 + rnd() % 9; for (int i = 0; i < m - 1; i++) a[i] = rnd() % 10;
        int type = 0, hit = 0;
        for (int k = 1; k <= K; k++) {
            int c = 0;
            for (int i = 0; i < m; i++) { int s = a[i] + a[m - 1 - i] + c; b[i] = s % 10; c = s / 10; }
            int m2 = m; if (c) b[m2++] = 1;
            int pal = 1; for (int i = 0; i < m2 / 2; i++) if (b[i] != b[m2 - 1 - i]) { pal = 0; break; }
            if (m < MMAX) { trials[type][m]++; if (pal) { hits[type][m]++; if (c) hitso[type][m]++; } }
            uint8_t *tmp = a; a = b; b = tmp;
            type = c ? 2 : 1; m = m2;
            if (pal) { hit = k; break; }
        }
        if (hit) { npal++; firstk[hit]++; } else firstk[K + 1]++;
    }
    printf("# n=%d N=%ld K=%d frac_pal_by_K=%.6f\n", n, N, K, (double)npal / N);
    for (int ty = 0; ty < 3; ty++) for (int m = 1; m < MMAX; m++) if (trials[ty][m])
        printf("H %d %d %lld %lld %lld\n", ty, m, trials[ty][m], hits[ty][m], hitso[ty][m]);
    for (int k = 1; k <= K + 1; k++) if (firstk[k]) printf("K %d %lld\n", k, firstk[k]);
    return 0;
}
