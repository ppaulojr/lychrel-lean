/* nullsp.c -- null space of an integer matrix modulo m = p^k.
 *   nullsp <p> <k> <in.bin> <out.bin>
 * in.bin : int32 r, int32 c, then r*c int16 (row-major)
 * out.bin: int32 g (number of generators), int32 c, then g*c uint16 generators (entries mod m),
 *          followed by g int32 "orders exponent" e_j: the generator has additive order p^e_j.
 * k = 1: incremental echelon form over GF(p) with lazy reduction (fast path).
 * k > 1: Smith form over Z/p^k with full pivoting (columns transformed by V); kernel generators
 *        V[:,j] * p^(k - v_j) for pivots with v_j > 0, and V[:,j] for j >= rank.  */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static int P, Kexp, M;
static int val(long x) { x %= M; if (x < 0) x += M; if (!x) return Kexp; int v = 0; while (x % P == 0) { x /= P; v++; } return v; }
static long inv_unit(long u) { /* inverse of a unit mod M by brute force (M small) */
    u %= M; if (u < 0) u += M;
    for (long t = 1; t < M; t++) if ((u * t) % M == 1) return t;
    fprintf(stderr, "no inverse\n"); exit(1);
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: nullsp p k in out\n"); return 1; }
    P = atoi(argv[1]); Kexp = atoi(argv[2]); M = 1; for (int i = 0; i < Kexp; i++) M *= P;
    FILE *f = fopen(argv[3], "rb"); int32_t r, c;
    if (fread(&r, 4, 1, f) != 1 || fread(&c, 4, 1, f) != 1) return 1;
    int16_t *A16 = malloc((size_t)r * c * 2);
    if (fread(A16, 2, (size_t)r * c, f) != (size_t)r * c) { fprintf(stderr, "short read\n"); return 1; }
    fclose(f);
    FILE *o = fopen(argv[4], "wb");
    if (Kexp == 1) {
        int p = P;
        uint16_t **piv = malloc(sizeof(uint16_t *) * (c + 1)); int *pc = malloc(sizeof(int) * (c + 1)); int np = 0;
        uint32_t *acc = malloc(sizeof(uint32_t) * c);
        char *ispiv = calloc(c, 1);
        for (int i = 0; i < r && np < c; i++) {
            for (int l = 0; l < c; l++) { int v = A16[(size_t)i * c + l] % p; if (v < 0) v += p; acc[l] = v; }
            int cnt = 0;
            for (int j = 0; j < np; j++) {
                uint32_t fct = acc[pc[j]] % p;
                if (fct) { uint32_t mul = p - fct; const uint16_t *pr = piv[j]; for (int l = 0; l < c; l++) acc[l] += mul * pr[l]; }
                if (++cnt == 2000) { for (int l = 0; l < c; l++) acc[l] %= p; cnt = 0; }
            }
            int lead = -1;
            for (int l = 0; l < c; l++) { acc[l] %= p; if (acc[l] && lead < 0) lead = l; }
            if (lead < 0) continue;
            /* normalize to leading 1 */
            long iv = 1; for (long t = 1; t < p; t++) if ((acc[lead] * t) % p == 1) { iv = t; break; }
            uint16_t *row = malloc(sizeof(uint16_t) * c);
            for (int l = 0; l < c; l++) row[l] = (uint16_t)((acc[l] * iv) % p);
            piv[np] = row; pc[np] = lead; ispiv[lead] = 1; np++;
        }
        int nfree = c - np;
        fprintf(stderr, "GF(%d): rows %d cols %d rank %d nullity %d\n", p, r, c, np, nfree);
        int32_t g = nfree; fwrite(&g, 4, 1, o); fwrite(&c, 4, 1, o);
        uint16_t *w = malloc(sizeof(uint16_t) * c);
        for (int fc = 0; fc < c; fc++) {
            if (ispiv[fc]) continue;
            memset(w, 0, sizeof(uint16_t) * c); w[fc] = 1;
            for (int j = np - 1; j >= 0; j--) {
                long s = 0; const uint16_t *pr = piv[j];
                for (int l = 0; l < c; l++) if (l != pc[j] && pr[l] && w[l]) s += (long)pr[l] * w[l];
                s %= p; w[pc[j]] = (uint16_t)((p - s) % p);
            }
            fwrite(w, sizeof(uint16_t), c, o);
        }
        for (int j = 0; j < nfree; j++) { int32_t e = 1; fwrite(&e, 4, 1, o); }
        fclose(o); return 0;
    }
    /* Z/p^k: Smith form with full pivoting */
    long *A = malloc(sizeof(long) * (size_t)r * c);
    for (size_t t = 0; t < (size_t)r * c; t++) { long v = A16[t] % M; if (v < 0) v += M; A[t] = v; }
    long *V = calloc((size_t)c * c, sizeof(long)); for (int i = 0; i < c; i++) V[(size_t)i * c + i] = 1;
    int *colperm = malloc(sizeof(int) * c); for (int i = 0; i < c; i++) colperm[i] = i;
    int rank = 0; int *vexp = malloc(sizeof(int) * c);
    int pp[64]; pp[0] = 1; for (int i = 1; i <= Kexp; i++) pp[i] = pp[i - 1] * P;
    for (int t = 0; t < r && t < c; t++) {
        int bv = Kexp, bi = -1, bj = -1;
        for (int i = t; i < r && bv > 0; i++) for (int j = t; j < c; j++) { long x = A[(size_t)i * c + j]; if (x) { int v = val(x); if (v < bv) { bv = v; bi = i; bj = j; if (!v) break; } } }
        if (bi < 0) break;
        /* swap rows t, bi */
        if (bi != t) for (int j = 0; j < c; j++) { long tmp = A[(size_t)t * c + j]; A[(size_t)t * c + j] = A[(size_t)bi * c + j]; A[(size_t)bi * c + j] = tmp; }
        /* swap columns t, bj in A and V */
        if (bj != t) {
            for (int i = 0; i < r; i++) { long tmp = A[(size_t)i * c + t]; A[(size_t)i * c + t] = A[(size_t)i * c + bj]; A[(size_t)i * c + bj] = tmp; }
            for (int i = 0; i < c; i++) { long tmp = V[(size_t)i * c + t]; V[(size_t)i * c + t] = V[(size_t)i * c + bj]; V[(size_t)i * c + bj] = tmp; }
        }
        long e = A[(size_t)t * c + t]; long u = e / pp[bv]; long ui = inv_unit(u);
        for (int j = t; j < c; j++) A[(size_t)t * c + j] = (A[(size_t)t * c + j] * ui) % M;  /* pivot becomes p^bv */
        for (int i = t + 1; i < r; i++) {
            long x = A[(size_t)i * c + t]; if (!x) continue;
            long q = x / pp[bv]; /* exact */
            for (int j = t; j < c; j++) { long y = A[(size_t)i * c + j] - q * A[(size_t)t * c + j]; y %= M; if (y < 0) y += M; A[(size_t)i * c + j] = y; }
        }
        for (int j = t + 1; j < c; j++) {
            long x = A[(size_t)t * c + j]; if (!x) continue;
            long q = x / pp[bv];
            for (int i = 0; i < c; i++) { long y = V[(size_t)i * c + j] - q * V[(size_t)i * c + t]; y %= M; if (y < 0) y += M; V[(size_t)i * c + j] = y; }
            A[(size_t)t * c + j] = 0;
        }
        vexp[t] = bv; rank++;
    }
    int g = 0; for (int t = 0; t < rank; t++) if (vexp[t] > 0) g++; g += c - rank;
    fprintf(stderr, "Z/%d: rows %d cols %d, pivots %d (of which non-unit %d), generators %d\n", M, r, c, rank, g - (c - rank), g);
    int32_t g32 = g; fwrite(&g32, 4, 1, o); fwrite(&c, 4, 1, o);
    uint16_t *w = malloc(sizeof(uint16_t) * c); int32_t *ords = malloc(sizeof(int32_t) * g); int gi = 0;
    for (int t = 0; t < c; t++) {
        int sc; int ordexp;
        if (t < rank) { if (vexp[t] == 0) continue; sc = pp[Kexp - vexp[t]]; ordexp = vexp[t]; }
        else { sc = 1; ordexp = Kexp; }
        for (int i = 0; i < c; i++) w[i] = (uint16_t)((V[(size_t)i * c + t] * sc) % M);
        fwrite(w, sizeof(uint16_t), c, o); ords[gi++] = ordexp;
    }
    fwrite(ords, 4, g, o);
    fclose(o); return 0;
}
