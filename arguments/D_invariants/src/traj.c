/* traj.c -- iterate F(x) = x + rev(x) from a seed, base 10, and record per-step data.
 *   traj <seed> <K> <mods_all> <kwin_lo> <kwin_hi> <mods_win> <outprefix>
 * Writes
 *   <outprefix>_stats.txt : per k: k n ovf pal units top outdepth indepth ncarryfree
 *        outdepth = number of outer levels (from outside) that are palindromic (a_i == a_{n-1-i}) before the first non-palindromic one
 *        indepth  = same, counted from the innermost level outward
 *        ncarryfree = number of levels i < h with s_i = a_i + a_{n-1-i} <= 9
 *   <outprefix>_all.bin   : per k, for each modulus Q in mods_all: (x_k mod Q, rev(x_k) mod Q) as uint64
 *                           x_k mod Q via the recursion x_{k+1} = x_k + rev(x_k); rev(x_k) mod Q by Horner (18-digit blocks)
 *   <outprefix>_win.bin   : for k in [kwin_lo, kwin_hi], for each Q in mods_win: (x_k mod Q, rev(x_k) mod Q), both by Horner
 * Also checks the identity  x_{k+1} - rev(x_{k+1}) = 99*E_k  (no overflow)  /  rev(x_{k+1}) = 10 x_{k+1} - 99(10 E_k + 1) (overflow),
 * where E_k = sum_i c_{n-1-i} 10^i is the carry string of step k read in reverse, modulo the first all-k modulus. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned __int128 u128;
typedef uint64_t u64;

static int readmods(const char *fn, u64 *Q) {
    FILE *f = fopen(fn, "r"); int n = 0; unsigned long long v;
    if (!f) { fprintf(stderr, "cannot open %s\n", fn); exit(1); }
    while (fscanf(f, "%llu", &v) == 1) Q[n++] = v;
    fclose(f); return n;
}
/* Horner over digits d[from], d[from+step], ... (count digits), most significant first */
static u64 horner(const uint8_t *d, long count, long from, long step, u64 Q) {
    u128 r = 0; long i = 0;
    const u64 P18 = 1000000000000000000ULL;
    while (i + 18 <= count) {
        u64 blk = 0;
        for (int j = 0; j < 18; j++, i++) blk = blk * 10 + d[from + step * i];
        r = (r * P18 + blk) % Q;
    }
    u64 blk = 0, p = 1;
    for (; i < count; i++) { blk = blk * 10 + d[from + step * i]; p *= 10; }
    r = (r * p + blk) % Q;
    return (u64)r;
}
int main(int argc, char **argv) {
    if (argc < 8) { fprintf(stderr, "usage\n"); return 1; }
    const char *seed = argv[1]; long K = atol(argv[2]);
    u64 QA[64], QW[256]; int nA = readmods(argv[3], QA);
    long wlo = atol(argv[4]), whi = atol(argv[5]); int nW = readmods(argv[6], QW);
    const char *pre = argv[7];
    long cap = (long)strlen(seed) + K / 2 + 64;
    uint8_t *a = malloc(cap), *b = malloc(cap), *c = malloc(cap + 1);
    long n = (long)strlen(seed);
    for (long i = 0; i < n; i++) a[i] = (uint8_t)(seed[n - 1 - i] - '0');
    char path[512];
    snprintf(path, sizeof path, "%s_stats.txt", pre); FILE *S = fopen(path, "w");
    snprintf(path, sizeof path, "%s_all.bin", pre); FILE *BA = fopen(path, "wb");
    snprintf(path, sizeof path, "%s_win.bin", pre); FILE *BW = fopen(path, "wb");
    u64 xr[64];
    for (int j = 0; j < nA; j++) xr[j] = horner(a, n, n - 1, -1, QA[j]); /* x_0 mod Q, msd first */
    long prevn = -1; long bad_id = 0, checked_id = 0;
    u64 Eprev = 0; int ovfprev = 0; int haveE = 0;
    for (long k = 0; k <= K; k++) {
        long h = n / 2;
        int pal = 1; for (long i = 0; i < h; i++) if (a[i] != a[n - 1 - i]) { pal = 0; break; }
        long od = 0; while (od < h && a[od] == a[n - 1 - od]) od++;
        long id = 0; while (id < h && a[h - 1 - id] == a[n - h + id]) id++;
        long ncf = 0; for (long i = 0; i < h; i++) if (a[i] + a[n - 1 - i] <= 9) ncf++;
        int ovf = (prevn >= 0 && n > prevn);
        fprintf(S, "%ld %ld %d %d %d %d %ld %ld %ld\n", k, n, ovf, pal, a[0], a[n - 1], od, id, ncf);
        prevn = n;
        /* rev(x) mod Q: rev(x) has digits a_0 (most significant) ... a_{n-1}; Horner over a[0..n-1] */
        for (int j = 0; j < nA; j++) {
            u64 rr = horner(a, n, 0, 1, QA[j]);
            u64 rec[2] = { xr[j], rr };
            fwrite(rec, sizeof(u64), 2, BA);
            if (j == 0 && haveE) {
                /* identity check against E from the previous step, modulo QA[0] */
                u64 Q = QA[0];
                if (!ovfprev) { u64 lhs = (xr[0] + Q - rr) % Q; u64 rhs = (u64)(((u128)99 * Eprev) % Q); checked_id++; if (lhs != rhs) bad_id++; }
                else { u64 lhs = rr; u64 rhs = (u64)(((u128)10 * xr[0] + (u128)Q * 1000 - ((u128)99 * (((u128)10 * Eprev + 1) % Q)) % Q) % Q); checked_id++; if (lhs != rhs) bad_id++; }
            }
            xr[j] = (u64)(((u128)xr[j] + rr) % QA[j]); /* x_{k+1} = x_k + rev(x_k) */
        }
        if (k >= wlo && k <= whi) {
            static u64 xw[256]; static int initw = 0;
            if (!initw) { for (int j = 0; j < nW; j++) xw[j] = horner(a, n, n - 1, -1, QW[j]); initw = 1; }
            for (int j = 0; j < nW; j++) {
                u64 rr = horner(a, n, 0, 1, QW[j]);
                u64 rec[2] = { xw[j], rr };
                fwrite(rec, sizeof(u64), 2, BW);
                xw[j] = (u64)(((u128)xw[j] + rr) % QW[j]);
            }
        }
        if (pal && k >= 1) { fprintf(stderr, "palindrome at step %ld\n", k); break; }
        if (k == K) break;
        int cc = 0;
        for (long i = 0; i < n; i++) { c[i] = cc; int t = a[i] + a[n - 1 - i] + cc; b[i] = (uint8_t)(t % 10); cc = t / 10; }
        c[n] = cc;
        /* E_k = sum_i c_{n-1-i} 10^i : Horner over c_0 .. c_{n-1} */
        Eprev = horner(c, n, 0, 1, QA[0]); ovfprev = cc; haveE = 1;
        if (cc) b[n++] = 1;
        if (n + 2 > cap) { fprintf(stderr, "buffer\n"); return 1; }
        uint8_t *t = a; a = b; b = t;
    }
    fclose(S); fclose(BA); fclose(BW);
    fprintf(stderr, "identity checks: %ld, failures: %ld\n", checked_id, bad_id);
    return 0;
}
