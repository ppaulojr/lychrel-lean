/* dsum.c -- digit-sum ratio rho_k = S(x_{k+1})/S(x_k) and digit density S/n along a trajectory, by length range.
 * A palindrome F(x) forces rho = 2 (no overflow; no carries) or rho = 4/11 (overflow; F(x) = 11*T, T 0/1-palindrome).
 *   dsum <seed | rand:<nd>:<s>> <K>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static uint64_t rs; static uint64_t xr(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
int main(int argc, char **argv) {
    long K = atol(argv[2]); char *seed;
    if (!strncmp(argv[1], "rand:", 5)) { int nd = atoi(argv[1] + 5); char *p = strchr(argv[1] + 5, ':'); rs = p ? strtoull(p + 1, 0, 10) * 2654435761ULL + 12345 : 1;
        for (int i = 0; i < 20; i++) xr(); seed = malloc(nd + 1); for (int i = 0; i < nd; i++) seed[i] = '0' + xr() % 10; if (seed[0] == '0') seed[0] = '1'; seed[nd] = 0; }
    else seed = argv[1];
    long n = strlen(seed), cap = n + K / 2 + 64; uint8_t *a = malloc(cap), *b = malloc(cap);
    for (long i = 0; i < n; i++) a[i] = seed[n - 1 - i] - '0';
    long S = 0; for (long i = 0; i < n; i++) S += a[i];
    double th[4] = {100, 1000, 10000, 30000}; double rmin[4], rmax[4], dmin[4], dmax[4], cmin[4];
    for (int t = 0; t < 4; t++) { rmin[t] = dmin[t] = cmin[t] = 1e9; rmax[t] = dmax[t] = -1e9; }
    for (long k = 0; k < K; k++) {
        int c = 0; long S2 = 0, C = 0;
        for (long i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; b[i] = t % 10; c = t / 10; S2 += b[i]; C += c; }
        long n2 = n; if (c) { b[n2++] = 1; S2++; }
        double rho = (double)S2 / S, dens = (double)S / n, cf = (double)C / n;
        for (int t = 0; t < 4; t++) if (n >= th[t]) {
            if (rho < rmin[t]) rmin[t] = rho; if (rho > rmax[t]) rmax[t] = rho;
            if (dens < dmin[t]) dmin[t] = dens; if (dens > dmax[t]) dmax[t] = dens; if (cf < cmin[t]) cmin[t] = cf; }
        uint8_t *tt = a; a = b; b = tt; n = n2; S = S2;
    }
    printf("%-12s", argv[1]);
    for (int t = 0; t < 4; t++) printf(" | n>=%-5.0f rho [%.4f,%.4f] S/n [%.3f,%.3f] minC/n %.3f", th[t], rmin[t], rmax[t], dmin[t], dmax[t], cmin[t]);
    printf("\n");
}
