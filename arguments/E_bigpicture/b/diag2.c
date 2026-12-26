/* diag2.c -- base 2: fate of x = 10 1^a 01 0^(a+off) for a range of a.
 *   ./diag2 off amin amax T
 * For each a: iterate up to T steps; report the first palindrome step, or else the final length and the number
 * of runs of the final iterate and of runs of length >= 8 ("long runs"), to tell structured from irregular states.
 * Also reports the first step at which the state is 10 1^p 01 0^q with |p - q| <= 1 (Sprague's family). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int main(int argc, char **argv) {
    int off = atoi(argv[1]), amin = atoi(argv[2]), amax = atoi(argv[3]); long T = atol(argv[4]);
    long cap = 2 * amax + off + T + 64;
    uint8_t *x = malloc(cap), *y = malloc(cap);
    for (int a = amin; a <= amax; a++) {
        int b = a + off; long n = 0;
        /* msb first: 1 0 1^a 0 1 0^b ; store lsb first in x[0..n-1] */
        uint8_t tmp[4096]; long t = 0;
        tmp[t++] = 1; tmp[t++] = 0; for (int i = 0; i < a; i++) tmp[t++] = 1; tmp[t++] = 0; tmp[t++] = 1; for (int i = 0; i < b; i++) tmp[t++] = 0;
        n = t; for (long i = 0; i < n; i++) x[i] = tmp[n - 1 - i];
        long palk = -1, famk = -1;
        for (long k = 1; k <= T; k++) {
            int c = 0;
            for (long i = 0; i < n; i++) { int s = x[i] + x[n - 1 - i] + c; y[i] = s & 1; c = s >> 1; }
            long m = n; if (c) y[m++] = 1;
            uint8_t *sw = x; x = y; y = sw; n = m;
            int pal = 1; for (long i = 0; i < n / 2; i++) if (x[i] != x[n - 1 - i]) { pal = 0; break; }
            if (pal) { palk = k; break; }
            if (famk < 0) {   /* check 10 1^p 01 0^q, msb first: x[n-1]=1, x[n-2]=0, then 1s, 0, 1, then 0s */
                long i = n - 3, p = 0; if (x[n - 1] == 1 && x[n - 2] == 0) {
                    while (i >= 0 && x[i] == 1) { p++; i--; }
                    if (i >= 1 && x[i] == 0 && x[i - 1] == 1) { long q = 0; long j = i - 2; while (j >= 0 && x[j] == 0) { q++; j--; }
                        if (j < 0 && p >= 1 && q >= 1 && labs(p - q) <= 1) famk = k; }
                }
            }
        }
        long runs = 1, longruns = 0, cur = 1;
        for (long i = 1; i < n; i++) { if (x[i] == x[i - 1]) cur++; else { if (cur >= 8) longruns++; runs++; cur = 1; } }
        if (cur >= 8) longruns++;
        if (palk >= 0) printf("a=%d b=%d palindrome at step %ld%s\n", a, b, palk, famk >= 0 ? " (after family?)" : "");
        else printf("a=%d b=%d no palindrome in %ld steps; family at %ld; final length %ld, runs %ld, long runs %ld\n",
                    a, b, T, famk, n, runs, longruns);
    }
    return 0;
}
