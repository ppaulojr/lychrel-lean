/* tstat -- reverse-and-add (base 10) trajectory with per-step statistics and windowed tables.
 *   tstat <seed | @file> <K> <prefix> <w0a> <w0b> <s0> <w1a> <w1b> <s1> [snapshot k ...]
 * Per step k = 0..K, statistics of x = F^k(seed) (n digits, a[0] = units digit, h = n/2 levels,
 * pair sums s_i = a[i] + a[n-1-i]) are written to <prefix>_ts.bin as NTS int32 per step:
 *   0 n, 1 ov (n_k > n_{k-1}), 2 B = #{i<h: s_i>=10}, 3 N9 = #{i<h: s_i==9}, 4 mid digit (-1 if n even),
 *   5 D = first level (0..ceil(n/2)-1, middle included) with s>=10 (= ceil(n/2) if none),
 *   6 R = longest run of consecutive levels with s<=9, 7 Peq, 8 Pp1, 9 Pm1 (#levels i<h with
 *   a[n-1-i]-a[i] = 0, +1, -1 mod 10), 10 top, 11 bot, 12 top2, 13 bot2, 14 C = #carries in F(x),
 *   15 = 1 if F(x) is a palindrome (then the run stops).
 * Windows [w0a,w0b) and [w1a,w1b): end tables every step, bulk tables every s0 / s1 steps,
 * split by group g: 0 = x came from an overflow step, 1 = no overflow at k but overflow at k-1,
 * 2 = no overflow at k and k-1.  Written to <prefix>_acc.bin (int64, layout = struct Acc, x2).
 * Snapshots: digits of F^k (most significant first) to <prefix>_k<k>.txt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define M 16
#define NB 20
#define NG 3
#define NTS 16

typedef struct {
    int64_t nsteps[NG];
    int64_t lowcnt[NG][M][10];
    int64_t highcnt[NG][M][10];
    int64_t lev[NG][M][10][10];
    int64_t nsamp[NG];
    int64_t posbin[NG][NB][10];
    int64_t blev[NG][10][10];
    int64_t mlev[NG][10][10];
    int64_t shist[NG][19];
    int64_t ss[NG][19][19];
    int64_t dd[NG][10][10];
    int64_t adj[NG][10][10];
    int64_t runs[NG][32];
    int64_t carrybin[NG][NB][2];
} Acc;

static Acc acc[2];

static void end_tables(Acc *A, int g, const uint8_t *a, long n) {
    A->nsteps[g]++;
    for (int j = 0; j < M && j < n; j++) {
        A->lowcnt[g][j][a[j]]++;
        A->highcnt[g][j][a[n - 1 - j]]++;
        A->lev[g][j][a[j]][a[n - 1 - j]]++;
    }
}

static void bulk_tables(Acc *A, int g, const uint8_t *a, long n) {
    long h = n / 2;
    A->nsamp[g]++;
    for (long i = 0; i < n; i++) A->posbin[g][(int)(i * NB / n)][a[i]]++;
    long lo = M, hi = h - M;
    for (long i = lo; i < hi; i++) {
        int s = a[i] + a[n - 1 - i];
        A->blev[g][a[i]][a[n - 1 - i]]++;
        A->shist[g][s]++;
        if (i + 1 < hi) {
            int s2 = a[i + 1] + a[n - 2 - i];
            int e1 = (a[n - 1 - i] - a[i] + 10) % 10, e2 = (a[n - 2 - i] - a[i + 1] + 10) % 10;
            A->ss[g][s][s2]++;
            A->dd[g][e1][e2]++;
        }
    }
    long mlo = h - M; if (mlo < M) mlo = M;
    for (long i = mlo; i < h; i++) A->mlev[g][a[i]][a[n - 1 - i]]++;
    for (long i = 0; i + 1 < n; i++) A->adj[g][a[i]][a[i + 1]]++;
    long run = 1;
    for (long i = 1; i <= n; i++) {
        if (i < n && a[i] == a[i - 1]) run++;
        else { A->runs[g][run > 31 ? 31 : run]++; run = 1; }
    }
    int c = 0;
    for (long i = 0; i < n; i++) {
        int t = a[i] + a[n - 1 - i] + c; c = t / 10;
        A->carrybin[g][(int)(i * NB / n)][c]++;
    }
}

int main(int argc, char **argv) {
    if (argc < 10) { fprintf(stderr, "usage: tstat <seed|@file> <K> <prefix> w0a w0b s0 w1a w1b s1 [k...]\n"); return 1; }
    char *seed;
    if (argv[1][0] == '@') {
        FILE *f = fopen(argv[1] + 1, "r"); if (!f) { perror("seed"); return 1; }
        fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
        seed = malloc(sz + 1); long r = fread(seed, 1, sz, f); seed[r] = 0; fclose(f);
        while (r > 0 && (seed[r - 1] < '0' || seed[r - 1] > '9')) seed[--r] = 0;
    } else seed = argv[1];
    long K = atol(argv[2]); const char *pre = argv[3];
    long wa[2] = {atol(argv[4]), atol(argv[7])}, wb[2] = {atol(argv[5]), atol(argv[8])}, ws[2] = {atol(argv[6]), atol(argv[9])};
    long n = (long)strlen(seed);
    long cap = n + K / 2 + 64;
    uint8_t *a = malloc(cap), *b = malloc(cap);
    for (long i = 0; i < n; i++) a[i] = (uint8_t)(seed[n - 1 - i] - '0');
    char path[512];
    snprintf(path, sizeof path, "%s_ts.bin", pre);
    FILE *T = fopen(path, "wb");
    int ovprev = 0, ovcur = 0; long prevn = -1;
    int32_t rec[NTS];
    for (long k = 0; k <= K; k++) {
        ovcur = (prevn >= 0 && n > prevn);
        for (int j = 10; j < argc; j++) if (atol(argv[j]) == k) {
            snprintf(path, sizeof path, "%s_k%ld.txt", pre, k);
            FILE *D = fopen(path, "w"); for (long i = n - 1; i >= 0; i--) fputc('0' + a[i], D); fputc('\n', D); fclose(D);
        }
        int g = ovcur ? 0 : (ovprev ? 1 : 2);
        for (int w = 0; w < 2; w++) if (k >= wa[w] && k < wb[w]) {
            end_tables(&acc[w], g, a, n);
            if ((k - wa[w]) % ws[w] == 0) bulk_tables(&acc[w], g, a, n);
        }
        /* fused step: stats + F */
        long h = n / 2, nlev = (n + 1) / 2;
        int B = 0, N9 = 0, Peq = 0, Pp1 = 0, Pm1 = 0, Dset = 0, D = 0, R = 0, run = 0, C = 0;
        int c = 0;
        for (long i = 0; i < h; i++) {
            int lo = a[i], hi = a[n - 1 - i];
            int s = lo + hi;
            int big = s >= 10;
            B += big; N9 += (s == 9);
            if (big) { if (!Dset) { D = (int)i; Dset = 1; } run = 0; } else { run++; if (run > R) R = run; }
            int e = hi - lo;
            Peq += (e == 0); Pp1 += (e == 1 || e == -9); Pm1 += (e == -1 || e == 9);
            int t = s + c; b[i] = (uint8_t)(t % 10); c = t / 10; C += c;
        }
        int mid = -1;
        if (n & 1) {
            mid = a[h]; int s = 2 * mid;
            if (s >= 10) { if (!Dset) { D = (int)h; Dset = 1; } run = 0; } else { run++; if (run > R) R = run; }
            int t = s + c; b[h] = (uint8_t)(t % 10); c = t / 10; C += c;
        }
        if (!Dset) D = (int)nlev;
        for (long i = n - h; i < n; i++) {
            int t = a[i] + a[n - 1 - i] + c; b[i] = (uint8_t)(t % 10); c = t / 10; C += c;
        }
        long nn = n; if (c) b[nn++] = 1;
        int pal = 1; for (long i = 0; i < nn / 2; i++) if (b[i] != b[nn - 1 - i]) { pal = 0; break; }
        rec[0] = (int32_t)n; rec[1] = ovcur; rec[2] = B; rec[3] = N9; rec[4] = mid; rec[5] = D; rec[6] = R;
        rec[7] = Peq; rec[8] = Pp1; rec[9] = Pm1; rec[10] = a[n - 1]; rec[11] = a[0];
        rec[12] = n > 1 ? a[n - 2] : -1; rec[13] = n > 1 ? a[1] : -1; rec[14] = C; rec[15] = pal;
        fwrite(rec, sizeof rec, 1, T);
        if (pal && k < K) { fprintf(stderr, "%s: F^%ld is a palindrome (length %ld)\n", pre, k + 1, nn); K = k + 1; }
        if (k == K) break;
        prevn = n; ovprev = ovcur;
        uint8_t *tmp = a; a = b; b = tmp; n = nn;
        if (n + 2 > cap) { fprintf(stderr, "buffer\n"); return 1; }
    }
    fclose(T);
    snprintf(path, sizeof path, "%s_acc.bin", pre);
    FILE *A = fopen(path, "wb"); fwrite(acc, sizeof acc, 1, A); fclose(A);
    return 0;
}
