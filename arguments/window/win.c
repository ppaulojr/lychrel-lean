/* win.c -- certificate depth of reverse-and-add windows (base 10).
 *
 * View V_D(x): length of x, the pair sums s_j = a_j + a_{n-1-j} of the levels
 * j < D and j >= Lam - D, and the middle digit when n is odd.  Levels are the
 * L = n/2 pair levels plus, for odd n, the middle digit as level L
 * (Lam = L + n%2 levels in all), as in agent B's convention.
 *
 * d0(x_k): least D such that every z with V_D(z) = V_D(x_k) has F(z) not a palindrome.
 * d1(x_k): least D such that every pair z0, z1 = F(z0) with V_D(z0) = V_D(x_{k-1})
 *          and V_D(z1) = V_D(x_k) has F(z1) not a palindrome.
 *
 * d1 is decided exactly: z0's levels are read from the outside in.  The state is
 * (carry into the low position, carry into the high position of the previous
 * level, high digit of the previous level of z1); free levels choose any pair sum
 * 0..18.  F(z1) is a palindrome iff all pair sums of z1 are <= 9 and its middle
 * digit is <= 4 (mode A, no overflow), or pair sum 0 is 11, all are 0 or 11 and
 * its middle digit is 0 (mode B, overflow).  Long runs of free levels use powers
 * of the one-level relation.
 *
 * Usage:
 *   win run <seed digits> <K> <out file>   writes "k n ov d0 d1" for k = 1..K
 *   win test < cases                       each line "xprev D" -> "existsA existsB"
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint64_t u64;
#define NS 40
#define NP 18
#define BIG 1000000

static u64 P[2][2][NP][NS];

static inline int ST(int l, int h, int yh) { return l * 20 + h * 10 + yh; }
static inline void DEC(int s, int *l, int *h, int *yh) { *l = s / 20; *h = (s / 10) % 2; *yh = s % 10; }
static inline int modeok(int m, int tau, int first) {
    if (m == 0) return tau <= 9;
    return first ? tau == 11 : (tau == 0 || tau == 11);
}

static void build(void) {
    for (int m = 0; m < 2; m++) for (int ov = 0; ov < 2; ov++) {
        for (int s = 0; s < NS; s++) {
            int l, h, yh; DEC(s, &l, &h, &yh); u64 mask = 0;
            for (int sig = 0; sig <= 18; sig++) for (int hn = 0; hn < 2; hn++) {
                if (((sig + hn) >= 10) != h) continue;
                int ylo = (sig + l) % 10, ln = (sig + l) >= 10, yhi = (sig + hn) % 10;
                int tau = ov ? ylo + yh : ylo + yhi;
                if (!modeok(m, tau, 0)) continue;
                mask |= 1ULL << ST(ln, hn, yhi);
            }
            P[m][ov][0][s] = mask;
        }
        for (int i = 1; i < NP; i++) for (int s = 0; s < NS; s++) {
            u64 a = P[m][ov][i - 1][s], r = 0;
            while (a) { int t = __builtin_ctzll(a); a &= a - 1; r |= P[m][ov][i - 1][t]; }
            P[m][ov][i][s] = r;
        }
    }
}

typedef struct { int n, L, Lam, odd, mid; int *s; } View;

static void mkview(View *v, const int *a, int n) {
    v->n = n; v->L = n / 2; v->odd = n & 1; v->Lam = v->L + v->odd;
    v->mid = v->odd ? a[v->L] : 0;
    for (int j = 0; j < v->L; j++) v->s[j] = a[j] + a[n - 1 - j];
}

static u64 step_level(u64 S, int sig, int ov, int m, int first, int z1v, int target) {
    u64 R = 0;
    while (S) {
        int s = __builtin_ctzll(S); S &= S - 1; int l, h, yh; DEC(s, &l, &h, &yh);
        for (int hn = 0; hn < 2; hn++) {
            if (((sig + hn) >= 10) != h) continue;
            int ylo = (sig + l) % 10, ln = (sig + l) >= 10, yhi = (sig + hn) % 10;
            int tau = ov ? ylo + yh : ylo + yhi;
            if (z1v && tau != target) continue;
            if (!modeok(m, tau, first)) continue;
            R |= 1ULL << ST(ln, hn, yhi);
        }
    }
    return R;
}

static u64 apply_pow(u64 S, int m, int ov, long r) {
    for (int i = 0; r && S; i++, r >>= 1) if (r & 1) {
        if (i >= NP) { fprintf(stderr, "run too long\n"); exit(1); }
        u64 T = 0, a = S;
        while (a) { int t = __builtin_ctzll(a); a &= a - 1; T |= P[m][ov][i][t]; }
        S = T;
    }
    return S;
}

static int close_ok(u64 S, const View *x0, const View *x1, int ov, int m) {
    while (S) {
        int s = __builtin_ctzll(S); S &= S - 1; int l, h, yh; DEC(s, &l, &h, &yh);
        if (!x0->odd) {
            if (h != l) continue;
            if (!ov) return 1;
            int md = yh;                          /* z1 has odd length; its middle digit */
            if (md != x1->mid) continue;
            if (m == 0 ? md <= 4 : md == 0) return 1;
        } else {
            int sum = 2 * x0->mid + l, ymid = sum % 10, co = sum >= 10;
            if (co != h) continue;
            if (!ov) {
                if (ymid != x1->mid) continue;
                if (m == 0 ? ymid <= 4 : ymid == 0) return 1;
            } else {
                int tau = ymid + yh;              /* innermost pair level of z1 */
                if (tau != x1->s[x0->L]) continue;
                if (modeok(m, tau, x0->L == 0)) return 1;
            }
        }
    }
    return 0;
}

/* Is there a pair z0, z1 = F(z0) with the given views and F(z1) a palindrome of mode m? */
static int exists(const View *x0, const View *x1, int D, int m) {
    int ov = x1->n - x0->n;
    if (ov < 0 || ov > 1) { fprintf(stderr, "bad lengths\n"); exit(1); }
    u64 S = 1ULL << ST(0, ov, ov ? 1 : 0);
    int L0 = x0->L, Lam0 = x0->Lam, Lam1 = x1->Lam, j = 0;
    while (j < L0) {
        int z0v = (j < D) || (j >= Lam0 - D);
        if (!z0v) {
            int jend = Lam0 - D; if (jend > L0) jend = L0;
            if (jend - 1 >= Lam1 - D) { fprintf(stderr, "free run meets z1 view\n"); exit(1); }
            S = apply_pow(S, m, ov, jend - j); j = jend;
            if (!S) return 0;
            continue;
        }
        int z1v = (j < D) || (j >= Lam1 - D);
        S = step_level(S, x0->s[j], ov, m, j == 0, z1v, z1v ? x1->s[j] : 0);
        if (!S) return 0;
        j++;
    }
    return close_ok(S, x0, x1, ov, m);
}

static int d0f(const View *x) {
    int dno = BIG, dov = BIG;
    for (int i = 0; i < x->Lam; i++) {
        int v = (i < x->L) ? x->s[i] : 2 * x->mid;
        int del = (i + 1 < x->Lam - i) ? i + 1 : x->Lam - i;
        if (v >= 10 && del < dno) dno = del;
        int okB = (i == 0) ? (v == 11) : (v == 0 || v == 11);
        if (!okB && del < dov) dov = del;
    }
    return dno > dov ? dno : dov;
}

static void fstep(int *a, int *tmp, int *n) {
    int N = *n, c = 0;
    for (int i = 0; i < N; i++) { int v = a[i] + a[N - 1 - i] + c; tmp[i] = v % 10; c = v / 10; }
    if (c) tmp[N++] = c;
    memcpy(a, tmp, sizeof(int) * N); *n = N;
}

static int load(const char *str, int *a) {
    int n = strlen(str);
    for (int i = 0; i < n; i++) a[i] = str[n - 1 - i] - '0';
    return n;
}

int main(int argc, char **argv) {
    build();
    if (argc >= 5 && !strcmp(argv[1], "run")) {
        const char *seed = argv[2]; long K = atol(argv[3]);
        FILE *out = fopen(argv[4], "w");
        long cap = strlen(seed) + K + 16;
        int *a = malloc(sizeof(int) * cap), *tmp = malloc(sizeof(int) * cap);
        View v0, v1; v0.s = malloc(sizeof(int) * cap); v1.s = malloc(sizeof(int) * cap);
        int n = load(seed, a);
        mkview(&v1, a, n);
        for (long k = 1; k <= K; k++) {
            View t = v0; v0 = v1; v1 = t;
            fstep(a, tmp, &n); mkview(&v1, a, n);
            int d0 = d0f(&v1);
            if (d0 < BIG && (exists(&v0, &v1, d0, 0) || exists(&v0, &v1, d0, 1))) {
                fprintf(stderr, "inconsistent at k=%ld (window finds witness at D=d0=%d)\n", k, d0); return 1;
            }
            int d1 = d0;
            for (int D = 1; D < d0; D++)
                if (!exists(&v0, &v1, D, 0) && !exists(&v0, &v1, D, 1)) { d1 = D; break; }
            fprintf(out, "%ld %d %d %d %d\n", k, v1.n, v1.n - v0.n, d0, d1);
        }
        fclose(out);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "test")) {
        static char buf[4096]; int D;
        int a[4096], tmp[4096], s0[4096], s1[4096];
        while (scanf("%4000s %d", buf, &D) == 2) {
            int n = load(buf, a);
            View v0, v1; v0.s = s0; v1.s = s1;
            mkview(&v0, a, n); fstep(a, tmp, &n); mkview(&v1, a, n);
            printf("%d %d\n", exists(&v0, &v1, D, 0), exists(&v0, &v1, D, 1));
        }
        return 0;
    }
    fprintf(stderr, "usage: win run <seed> <K> <out> | win test < cases\n");
    return 1;
}
