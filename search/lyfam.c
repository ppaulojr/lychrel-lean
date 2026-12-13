/*
 * lyfam — search for self-reproducing reverse-and-add families in base b.
 *
 *   lyfam <base> <trials> <rng_seed> [N=300] [S=6000] [R=320] [XL=6] [YL=8]
 *
 * Each trial builds a number of the shape
 *       X (b-1)^N Y 0^N Z     or     X 0^N Y (b-1)^N Z
 * with random short X, Y, Z (most significant first), then iterates reverse-and-add.
 * The "skeleton" of an iterate is its run-length encoding with every run of length >= LONG
 * replaced by a marker. A trial stops when
 *   - an iterate is a palindrome            (fail),
 *   - the skeleton has more than R runs     (fail: chaotic zone too large),
 *   - S steps pass                          (fail),
 *   - a skeleton repeats                    (candidate family).
 * Candidates are re-checked for 4 extra laps (same skeleton, long runs growing by the same
 * amount every lap) and printed as
 *       F <base> <step> <period> <growth> <digits msb-first of the iterate at <step>>
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LONG 40
#define MAXRUNS 4096

typedef struct { int *d; int n, cap; } Num;  /* least significant first */

static void grow(Num *x, int need) {
    if (x->cap < need) { x->cap = 2 * need; x->d = realloc(x->d, sizeof(int) * x->cap); }
}
static int is_pal(const Num *x) {
    for (int i = 0, j = x->n - 1; i < j; i++, j--) if (x->d[i] != x->d[j]) return 0;
    return 1;
}
static void step(Num *x, Num *y, int b) {
    int n = x->n, c = 0;
    grow(y, n + 2);
    for (int i = 0; i < n; i++) {
        int s = x->d[i] + x->d[n - 1 - i] + c;
        if (s >= b) { y->d[i] = s - b; c = 1; } else { y->d[i] = s; c = 0; }
    }
    y->n = n;
    if (c) y->d[y->n++] = 1;
    Num t = *x; *x = *y; *y = t;
}

/* run-length encoding, least significant run first */
typedef struct { int dig[MAXRUNS], len[MAXRUNS], n; } RLE;
static int rle(const Num *x, RLE *r, int cap) {
    r->n = 0;
    for (int i = 0; i < x->n;) {
        int j = i; while (j < x->n && x->d[j] == x->d[i]) j++;
        if (r->n >= cap) return 0;
        r->dig[r->n] = x->d[i]; r->len[r->n] = j - i; r->n++;
        i = j;
    }
    return 1;
}
static uint64_t skel_hash(const RLE *r) {
    uint64_t h = 1469598103934665603ULL ^ (uint64_t)r->n;
    for (int i = 0; i < r->n; i++) {
        uint64_t l = r->len[i] >= LONG ? 0xFFFF : (uint64_t)r->len[i];
        h ^= ((uint64_t)r->dig[i] << 20) ^ l; h *= 1099511628211ULL;
    }
    return h ? h : 1;
}
static int same_skel(const RLE *a, const RLE *b) {
    if (a->n != b->n) return 0;
    for (int i = 0; i < a->n; i++) {
        if (a->dig[i] != b->dig[i]) return 0;
        int la = a->len[i] >= LONG, lb = b->len[i] >= LONG;
        if (la != lb) return 0;
        if (!la && a->len[i] != b->len[i]) return 0;
    }
    return 1;
}

static uint64_t rng;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)(rng >> 11); }

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: lyfam base trials seed [N S R XL YL]\n"); return 1; }
    int b = atoi(argv[1]);
    long trials = atol(argv[2]);
    rng = strtoull(argv[3], 0, 10) * 2654435761ULL + 88172645463325252ULL;
    int N = argc > 4 ? atoi(argv[4]) : 300;
    int S = argc > 5 ? atoi(argv[5]) : 6000;
    int R = argc > 6 ? atoi(argv[6]) : 320;
    int XL = argc > 7 ? atoi(argv[7]) : 6;
    int YL = argc > 8 ? atoi(argv[8]) : 8;

    Num x = {0}, y = {0}, z = {0};
    grow(&x, 4 * N + 64); grow(&y, 4 * N + 64); grow(&z, 4 * N + 64);
    uint64_t *hist = malloc(sizeof(uint64_t) * (S + 1));
    static RLE r, r1, r2;
    long found = 0;
    for (long tr = 0; tr < trials; tr++) {
        /* build X B1 Y B2 Z, msb first, then store lsb first */
        int lx = 1 + rnd() % XL, ly = rnd() % (YL + 1), lz = 1 + rnd() % XL;
        int flip = rnd() & 1;
        int tmp[8192], m = 0;
        tmp[m++] = 1 + rnd() % (b - 1);
        for (int i = 1; i < lx; i++) tmp[m++] = rnd() % b;
        for (int i = 0; i < N; i++) tmp[m++] = flip ? 0 : b - 1;
        for (int i = 0; i < ly; i++) tmp[m++] = rnd() % b;
        for (int i = 0; i < N; i++) tmp[m++] = flip ? b - 1 : 0;
        for (int i = 0; i < lz; i++) tmp[m++] = rnd() % b;
        x.n = m;
        for (int i = 0; i < m; i++) x.d[i] = tmp[m - 1 - i];

        int fail = 0, at = -1, per = 0;
        for (int s = 0; s <= S; s++) {
            if (is_pal(&x)) { fail = 1; break; }
            if (!rle(&x, &r, R)) { fail = 1; break; }
            uint64_t h = skel_hash(&r);
            hist[s] = h;
            for (int p = s - 1; p >= 0 && p >= s - 64; p--)
                if (hist[p] == h) { at = p; per = s - p; break; }
            if (at >= 0) break;
            grow(&x, x.n + 2);
            step(&x, &y, b);
        }
        if (fail || at < 0) continue;
        /* x is the iterate at step at+per; verify 4 more laps: same skeleton, constant growth */
        grow(&z, x.n + 8); z.n = x.n; memcpy(z.d, x.d, sizeof(int) * x.n);
        rle(&x, &r1, MAXRUNS);
        int ok = 1, gsum = -1;
        int prevlen[MAXRUNS], growth[MAXRUNS];
        for (int i = 0; i < r1.n; i++) prevlen[i] = r1.len[i];
        for (int lap = 0; lap < 4 && ok; lap++) {
            for (int k = 0; k < per; k++) {
                if (is_pal(&x)) { ok = 0; break; }
                grow(&x, x.n + 2); step(&x, &y, b);
            }
            if (!ok) break;
            rle(&x, &r2, MAXRUNS);
            if (!same_skel(&r1, &r2)) { ok = 0; break; }
            int g = 0;
            for (int i = 0; i < r2.n; i++) {
                int d = r2.len[i] - prevlen[i];
                if (lap == 0) growth[i] = d; else if (growth[i] != d) { ok = 0; break; }
                g += d; prevlen[i] = r2.len[i];
            }
            gsum = g;
        }
        if (!ok || gsum <= 0) continue;
        found++;
        printf("F %d %d %d %d ", b, at + per, per, gsum);
        for (int i = z.n - 1; i >= 0; i--) printf("%d%s", z.d[i], i ? "," : "\n");
        fflush(stdout);
    }
    fprintf(stderr, "base %d: %ld trials, %ld candidates\n", b, trials, found);
    return 0;
}
