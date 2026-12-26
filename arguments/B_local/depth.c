/* depth.c -- certificate depth along a reverse-and-add trajectory.
 *   depth <seed digits | rand:<ndigits>:<rngseed>> <K> <outprefix>
 * For each iterate x = x_k (k = 0..K) with n digits and L = ceil(n/2) levels (level i pairs positions i and n-1-i;
 * for odd n the last level is the middle digit, with s = 2*digit), let delta(i) = min(i+1, L-i) (1 = outermost or innermost).
 *   d_no  = min delta(i) over levels with s_i >= 10              (certifies: F(x) is not a palindrome WITHOUT overflow)
 *   d_ov  = min delta(i) over levels with s_i not in {0, 11}      (certifies: F(x) is not a palindrome WITH overflow)
 *   d     = max(d_no, d_ov)   = least D such that the outer D and inner D levels prove F(x) is not a palindrome.
 *   dO, dI = the same with only the outer (resp. only the inner) levels visible.
 * Also: digit sum S(x), carry count C(x) (= (2S(x) - S(F(x)))/9), rho = S(F(x))/S(x), and
 *   R(x) = #levels with s in {10,12,...,18} (each such level alone excludes both kinds of palindrome).
 * Writes <outprefix>_depth.txt: "k n d d_no d_ov dO dI ovf" (ovf = 1 if x_k -> x_{k+1} overflows), and a summary on stdout.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BIG 1000000
static uint64_t rs;
static uint64_t xr(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

static inline int lvl_s(const uint8_t *a, long n, long i) { return a[i] + a[n - 1 - i]; }  /* middle: 2*a[m] automatically */

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage\n"); return 1; }
    long K = atol(argv[2]); const char *pre = argv[3];
    char *seed;
    if (!strncmp(argv[1], "rand:", 5)) {
        int nd = atoi(argv[1] + 5); char *p = strchr(argv[1] + 5, ':'); rs = p ? strtoull(p + 1, 0, 10) * 2654435761ULL + 12345 : 1;
        for (int i = 0; i < 20; i++) xr();
        seed = malloc(nd + 1); for (int i = 0; i < nd; i++) seed[i] = '0' + xr() % 10; if (seed[0] == '0') seed[0] = '1'; seed[nd] = 0;
    } else seed = argv[1];
    long n = strlen(seed), cap = n + K / 2 + 64;
    uint8_t *a = malloc(cap), *b = malloc(cap);
    for (long i = 0; i < n; i++) a[i] = seed[n - 1 - i] - '0';
    char path[512]; snprintf(path, sizeof path, "%s_depth.txt", pre);
    FILE *out = fopen(path, "w");
    long hist[64] = {0}, histO[64] = {0}, histI[64] = {0}, histno[64] = {0};
    int rec = 0; double rhomin = 1e9, rhomax = -1e9; long krhomin = -1, krhomax = -1;
    double rhomin100 = 1e9, rhomax100 = -1e9, Rfmin = 1e9, Cfmin = 1e9, Cfmax = -1; long kRf = -1;
    long S = 0; for (long i = 0; i < n; i++) S += a[i];
    long novf = 0, pal = 0;
    for (long k = 0; k <= K; k++) {
        long L = (n + 1) / 2;
        /* depths */
        int dno = BIG, dov = BIG, dOno = BIG, dOov = BIG, dIno = BIG, dIov = BIG;
        for (long D = 1; D <= L && (dno == BIG || dov == BIG); D++) {
            long io = D - 1, ii = L - D;
            int so = lvl_s(a, n, io), si = lvl_s(a, n, ii);
            if (dno == BIG && (so >= 10 || si >= 10)) dno = D;
            if (dov == BIG && ((so != 0 && so != 11) || (si != 0 && si != 11))) dov = D;
        }
        for (long D = 1; D <= L && (dOno == BIG || dOov == BIG); D++) {
            int so = lvl_s(a, n, D - 1);
            if (dOno == BIG && so >= 10) dOno = D;
            if (dOov == BIG && so != 0 && so != 11) dOov = D;
        }
        for (long D = 1; D <= L && (dIno == BIG || dIov == BIG); D++) {
            int si = lvl_s(a, n, L - D);
            if (dIno == BIG && si >= 10) dIno = D;
            if (dIov == BIG && si != 0 && si != 11) dIov = D;
        }
        int d = dno > dov ? dno : dov, dO = dOno > dOov ? dOno : dOov, dI = dIno > dIov ? dIno : dIov;
        if (d >= BIG) { pal++; }
        /* step: F, carries, digit sums, R */
        int c = 0; long C = 0, R = 0, S2 = 0;
        for (long i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; b[i] = t % 10; c = t / 10; C += c; S2 += b[i]; }
        for (long i = 0; i < L; i++) { int s = lvl_s(a, n, i); if (s >= 10 && s != 11) R++; }
        long n2 = n; if (c) { b[n2++] = 1; S2 += 1; }
        int ovf = c;
        fprintf(out, "%ld %ld %d %d %d %d %d %d\n", k, n, d < BIG ? d : -1, dno < BIG ? dno : -1, dov < BIG ? dov : -1,
                dO < BIG ? dO : -1, dI < BIG ? dI : -1, ovf);
        if (d < BIG) { hist[d < 63 ? d : 63]++; if (d > rec) { rec = d; printf("record d=%d at k=%ld (n=%ld)  [d_no=%d d_ov=%d dO=%d dI=%d]\n", d, k, n, dno, dov, dO, dI); } }
        if (dO < BIG) histO[dO < 63 ? dO : 63]++;
        if (dI < BIG) histI[dI < 63 ? dI : 63]++;
        if (dno < BIG) histno[dno < 63 ? dno : 63]++;
        double rho = (double)S2 / (double)S;
        if (k >= 1) { if (rho < rhomin) { rhomin = rho; krhomin = k; } if (rho > rhomax) { rhomax = rho; krhomax = k; } }
        if (k >= 100) { if (rho < rhomin100) rhomin100 = rho; if (rho > rhomax100) rhomax100 = rho;
                        double Rf = (double)R / L; if (Rf < Rfmin) { Rfmin = Rf; kRf = k; }
                        double Cf = (double)C / n; if (Cf < Cfmin) Cfmin = Cf; if (Cf > Cfmax) Cfmax = Cf; }
        if (2 * S - S2 != 9 * C) { fprintf(stderr, "carry-count identity failed at k=%ld\n", k); return 1; }
        novf += ovf;
        if (k == K) break;
        uint8_t *t = a; a = b; b = t; n = n2; S = S2;
        if (n + 2 > cap) { fprintf(stderr, "cap\n"); return 1; }
    }
    fclose(out);
    printf("final length %ld, overflow fraction %.5f, palindromic images %ld\n", n, (double)novf / (K + 1), pal);
    printf("hist d   :"); for (int i = 1; i < 30; i++) if (hist[i]) printf(" %d:%ld", i, hist[i]); printf("\n");
    printf("hist d_no:"); for (int i = 1; i < 30; i++) if (histno[i]) printf(" %d:%ld", i, histno[i]); printf("\n");
    printf("hist dO  :"); for (int i = 1; i < 60; i++) if (histO[i]) printf(" %d:%ld", i, histO[i]); printf("\n");
    printf("hist dI  :"); for (int i = 1; i < 60; i++) if (histI[i]) printf(" %d:%ld", i, histI[i]); printf("\n");
    printf("rho = S(x_{k+1})/S(x_k): k>=1 range [%.4f (k=%ld), %.4f (k=%ld)];  k>=100 range [%.4f, %.4f]\n", rhomin, krhomin, rhomax, krhomax, rhomin100, rhomax100);
    printf("k>=100: min R/L = %.4f (k=%ld);  C/n in [%.4f, %.4f]\n", Rfmin, kRf, Cfmin, Cfmax);
    return 0;
}
