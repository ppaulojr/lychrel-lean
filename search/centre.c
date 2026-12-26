/*
 * centre -- the inner half of the family problem (see back.c for the model).
 *
 * State between two levels, going inwards, in a segment where the lap shifts levels by D:
 *   X   = (cb, ct, td at overflow steps), as in back.c
 *   mem = step-0 digits of the last D levels: level q+D at step K must show the digits that
 *         level q shows at step 0.
 * D = 0 outside the first block; D = sum of the block growths so far afterwards; the innermost
 * segment always has D = (number of overflows)/2. A long block (u,v) is left with X = its fixed
 * interface and mem = (u0,v0) D times, and is entered in the same state form.
 * Centre: with 0 or 1 digits left at step 0 the rest of the lap is deterministic: simulate it.
 *
 * For one overflow pattern:
 *   O = goals reached from S0 (D = 0);  I = goals from which the centre closes (D = total);
 *   links between goals for 0 < D < total. A family needs S0 -> goal -> ... -> goal -> centre.
 *
 *   centre <base> <K> <hex pattern> <max states per search> [all]
 *   "all": test the centre from every goal, not only from those reached from outside.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned __int128 S;
#define KM 26
typedef struct { int cb[KM], ct[KM], td[KM]; } X;
typedef struct { X x; int u, v; int bad; } Goal;
static int b, K, o[KM], D, TOT;
static long long maxst, n, hcap; static S *q; static unsigned *h;
static Goal G[200000]; static int ng;
static S pack(const X *x, const int *m) { S k = 0;
    for (int s = 0; s < K; s++) { k = k << 2 | (S)(x->cb[s] << 1 | x->ct[s]); if (o[s]) k = k * b + x->td[s]; }
    for (int i = 0; i < 2 * D; i++) k = k * b + m[i]; return k; }
static void unpack(S k, X *x, int *m) {
    for (int i = 2 * D - 1; i >= 0; i--) { m[i] = (int)(k % b); k /= b; }
    for (int s = K - 1; s >= 0; s--) { x->td[s] = 0; if (o[s]) { x->td[s] = (int)(k % b); k /= b; } x->ct[s] = k & 1; x->cb[s] = k >> 1 & 1; k >>= 2; } }
static unsigned long long hs(S k) { unsigned long long a = (unsigned long long)k * 0x9e3779b97f4a7c15ULL ^ (unsigned long long)(k >> 64) * 0xff51afd7ed558ccdULL; a ^= a >> 32; a *= 0xc4ceb9fe1a85ec53ULL; return a ^ a >> 29; }
static int full;
static void add(S k) { unsigned long long i = hs(k) & (hcap - 1);
    while (h[i]) { if (q[h[i] - 1] == k) return; i = (i + 1) & (hcap - 1); }
    if (n == maxst) { full = 1; return; } q[n++] = k; h[i] = n; }
static int find(S k) { unsigned long long i = hs(k) & (hcap - 1); while (h[i]) { if (q[h[i] - 1] == k) return 1; i = (i + 1) & (hcap - 1); } return 0; }
static X g;
static void goals(int s, int u, int v, int u0, int v0) {
    if (s == K) { if (u == u0 && v == v0) { G[ng].x = g; G[ng].u = u0; G[ng].v = v0; ng++; } return; }
    int sig = u + v;
    for (int cb = 0; cb < 2; cb++) if ((sig + cb) / b == cb) for (int ct = 0; ct < 2; ct++) if ((sig + ct) / b == ct) {
        g.cb[s] = cb; g.ct[s] = ct; g.td[s] = o[s] ? (sig + ct) % b : 0; goals(s + 1, (sig + ct) % b, (sig + cb) % b, u0, v0); } }
static X x, y; static int m[64], my[64];
static void lev(int s, int B, int T, int B0, int T0) {
    if (s == K) { if (D) { if (B != m[0] || T != m[1]) return; for (int i = 0; i < 2 * D - 2; i++) my[i] = m[i + 2]; my[2 * D - 2] = B0; my[2 * D - 1] = T0; }
        else if (B != B0 || T != T0) return; add(pack(&y, my)); return; }
    int sig = B + T, nb = (sig + x.cb[s]) % b; y.cb[s] = (sig + x.cb[s]) / b;
    for (int i = 0; i < 2; i++) if ((sig + i) / b == x.ct[s]) { int d = (sig + i) % b; y.ct[s] = i; y.td[s] = o[s] ? d : 0; lev(s + 1, nb, o[s] ? x.td[s] : d, B0, T0); } }
static int centre_ok(int d0) {              /* d0 = -1: nothing left; else one digit */
    int a[80], c[80], L = 0; if (d0 >= 0) a[L++] = d0;
    for (int s = 0; s < K; s++) { int cy = x.cb[s];
        for (int i = 0; i < L; i++) { int t = a[i] + a[L - 1 - i] + cy; c[i] = t % b; cy = t / b; }
        if (cy != x.ct[s]) return 0; memcpy(a, c, sizeof(int) * L); if (o[s]) a[L++] = x.td[s]; }
    for (int i = 0; i < D; i++) if (a[i] != m[2 * i] || a[L - 1 - i] != m[2 * i + 1]) return 0;
    return d0 < 0 || a[D] == d0; }
/* search from the current single start state; returns 1 if the centre closes (when want) */
static int explore(S st, int want) { memset(h, 0, hcap * sizeof *h); n = 0; full = 0; add(st);
    for (long long i = 0; i < n && !full; i++) { unpack(q[i], &x, m);
        if (want) for (int d = -1; d < b; d++) if (centre_ok(d)) return 1;
        for (int B = 0; B < b; B++) for (int T = 0; T < b; T++) lev(0, B, T, B, T); }
    return full ? 2 : 0; }
static S gst(int i) { int mm[64]; for (int j = 0; j < D; j++) { mm[2 * j] = G[i].v; mm[2 * j + 1] = G[i].u; } return pack(&G[i].x, mm); }
static void show(int i) { printf("%d|%d cb=", G[i].u, G[i].v); for (int s = 0; s < K; s++) printf("%d", G[i].x.cb[s]); printf(" ct="); for (int s = 0; s < K; s++) printf("%d", G[i].x.ct[s]); }
int main(int c, char **a) {
    b = atoi(a[1]); K = atoi(a[2]); unsigned p = strtoul(a[3], 0, 16); maxst = atoll(a[4]); int all = c > 5;
    for (int s = 0; s < K; s++) TOT += o[s] = p >> s & 1; TOT /= 2;
    for (hcap = 1; hcap < 2 * maxst; hcap *= 2); q = malloc(maxst * sizeof *q); h = calloc(hcap, sizeof *h);
    for (int u = 0; u < b; u++) for (int v = 0; v < b; v++) goals(0, u, v, u, v);
    /* at[d][i]: goal i is reached with d levels of shift already spent on the outside */
    char *at = calloc((TOT + 1) * (long)ng, 1); int unk = 0, fam = 0;
    X z; for (int s = 0; s < K; s++) { z.cb[s] = 0; z.ct[s] = o[s]; z.td[s] = o[s]; }
    D = 0; int r = explore(pack(&z, m), 0); unk |= r == 2; int no = 0;
    for (int i = 0; i < ng; i++) if (find(gst(i))) at[i] = 1, no++;
    printf("base %d K=%d pattern %x shift %d: %d goals; from outside: %lld states%s, %d goals reached\n", b, K, p, TOT, ng, n, r == 2 ? " (CAPPED)" : "", no); fflush(stdout);
    /* links through intermediate segments: leave goal i with shift D, enter goal j */
    for (D = 1; D < TOT; D++) { long long tot = 0; for (int i = 0; i < ng; i++) { int from = 0; for (int d = 0; d < D; d++) from |= at[d * (long)ng + i]; if (!from) continue;
            r = explore(gst(i), 0); unk |= r == 2; tot += n; for (int j = 0; j < ng; j++) if (find(gst(j))) at[D * (long)ng + j] = 1; }
        int e = 0; for (int j = 0; j < ng; j++) e += at[D * (long)ng + j]; printf("  shift %d: %lld states, %d goals\n", D, tot, e); fflush(stdout); }
    D = TOT; int in = 0, tried = 0; long long mx = 0;
    for (int i = 0; i < ng; i++) { int from = 0; for (int d = 0; d < TOT; d++) from |= at[d * (long)ng + i]; if (!from && !all) continue;
        tried++; r = explore(gst(i), 1); if (n > mx) mx = n; if (r == 2) unk = 1;
        if (r) { in += r == 1; printf("  %s from %s goal ", r == 1 ? "CENTRE CLOSES" : "capped", from ? "REACHED" : "unreached"); show(i); printf(" (%lld states)\n", n); if (from && r == 1) fam = 1; } fflush(stdout); }
    printf("  centre tested from %d goals, closes from %d, largest set %lld -> %s\n", tried, in, mx, fam ? "CHAIN FOUND" : unk ? "UNDECIDED" : "EXCLUDED");
}
