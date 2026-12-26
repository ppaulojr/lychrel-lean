/* levels.c -- level statistics of reverse-and-add iterates: how close to a product measure?
 *   ./levels rand n N K seed      (N random n-digit starts, steps 0..K)
 *   ./levels seed196 K stride     (196's trajectory, steps 0..K, every stride-th iterate analysed)
 * For an iterate y of length m, level i (0 <= i < m/2) pairs digits i and m-1-i; s_i = their sum;
 * I_i = [s_i <= 9] ("carry-free level").  F(y) is a palindrome without overflow iff all I_i = 1 (and, for odd m,
 * the middle digit is <= 4).  Statistics are split by type (0: y = start, 1: y = F(w) no overflow,
 * 2: y = F(w) with overflow) and by age bin.  "Bulk" = levels B..h-1-B with B = 12, h = floor(m/2).
 * Output (per type/age bin):
 *   f      = bulk P(I_i = 1)
 *   cd     = bulk P(I_i = 1, I_{i+d} = 1) / f^2 - 1, d = 1..6 (pair correlation)
 *   runs   = bulk P(I_i..I_{i+j-1} all 1) for j = 1..30, and the ratios r_j = P(j+1)/P(j)
 *   outer  = P(I_0..I_{j-1} all 1), j = 1..30 (outer run from the ends)
 *   hist   = bulk pair-sum histogram
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
static uint64_t S;
static inline uint64_t rnd(void) { S ^= S >> 12; S ^= S << 25; S ^= S >> 27; return S * 2685821657736338717ULL; }
#define NB 8          /* age bins */
#define JR 60
#define B 12
typedef struct {
    double npos, ncf, pairs[7], runs[JR + 1], outer[JR + 1], nnum, hist[19];
} Acc;
static Acc acc[3][NB];
static int agebin(long k) {
    if (k == 0) return 0; if (k <= 3) return 1; if (k <= 10) return 2; if (k <= 30) return 3;
    if (k <= 100) return 4; if (k <= 1000) return 5; if (k <= 30000) return 6; return 7;
}
static const char *binname[NB] = {"0", "1-3", "4-10", "11-30", "31-100", "101-1000", "1001-30000", ">30000"};
static uint8_t *I; static int *run; static long icap = 0;
static void analyse(const uint8_t *a, long m, int type, int bin) {
    long h = m / 2;
    if (h + 2 > icap) { icap = 2 * h + 64; I = realloc(I, icap); run = realloc(run, icap * sizeof(int)); }
    for (long i = 0; i < h; i++) I[i] = (a[i] + a[m - 1 - i] <= 9);
    Acc *A = &acc[type][bin];
    A->nnum += 1;
    /* outer run */
    long R = 0; while (R < h && I[R]) R++;
    for (int j = 1; j <= JR; j++) if (R >= j) A->outer[j] += 1;
    if (h < 2 * B + JR + 8) return;
    run[h] = 0;
    for (long i = h - 1; i >= 0; i--) run[i] = I[i] ? 1 + run[i + 1] : 0;
    long lo = B, hi = h - B - JR;          /* run starts restricted so that runs up to JR stay in the bulk */
    for (long i = lo; i < hi; i++) {
        A->npos += 1; A->ncf += I[i];
        for (int d = 1; d <= 6; d++) A->pairs[d] += I[i] & I[i + d];
        int r = run[i]; if (r > JR) r = JR;
        for (int j = 1; j <= r; j++) A->runs[j] += 1;
        A->hist[a[i] + a[m - 1 - i]] += 1;
    }
}
static void report(void) {
    for (int t = 0; t < 3; t++) for (int b = 0; b < NB; b++) {
        Acc *A = &acc[t][b]; if (A->nnum == 0) continue;
        printf("== type %d age %s: numbers %.0f, bulk positions %.0f\n", t, binname[b], A->nnum, A->npos);
        printf("outer P(levels 0..j-1 carry-free):");
        for (int j = 1; j <= JR; j++) { if (A->outer[j] == 0) break; printf(" %d:%.3e", j, A->outer[j] / A->nnum); }
        printf("\n");
        if (A->npos == 0) continue;
        double f = A->ncf / A->npos;
        printf("bulk f=%.5f  pair corr d=1..6:", f);
        for (int d = 1; d <= 6; d++) printf(" %+.4f", A->pairs[d] / A->npos / (f * f) - 1);
        printf("\nbulk runs P(j) and ratio P(j+1)/P(j):");
        for (int j = 1; j <= JR; j++) { if (A->runs[j] < 1) break; printf(" %d:%.3e", j, A->runs[j] / A->npos); }
        printf("\n   ratios:");
        for (int j = 1; j < JR; j++) { if (A->runs[j + 1] < 20) break; printf(" %.4f", A->runs[j + 1] / A->runs[j]); }
        printf("\nbulk pair-sum hist:");
        double tot = 0; for (int s = 0; s < 19; s++) tot += A->hist[s];
        for (int s = 0; s < 19; s++) printf(" %.4f", A->hist[s] / tot);
        printf("\n");
    }
}
int main(int argc, char **argv) {
    if (!strcmp(argv[1], "rand")) {
        int n = atoi(argv[2]); long N = atol(argv[3]); long K = atol(argv[4]);
        S = strtoull(argv[5], 0, 10) * 0x9E3779B97F4A7C15ULL + 7;
        long cap = n + K + 8; uint8_t *a = malloc(cap), *b = malloc(cap);
        for (long t = 0; t < N; t++) {
            long m = n; a[m - 1] = 1 + rnd() % 9; for (long i = 0; i < m - 1; i++) a[i] = rnd() % 10;
            int type = 0;
            for (long k = 0; k <= K; k++) {
                analyse(a, m, type, agebin(k));
                if (k == K) break;
                int c = 0;
                for (long i = 0; i < m; i++) { int s = a[i] + a[m - 1 - i] + c; b[i] = s % 10; c = s / 10; }
                long m2 = m; if (c) b[m2++] = 1;
                uint8_t *tmp = a; a = b; b = tmp; m = m2; type = c ? 2 : 1;
            }
        }
        printf("# rand n=%d N=%ld K=%ld\n", n, N, K);
    } else {
        long K = atol(argv[2]); long stride = atol(argv[3]);
        long cap = 3 + K / 2 + 64; uint8_t *a = calloc(cap, 1), *b = calloc(cap, 1);
        long m = 3; a[0] = 6; a[1] = 9; a[2] = 1; int type = 0;
        for (long k = 0; k <= K; k++) {
            if (k % stride == 0) analyse(a, m, type, agebin(k));
            if (k == K) break;
            int c = 0;
            for (long i = 0; i < m; i++) { int s = a[i] + a[m - 1 - i] + c; b[i] = s % 10; c = s / 10; }
            long m2 = m; if (c) b[m2++] = 1;
            if (m2 + 2 > cap) { fprintf(stderr, "cap\n"); return 1; }
            uint8_t *tmp = a; a = b; b = tmp; m = m2; type = c ? 2 : 1;
        }
        printf("# 196 K=%ld stride=%ld final length %ld\n", K, stride, m);
    }
    report();
    return 0;
}
