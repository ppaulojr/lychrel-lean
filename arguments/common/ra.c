/* ra -- reverse-and-add iterator in base 10.
 *   ra <seed digits> <K> <outprefix> [k1 k2 ...]
 * Writes <outprefix>_len.txt: one line per step k = 0..K: "k length overflow palindrome"
 *   overflow = 1 if F^k has one more digit than F^(k-1); palindrome = 1 if F^k is a palindrome.
 * Writes <outprefix>_k<ki>.txt: the digits of F^ki (most significant first), for each ki given.
 * Stops early (and says so on stderr) if a palindrome is reached at k >= 1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: ra <seed> <K> <outprefix> [k ...]\n"); return 1; }
    const char *seed = argv[1]; long K = atol(argv[2]); const char *pre = argv[3];
    long cap = (long)strlen(seed) + K / 2 + 64;
    uint8_t *a = malloc(cap), *b = malloc(cap);
    long n = (long)strlen(seed);
    for (long i = 0; i < n; i++) a[i] = (uint8_t)(seed[n - 1 - i] - '0');   /* a[0] = units digit */
    char path[512]; snprintf(path, sizeof path, "%s_len.txt", pre);
    FILE *L = fopen(path, "w");
    for (long k = 0; k <= K; k++) {
        int pal = 1; for (long i = 0; i < n / 2 && pal; i++) if (a[i] != a[n - 1 - i]) pal = 0;
        static long prevn = -1;
        fprintf(L, "%ld %ld %d %d\n", k, n, prevn >= 0 && n > prevn, pal);
        prevn = n;
        for (int j = 4; j < argc; j++) if (atol(argv[j]) == k) {
            snprintf(path, sizeof path, "%s_k%ld.txt", pre, k);
            FILE *D = fopen(path, "w"); for (long i = n - 1; i >= 0; i--) fputc('0' + a[i], D); fputc('\n', D); fclose(D);
        }
        if (pal && k >= 1) { fprintf(stderr, "palindrome at step %ld (length %ld)\n", k, n); break; }
        if (k == K) break;
        int c = 0;
        for (long i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; b[i] = (uint8_t)(t % 10); c = t / 10; }
        if (c) b[n++] = 1;
        if (n + 2 > cap) { fprintf(stderr, "buffer\n"); return 1; }
        uint8_t *t = a; a = b; b = t;
    }
    fclose(L); return 0;
}
