/* fool2.c -- like fool.c, but controllers are found by BEAM SEARCH (levels assigned from the view into the band),
 * which reaches much longer windows T.  Every witness is re-verified by direct full-length simulation
 * (the verification is the check; the search is heuristic).
 *
 *   fool2 <seed> <D-offset> <beam B> <max width W> <T1,T2,...> <k1> [k2 ...]
 *
 * Witness property (see fool.c): an orbit segment z_0..z_T with V_D(z_j) = V_D(x_{k-T+j}) (j = 0..T) and F(z_T) a
 * palindrome without overflow, where D = d_no(x_k) - offset.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define TM 128
static int step(const uint8_t *a, int n, uint8_t *b) {
    int c = 0;
    for (int i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; b[i] = t % 10; c = t / 10; }
    if (c) { b[n] = 1; return n + 1; }
    return n;
}
static int dno(const uint8_t *a, int n) {
    int L = (n + 1) / 2;
    for (int D = 1; D <= L; D++) { if (a[D - 1] + a[n - D] >= 10) return D; int ii = L - D; if (a[ii] + a[n - 1 - ii] >= 10) return D; }
    return 1 << 30;
}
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

static uint64_t rs = 0x243F6A8885A308D3ULL;
static uint64_t xr(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

static uint8_t *ring[TM + 1]; static int ringn[TM + 1];
static uint8_t *xs[TM + 1]; static int ns[TM + 1];
static int D, T, W;

/* model builders.  mode 0: outer model (outer view + outer ctrl + zeros);  mode 1: full short model;  mode 2: full length */
static int build(uint8_t *z, int mode, const int *bo, const int *bi) {
    int n = ns[0], L = (n + 1) / 2, np, Lp;
    if (mode == 0) { Lp = D + W + T + 10; np = 2 * Lp - (n & 1); }
    else if (mode == 1) { Lp = 2 * D + 2 * W + 2 * T + 16; np = 2 * Lp - (n & 1); }
    else { np = n; Lp = L; }
    memset(z, 0, np + 2);
    for (int i = 0; i < D; i++) { z[i] = xs[0][i]; z[np - 1 - i] = xs[0][n - 1 - i]; }
    for (int j = 0; j < W; j++) put_level(z, np, D + j, bo[j]);
    if (mode >= 1) {
        for (int t = 1; t <= D; t++) { int iz = Lp - t, ix = L - t; z[iz] = xs[0][ix]; z[np - 1 - iz] = xs[0][n - 1 - ix]; }
        for (int j = 0; j < W; j++) put_level(z, np, Lp - D - 1 - j, bi[j]);   /* bi[0] = level next to the inner view */
    }
    return np;
}
/* simulate; return score = steps passed (0..T), +1 if final condition holds; *small = #levels with s<=9 at the end */
static uint8_t *sa, *sb;
static int simulate(int mode, const int *bo, const int *bi, int checkinner, int *small, int finalhalf) {
    int m = build(sa, mode, bo, bi), passed = 0; uint8_t *p = sa, *q = sb;
    if (mode == 2 && (!outer_eq(p, m, xs[0], ns[0], D) || !inner_eq(p, m, xs[0], ns[0], D))) return -1;
    for (int j = 1; j <= T; j++) {
        int m2 = step(p, m, q);
        int ok = (m2 - m) == (ns[j] - ns[j - 1]) && outer_eq(q, m2, xs[j], ns[j], D) && (!checkinner || inner_eq(q, m2, xs[j], ns[j], D));
        if (mode == 2 && m2 != ns[j]) ok = 0;
        uint8_t *tt = p; p = q; q = tt; m = m2;
        if (!ok) { *small = 0; return passed; }
        passed++;
    }
    int Lm = (m + 1) / 2, cnt = 0, all = 1;
    int lo = finalhalf == 1 ? D : (finalhalf == 2 ? Lm / 2 : 0), hi = finalhalf == 1 ? Lm : Lm;
    if (finalhalf == 2) lo = Lm / 2;
    for (int i = lo; i < hi; i++) { if (p[i] + p[m - 1 - i] <= 9) cnt++; else all = 0; }
    if (finalhalf == 2) for (int i = 0; i < Lm / 2; i++) if (p[i] + p[m - 1 - i] > 9) all = 0;
    *small = cnt;
    if (mode == 2) {           /* full check: F(z_T) palindrome without overflow */
        int m2 = step(p, m, q), pal = (m2 == m);
        for (int i = 0; i < m2 / 2 && pal; i++) if (q[i] != q[m2 - 1 - i]) pal = 0;
        return pal ? T + 1 : T;
    }
    return all ? T + 1 : T;
}

typedef struct { int v[64]; long key; } Cand;
static int cmpc(const void *a, const void *b) { long x = ((const Cand *)a)->key, y = ((const Cand *)b)->key; return x < y ? 1 : x > y ? -1 : 0; }

/* beam search over one controller.  side 0: outer (uses mode 0, bo varies); side 1: inner (mode 1, bi varies, bo fixed) */
static int beam(int side, int B, int *bo, int *bi) {
    Cand *beamv = calloc(B, sizeof(Cand)), *next = calloc((size_t)B * 19, sizeof(Cand));
    int nb = 1; memset(beamv[0].v, 0, sizeof beamv[0].v);
    for (int t = 0; t < W; t++) {
        int nn = 0;
        for (int b = 0; b < nb; b++) for (int v = 0; v <= 18; v++) {
            Cand c = beamv[b]; c.v[t] = v;
            int small, sc;
            if (side == 0) sc = simulate(0, c.v, bi, 0, &small, 1);
            else sc = simulate(1, bo, c.v, 1, &small, 2);
            if (sc == T + 1) { if (side == 0) memcpy(bo, c.v, sizeof(int) * W); else memcpy(bi, c.v, sizeof(int) * W);
                               free(beamv); free(next); return t + 1; }
            c.key = ((long)sc << 40) + ((long)small << 20) + (long)(xr() & 0xFFFFF);
            next[nn++] = c;
        }
        qsort(next, nn, sizeof(Cand), cmpc);
        nb = nn < B ? nn : B;
        if (getenv("FOOL_DEBUG") && (t % 4 == 3 || t == W - 1)) fprintf(stderr, "    side %d level %d: best score %ld (steps passed, %d = all+final), small %ld\n", side, t, next[0].key >> 40, T + 1, (next[0].key >> 20) & 0xFFFFF);
        memcpy(beamv, next, nb * sizeof(Cand));
    }
    /* hill climbing from the best beam candidates: single-level and two-level changes */
    for (int start = 0; start < nb && start < 8; start++) {
        Cand cur = beamv[start];
        int curs, cursmall; curs = side == 0 ? simulate(0, cur.v, bi, 0, &cursmall, 1) : simulate(1, bo, cur.v, 1, &cursmall, 2);
        long curkey = ((long)curs << 20) + cursmall;
        for (int round = 0; round < 30; round++) {
            long bestkey = curkey; Cand best = cur; int improved = 0;
            for (int t1 = 0; t1 < W; t1++) for (int v1 = 0; v1 <= 18; v1++) {
                if (v1 == cur.v[t1]) continue;
                Cand c = cur; c.v[t1] = v1; int sm, sc = side == 0 ? simulate(0, c.v, bi, 0, &sm, 1) : simulate(1, bo, c.v, 1, &sm, 2);
                if (sc == T + 1) { if (side == 0) memcpy(bo, c.v, sizeof(int) * W); else memcpy(bi, c.v, sizeof(int) * W); free(beamv); free(next); return W; }
                long key = ((long)sc << 20) + sm; if (key > bestkey) { bestkey = key; best = c; improved = 1; }
            }
            if (!improved) {
                int lim = W < 20 ? W : 20;
                for (int t1 = 0; t1 < lim && !improved; t1++) for (int t2 = t1 + 1; t2 < lim; t2++)
                    for (int v1 = 0; v1 <= 18; v1++) for (int v2 = 0; v2 <= 18; v2++) {
                        Cand c = cur; c.v[t1] = v1; c.v[t2] = v2; int sm, sc = side == 0 ? simulate(0, c.v, bi, 0, &sm, 1) : simulate(1, bo, c.v, 1, &sm, 2);
                        if (sc == T + 1) { if (side == 0) memcpy(bo, c.v, sizeof(int) * W); else memcpy(bi, c.v, sizeof(int) * W); free(beamv); free(next); return W; }
                        long key = ((long)sc << 20) + sm; if (key > bestkey) { bestkey = key; best = c; improved = 1; }
                    }
            }
            if (!improved) break;
            cur = best; curkey = bestkey;
        }
    }
    if (getenv("FOOL_DEBUG")) {   /* show the bad levels of the best candidate */
        int *vb = beamv[0].v; int m = build(sa, side == 0 ? 0 : 1, side == 0 ? vb : bo, side == 0 ? bi : vb); uint8_t *p = sa, *q = sb;
        for (int j = 1; j <= T; j++) { int m2 = step(p, m, q); uint8_t *tt = p; p = q; q = tt; m = m2; }
        int Lm = (m + 1) / 2; fprintf(stderr, "    best candidate: final length %d, levels %d; bad levels:", m, Lm);
        for (int i = 0; i < Lm; i++) if (p[i] + p[m - 1 - i] > 9) fprintf(stderr, " %d(s=%d)", i, p[i] + p[m - 1 - i]);
        fprintf(stderr, "\n    ctrl:"); for (int j = 0; j < 12; j++) fprintf(stderr, " %d", vb[j]); fprintf(stderr, "\n");
    }
    free(beamv); free(next); return 0;
}

int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage\n"); return 1; }
    const char *seed = argv[1]; int Doff = atoi(argv[2]), B = atoi(argv[3]); W = atoi(argv[4]);
    int Ts[64], nT = 0; { char *s = strdup(argv[5]), *tok = strtok(s, ","); while (tok) { Ts[nT++] = atoi(tok); tok = strtok(0, ","); } }
    int nt = argc - 6; long *tk = malloc(nt * sizeof(long)); for (int i = 0; i < nt; i++) tk[i] = atol(argv[6 + i]);
    long K = tk[nt - 1]; int cap = strlen(seed) + K / 2 + 400;
    for (int r = 0; r <= TM; r++) ring[r] = calloc(cap, 1);
    sa = calloc(cap, 1); sb = calloc(cap, 1);
    int n = strlen(seed); for (int i = 0; i < n; i++) ring[0][i] = seed[n - 1 - i] - '0'; ringn[0] = n;
    int ti = 0;
    for (long k = 0; k <= K; k++) {
        int r = k % (TM + 1);
        if (k > 0) { int rp = (k - 1) % (TM + 1); ringn[r] = step(ring[rp], ringn[rp], ring[r]); }
        if (k != tk[ti]) continue;
        D = dno(ring[r], ringn[r]) - Doff;
        printf("k=%ld n=%d d_no=%d -> fooling at D=%d (beam %d, width <= %d)\n", k, ringn[r], D + Doff, D, B, W);
        for (int iT = 0; iT < nT; iT++) {
            T = Ts[iT]; if (T > k || T > TM) continue;
            for (int j = 0; j <= T; j++) { int rr = (k - T + j) % (TM + 1); xs[j] = ring[rr]; ns[j] = ringn[rr]; }
            if ((ns[0] + 1) / 2 - 2 * D < 2 * W + 2 * T + 20) { printf("  T=%3d: band too small\n", T); continue; }
            int bo[64] = {0}, bi[64] = {0};
            int wo = beam(0, B, bo, bi);
            if (!wo) { printf("  T=%3d: outer controller not found\n", T); fflush(stdout); continue; }
            int wi = beam(1, B, bo, bi);
            if (!wi) { printf("  T=%3d: inner controller not found (outer width %d)\n", T, wo); fflush(stdout); continue; }
            int small, sc = simulate(2, bo, bi, 1, &small, 0);
            if (sc == T + 1) {   /* save the witness z_0 (most significant digit first) */
                int np = build(sa, 2, bo, bi); char path[256];
                snprintf(path, sizeof path, "witness_%s_k%ld_T%d_D%d.txt", seed, k, T, D);
                FILE *f = fopen(path, "w"); for (int i = np - 1; i >= 0; i--) fputc('0' + sa[i], f); fputc('\n', f); fclose(f);
            }
            printf("  T=%3d: %s (outer width %d, inner width %d)\n", T, sc == T + 1 ? "VERIFIED witness on full-length number" : "FAILED full verification", wo, wi);
            fflush(stdout);
        }
        ti++; if (ti >= nt) break;
    }
    return 0;
}
