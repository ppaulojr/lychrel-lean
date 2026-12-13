/*
 * lyscan — reverse-and-add trajectories in an arbitrary base.
 *
 *   lyscan scan <base> <seed_max> <steps> <max_runs>
 *       For every seed in [base, seed_max) that starts a new thread, iterate up to <steps>
 *       times. Seeds that never hit a palindrome are "survivors". For each survivor print
 *           S <seed> <len> <runs>
 *       where <len> is the number of digits and <runs> the number of maximal blocks of equal
 *       digits after <steps> steps (only if runs <= max_runs). A final line
 *           T <base> <seeds_tested> <new_threads> <survivors> <regular>
 *       summarises the base.
 *
 *   lyscan dump <base> <seed> <from> <to>
 *       Print the run-length encoding (most significant run first) of iterates from..to:
 *           <i> <d>:<len> <d>:<len> ...
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int *d; int n, cap; } Num;  /* digits, least significant first */

static void num_set(Num *x, uint64_t v, int b) {
    x->n = 0;
    while (v) { x->d[x->n++] = (int)(v % b); v /= b; }
}

static int is_pal(const Num *x) {
    for (int i = 0, j = x->n - 1; i < j; i++, j--)
        if (x->d[i] != x->d[j]) return 0;
    return 1;
}

/* x <- x + reverse(x); y is scratch */
static void step(Num *x, Num *y, int b) {
    int n = x->n, c = 0;
    if (y->cap < n + 2) { y->cap = 2 * (n + 2); y->d = realloc(y->d, sizeof(int) * y->cap); }
    for (int i = 0; i < n; i++) {
        int s = x->d[i] + x->d[n - 1 - i] + c;
        if (s >= b) { y->d[i] = s - b; c = 1; } else { y->d[i] = s; c = 0; }
    }
    y->n = n;
    if (c) y->d[y->n++] = 1;
    Num t = *x; *x = *y; *y = t;
}

static int runs(const Num *x) {
    int r = 0;
    for (int i = 0; i < x->n; i++) if (i == 0 || x->d[i] != x->d[i - 1]) r++;
    return r;
}

static uint64_t hash(const Num *x) {
    uint64_t h = 1469598103934665603ULL ^ (uint64_t)x->n;
    for (int i = 0; i < x->n; i++) { h ^= (uint64_t)x->d[i] + 1; h *= 1099511628211ULL; }
    return h ? h : 1;
}

/* open-addressing hash set of thread fingerprints */
#define HBITS 24
static uint64_t *H;
static int hs_insert(uint64_t h) { /* returns 1 if it was already present */
    uint64_t m = (1ULL << HBITS) - 1, i = h & m;
    while (H[i]) { if (H[i] == h) return 1; i = (i + 1) & m; }
    H[i] = h; return 0;
}

static Num mk(int cap) { Num x; x.cap = cap; x.n = 0; x.d = malloc(sizeof(int) * cap); return x; }
static void grow(Num *x, int need) {
    if (x->cap < need) { x->cap = 2 * need; x->d = realloc(x->d, sizeof(int) * x->cap); }
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: see source\n"); return 1; }
    int b = atoi(argv[2]);
    Num x = mk(64), y = mk(64);
    if (!strcmp(argv[1], "scan")) {
        uint64_t smax = strtoull(argv[3], 0, 10);
        int T = atoi(argv[4]), rmax = atoi(argv[5]);
        const int FP = 40;  /* fingerprint the first FP iterates of every thread */
        H = calloc(1ULL << HBITS, sizeof(uint64_t));
        long tested = 0, threads = 0, surv = 0, regular = 0;
        for (uint64_t s = b; s < smax; s++) {
            tested++;
            grow(&x, 64); grow(&y, 64); num_set(&x, s, b);
            int seen = 0, pal = 0;
            for (int i = 0; i <= T; i++) {
                if (i < FP && hs_insert(hash(&x))) { seen = 1; break; }
                if (is_pal(&x)) { pal = 1; break; }
                grow(&x, x.n + 2);
                step(&x, &y, b);
            }
            if (seen) continue;
            threads++;
            if (pal) continue;
            surv++;
            int r = runs(&x);
            if (r <= rmax) { regular++; printf("S %llu %d %d\n", (unsigned long long)s, x.n, r); fflush(stdout); }
        }
        printf("T %d %ld %ld %ld %ld\n", b, tested, threads, surv, regular);
    } else if (!strcmp(argv[1], "dump")) {
        uint64_t s = strtoull(argv[3], 0, 10);
        int from = atoi(argv[4]), to = atoi(argv[5]);
        num_set(&x, s, b);
        for (int i = 0; i <= to; i++) {
            if (i >= from) {
                printf("%d", i);
                for (int j = x.n - 1; j >= 0;) {
                    int k = j; while (k >= 0 && x.d[k] == x.d[j]) k--;
                    printf(" %d:%d", x.d[j], j - k);
                    j = k;
                }
                printf("\n");
            }
            grow(&x, x.n + 2);
            step(&x, &y, b);
        }
    }
    return 0;
}
