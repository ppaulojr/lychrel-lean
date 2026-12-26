/* fool.c -- windowed "fooling" witnesses against local (bounded-depth) arguments.
 *
 *   fool <seed> <D-offset> <Tmax> <wmax> <k1> [k2 ...]          (k's increasing)
 *
 * For each target k (real iterate x_k = F^k(seed)) let D = d_no(x_k) - <D-offset> (offset 1: the largest D for which
 * the depth-D view of x_k has no carry level).  For T = 1..Tmax we look for an orbit segment z_0, ..., z_T
 * (z_{j+1} = F(z_j)) such that
 *     V_D(z_j) = V_D(x_{k-T+j})  for j = 0..T          (same length, same outer-D and inner-D levels)
 *     F(z_T) is a palindrome (without overflow).
 * Such a segment shows that NO argument that looks only at the depth-D views of a window of T+1 consecutive iterates
 * can exclude a palindrome at step k+1, i.e. d_T(x_k) > D.
 *
 * Construction: z_0 = x_{k-T} on its depth-D view; in the band between the views: an outer "controller" of w levels
 * next to the outer view, an inner controller of w levels next to the inner view, zeros elsewhere (zeros absorb
 * carries, so the two controllers act independently).  Controllers (pair sums in 0..18) are found by exhaustive search
 * in a SHORT model (same views, same parity, short zero gap); the result is then re-verified by direct simulation on
 * the FULL-length z_0 (this verification is the actual check; the short model is only a search device).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define TM 40
static int step(const uint8_t *a, int n, uint8_t *b) {
    int c = 0;
    for (int i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; b[i] = t % 10; c = t / 10; }
    if (c) { b[n] = 1; return n + 1; }
    return n;
}
static int dno(const uint8_t *a, int n) {           /* min delta(i) over levels with s_i >= 10 */
    int L = (n + 1) / 2;
    for (int D = 1; D <= L; D++) { if (a[D - 1] + a[n - D] >= 10) return D; int ii = L - D; if (a[ii] + a[n - 1 - ii] >= 10) return D; }
    return 1 << 30;
}
/* compare outer views: same length difference handled by caller; positions from both ends */
static int outer_eq(const uint8_t *z, int nz, const uint8_t *x, int nx, int D) {
    for (int i = 0; i < D; i++) if (z[i] != x[i] || z[nz - 1 - i] != x[nx - 1 - i]) return 0;
    return 1;
}
static int inner_eq(const uint8_t *z, int nz, const uint8_t *x, int nx, int D) {
    if (((nz ^ nx) & 1)) return 0;
    int Lz = (nz + 1) / 2, Lx = (nx + 1) / 2;
    for (int t = 1; t <= D; t++) { int iz = Lz - t, ix = Lx - t; if (z[iz] != x[ix] || z[nz - 1 - iz] != x[nx - 1 - ix]) return 0; }
    return 1;
}
static void put_level(uint8_t *z, int n, int lev, int s) { int hi = s <= 9 ? s : 9; z[n - 1 - lev] = hi; z[lev] = s - hi; }

/* build z (length n') from x (length n): views copied, controllers set, zeros elsewhere.  Lp = number of levels of z. */
static void build(uint8_t *z, int np, const uint8_t *x, int n, int D, int w, const int *bo, const int *bi) {
    int L = (n + 1) / 2, Lp = (np + 1) / 2;
    memset(z, 0, np + 2);
    for (int i = 0; i < D; i++) { z[i] = x[i]; z[np - 1 - i] = x[n - 1 - i]; }
    for (int t = 1; t <= D; t++) { int iz = Lp - t, ix = L - t; z[iz] = x[ix]; z[np - 1 - iz] = x[n - 1 - ix]; }
    for (int j = 0; j < w; j++) { put_level(z, np, D + j, bo[j]); put_level(z, np, Lp - D - w + j, bi[j]); }
}

static uint8_t *ring[TM + 1]; static int ringn[TM + 1];

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage\n"); return 1; }
    const char *seed = argv[1]; int Doff = atoi(argv[2]), Tmax = atoi(argv[3]), wmax = atoi(argv[4]);
    int nt = argc - 5; long *tk = malloc(nt * sizeof(long)); for (int i = 0; i < nt; i++) tk[i] = atol(argv[5 + i]);
    long K = tk[nt - 1]; int cap = strlen(seed) + K / 2 + 64;
    for (int r = 0; r <= TM; r++) ring[r] = calloc(cap, 1);
    int n = strlen(seed); for (int i = 0; i < n; i++) ring[0][i] = seed[n - 1 - i] - '0'; ringn[0] = n;
    uint8_t *za = calloc(cap, 1), *zb = calloc(cap, 1);
    int ti = 0;
    for (long k = 0; k <= K; k++) {
        int r = k % (TM + 1);
        if (k > 0) { int rp = (k - 1) % (TM + 1); ringn[r] = step(ring[rp], ringn[rp], ring[r]); }
        if (k != tk[ti]) continue;
        /* ---- target ---- */
        uint8_t *xk = ring[r]; int nk = ringn[r];
        int D = dno(xk, nk) - Doff;
        printf("k=%ld n=%d d_no=%d -> fooling at D=%d\n", k, nk, D + Doff, D);
        for (int T = 1; T <= Tmax && T <= k && T <= TM; T++) {
            uint8_t *xs[TM + 1]; int ns[TM + 1];
            for (int j = 0; j <= T; j++) { int rr = (k - T + j) % (TM + 1); xs[j] = ring[rr]; ns[j] = ringn[rr]; }
            int L0 = (ns[0] + 1) / 2, ok = 0, wfound = -1;
            int bo[8] = {0}, bi[8] = {0};
            for (int w = 1; w <= wmax && !ok; w++) {
                int G = 2 * T + 16, Go = T + 10;
                if (L0 - 2 * D < 2 * w + 2 * T + 6) break;              /* band too small for this construction */
                int Lp = 2 * D + 2 * w + G, np = 2 * Lp - (ns[0] & 1);
                int Lpo = D + w + Go, npo = 2 * Lpo - (ns[0] & 1);
                static uint8_t sa[4096], sb[4096];
                long ncand = 1; for (int j = 0; j < w; j++) ncand *= 19;
                /* outer search in a model holding only the outer view, the outer controller and zeros */
                int foundO = 0;
                for (long idx = 0; idx < ncand && !foundO; idx++) {
                    long t = idx; for (int j = 0; j < w; j++) { bo[j] = t % 19; t /= 19; }
                    memset(sa, 0, npo + 2);
                    for (int i = 0; i < D; i++) { sa[i] = xs[0][i]; sa[npo - 1 - i] = xs[0][ns[0] - 1 - i]; }
                    for (int j = 0; j < w; j++) put_level(sa, npo, D + j, bo[j]);
                    int m = npo, good = 1; uint8_t *p = sa, *q = sb;
                    for (int j = 1; j <= T && good; j++) {
                        int m2 = step(p, m, q);
                        if ((m2 - m) != (ns[j] - ns[j - 1])) good = 0;
                        else if (!outer_eq(q, m2, xs[j], ns[j], D)) good = 0;
                        uint8_t *tt = p; p = q; q = tt; m = m2;
                    }
                    if (!good) continue;
                    int Lm = (m + 1) / 2;
                    for (int i = D; i < Lm && good; i++) if (p[i] + p[m - 1 - i] > 9) good = 0;
                    if (good) foundO = 1;
                }
                if (!foundO) continue;
                int foundI = 0;
                for (long idx = 0; idx < ncand && !foundI; idx++) {
                    long t = idx; for (int j = 0; j < w; j++) { bi[j] = t % 19; t /= 19; }
                    build(sa, np, xs[0], ns[0], D, w, bo, bi);
                    int m = np, good = 1; uint8_t *p = sa, *q = sb;
                    for (int j = 1; j <= T && good; j++) {
                        int m2 = step(p, m, q);
                        if ((m2 - m) != (ns[j] - ns[j - 1])) good = 0;
                        else if (!inner_eq(q, m2, xs[j], ns[j], D) || !outer_eq(q, m2, xs[j], ns[j], D)) good = 0;
                        uint8_t *tt = p; p = q; q = tt; m = m2;
                    }
                    if (!good) continue;
                    int Lm = (m + 1) / 2;
                    for (int i = Lm / 2; i < Lm && good; i++) if (p[i] + p[m - 1 - i] > 9) good = 0;
                    for (int i = 0; i < Lm / 2 && good; i++) if (p[i] + p[m - 1 - i] > 9) good = 0;
                    if (good) foundI = 1;
                }
                if (!foundI) continue;
                /* ---- full-length verification (the actual check) ---- */
                build(za, ns[0], xs[0], ns[0], D, w, bo, bi);
                int m = ns[0], good = 1; uint8_t *p = za, *q = zb;
                if (!outer_eq(p, m, xs[0], ns[0], D) || !inner_eq(p, m, xs[0], ns[0], D)) good = 0;
                for (int j = 1; j <= T && good; j++) {
                    int m2 = step(p, m, q);
                    if (m2 != ns[j] || !outer_eq(q, m2, xs[j], ns[j], D) || !inner_eq(q, m2, xs[j], ns[j], D)) good = 0;
                    uint8_t *tt = p; p = q; q = tt; m = m2;
                }
                if (good) {
                    int m2 = step(p, m, q), pal = 1;
                    for (int i = 0; i < m2 / 2; i++) if (q[i] != q[m2 - 1 - i]) { pal = 0; break; }
                    if (pal && m2 == m) { ok = 1; wfound = w; }
                    else printf("   (short-model witness failed full verification at T=%d w=%d)\n", T, w);
                } else printf("   (short-model witness failed full view check at T=%d w=%d)\n", T, w);
            }
            if (ok) {
                printf("  T=%2d: VERIFIED witness, w=%d, outer ctrl", T, wfound);
                for (int j = 0; j < wfound; j++) printf(" %d", bo[j]);
                printf(", inner ctrl"); for (int j = 0; j < wfound; j++) printf(" %d", bi[j]);
                printf("\n");
            } else printf("  T=%2d: no witness found (w<=%d)\n", T, wmax);
            fflush(stdout);
        }
        ti++; if (ti >= nt) break;
    }
    return 0;
}
