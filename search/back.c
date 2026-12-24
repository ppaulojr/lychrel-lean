/*
 * back -- backward search for self-reproducing reverse-and-add families.
 *
 * Same level model as famdfs3.c. The interface between a digit pair and the next one inwards is
 *     X = ( cb[s], ct[s] for every step s ;  td[s] for the steps with o[s] = 1 )
 * (carry up from the bottom digit, carry into the top digit, top digit that slides inwards).
 * Everything is cyclic in s, since a digit pair outside the first block returns to itself
 * after K steps.
 *
 *   start S0 : what the outside of the number imposes: cb = 0, ct = o, td = 1.
 *   goals    : interfaces at which SOME single-digit block pair fits (carry fixed points).
 *
 * A family needs a chain of digit pairs from S0 to a goal. This program computes all interfaces
 * from which a goal can be reached, going backwards. If that set is finite, is computed in full
 * and does not contain S0, there is NO family with this overflow pattern: whatever the number of
 * block pairs, their growth per lap, or the length of the fixed parts.
 *
 * The step s -> s+r is a symmetry whenever the overflow pattern o is invariant under it (the
 * level equations, S0 and the goals are all cyclic), so one interface per orbit is stored. For
 * the same reason only one pattern per rotation class is run. States are stored exactly.
 *
 * Window filter. For w consecutive steps, forget the rest of the cycle and compute, forwards from
 * S0, every w-step piece of interface that can occur (a superset of the truth, since the cyclic
 * condition is dropped). Every interface on a chain from S0 has only such pieces, so interfaces
 * with any other piece are dropped. This loses no family. (environment WIN=w, 0 = off)
 *
 *   back <base> <K> <max_states> [hex pattern]      (no pattern: all classes, even overflow count)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#ifdef NARROW            /* states of at most 64 bits: half the memory */
typedef unsigned long long S;
#else
typedef unsigned __int128 S;
#endif
static int b, K, o[32], DB, no, idx[32];
static long long maxst, n, cap, hcap, edges; static S *q; static unsigned *h;  /* h: index+1 */
static int rots[32], nrot; static S S0; static int hit;
typedef struct { int cb[32], ct[32], td[32]; } X;
static S pack(const X *x, int r) {
    S k = 0;
    for (int i = 0; i < K; i++) { int s = i + r; if (s >= K) s -= K;
        k = (k << 2) | (x->cb[s] << 1) | x->ct[s]; if (o[s]) k = (k << DB) | x->td[s]; }
    return k;
}
static S canon(const X *x) { S m = pack(x, 0); for (int i = 1; i < nrot; i++) { S t = pack(x, rots[i]); if (t < m) m = t; } return m; }
static void unpack(S k, X *x) {
    for (int s = K - 1; s >= 0; s--) { if (o[s]) { x->td[s] = (int)(k & ((1 << DB) - 1)); k >>= DB; }
        x->ct[s] = k & 1; x->cb[s] = (k >> 1) & 1; k >>= 2; }
}
static unsigned long long hs(S k) { unsigned long long a = (unsigned long long)k * 0x9e3779b97f4a7c15ULL ^ (unsigned long long)(k >> (sizeof(S) * 4) >> (sizeof(S) * 4)) * 0xff51afd7ed558ccdULL;
    a ^= a >> 32; a *= 0xc4ceb9fe1a85ec53ULL; return a ^ (a >> 29); }
static void add(S k) {
    if (k == S0) hit = 1;
    unsigned long long i = hs(k) & (hcap - 1);
    while (h[i]) { if (q[h[i] - 1] == k) return; i = (i + 1) & (hcap - 1); }
    if (n == cap) { puts("state limit"); exit(1); }
    q[n++] = k; h[i] = n;
    if (n * 10 > hcap * 8) { hcap *= 2; free(h); h = calloc(hcap, sizeof *h); if (!h) { puts("OOM"); exit(1); }
        for (long long j = 0; j < n; j++) { i = hs(q[j]) & (hcap - 1); while (h[i]) i = (i + 1) & (hcap - 1); h[i] = j + 1; } }
}
/* ---- window filter ---- */
static int w = 5; static unsigned char *W[32]; static unsigned char *own[32]; static int nown;
static int wo[32], wcb[32], wct[32], wtd[32], oc[32], oi[32], ot[32]; static unsigned char *wv; static unsigned *wq; static long long wn;
static void wadd(void) { long long k = 0; for (int s = 0; s < w; s++) { k = k * 4 + oc[s] * 2 + oi[s]; if (wo[s]) k = k * b + ot[s]; }
    if (!wv[k]) { wv[k] = 1; wq[wn++] = k; } }
static void wrec(int s, int B, int T) {
    if (s == w) { wadd(); return; }
    int g = B + T; oc[s] = (g + wcb[s]) / b;
    for (int i = 0; i < 2; i++) if ((g + i) / b == wct[s]) { oi[s] = i; ot[s] = (g + i) % b;
        wrec(s + 1, (g + wcb[s]) % b, wo[s] ? wtd[s] : (g + i) % b); }
}
static void windows(void) {
    while (nown) free(own[--nown]);
    if (!w) return;
    for (int f = 0; f < K; f++) {
        int same = -1;
        for (int e = 0; e < f && same < 0; e++) { int ok = 1; for (int s = 0; s < w; s++) if (o[(e + s) % K] != o[(f + s) % K]) ok = 0; if (ok) same = e; }
        if (same >= 0) { W[f] = W[same]; continue; }
        long long t = 1; for (int s = 0; s < w; s++) { wo[s] = o[(f + s) % K]; t *= 4 * (wo[s] ? b : 1); }
        wv = calloc(t, 1); wq = malloc(t * 4); wn = 0; if (!wv || !wq) { puts("OOM"); exit(1); }
        for (int s = 0; s < w; s++) { oc[s] = 0; oi[s] = wo[s]; ot[s] = 1; } wadd();
        for (long long i = 0; i < wn; i++) { long long k = wq[i];
            for (int s = w - 1; s >= 0; s--) { if (wo[s]) { wtd[s] = k % b; k /= b; } wct[s] = k & 1; wcb[s] = k >> 1 & 1; k >>= 2; }
            for (int B = 0; B < b; B++) for (int T = 0; T < b; T++) wrec(0, B, T); }
        free(wq); W[f] = own[nown++] = wv;
    }
}
/* is the piece of y that ends at step e (cyclically) possible? */
static inline int piece(const X *y, int e) {
    int f = e - w + 1; if (f < 0) f += K; long long k = 0;
    for (int i = 0, s = f; i < w; i++) { k = k * 4 + y->cb[s] * 2 + y->ct[s]; if (o[s]) k = k * b + y->td[s]; if (++s == K) s = 0; }
    return W[f][k];
}
static int wrap_ok(const X *y) { if (w) for (int e = 0; e < w - 1; e++) if (!piece(y, e)) return 0; return 1; }
static X g;
static void goals(int s, int u, int v, int u0, int v0) {
    if (s == K) { if (u == u0 && v == v0) { if (w) for (int e = 0; e < K; e++) if (!piece(&g, e)) return; add(canon(&g)); } return; }
    int sig = u + v;
    for (int cb = 0; cb < 2; cb++) if ((sig + cb) / b == cb)
        for (int ct = 0; ct < 2; ct++) if ((sig + ct) / b == ct) {
            g.cb[s] = cb; g.ct[s] = ct; g.td[s] = (sig + ct) % b;
            goals(s + 1, (sig + ct) % b, (sig + cb) % b, u0, v0);
        }
}
/* predecessors: X = what this level passes inwards; P = what it received from outside */
static X x, p;
static void pred(int s, int B, int T, int B0, int T0) {
    edges++;
    if (s == K) { if (B == B0 && T == T0 && wrap_ok(&p)) add(canon(&p)); return; }
    int sig = B + T, raw = sig + x.ct[s], d = raw % b;
    if (o[s] && d != x.td[s]) return;
    p.ct[s] = raw / b;
    for (int c = 0; c < 2; c++) if ((sig + c) / b == x.cb[s]) {
        p.cb[s] = c; int nb = (sig + c) % b;
        if (o[s]) for (int t = 0; t < b; t++) { p.td[s] = t; if (w && s >= w - 1 && !piece(&p, s)) continue; pred(s + 1, nb, t, B0, T0); }
        else if (!w || s < w - 1 || piece(&p, s)) pred(s + 1, nb, d, B0, T0);
    }
}
static int run(unsigned pat, int verbose) {
    for (int s = 0; s < K; s++) o[s] = pat >> s & 1;
    nrot = 0;
    for (int r = 0; r < K; r++) { int ok = 1; for (int s = 0; s < K; s++) if (o[s] != o[(s + r) % K]) ok = 0; if (ok) rots[nrot++] = r; }
    windows();
    memset(h, 0, hcap * sizeof *h); n = 0; hit = 0; edges = 0;
    X z; for (int s = 0; s < K; s++) { z.cb[s] = 0; z.ct[s] = o[s]; z.td[s] = 1; } S0 = pack(&z, 0);
    for (int u = 0; u < b; u++) for (int v = 0; v < b; v++) goals(0, u, v, u, v);
    long long ng = n, i = 0, nxt = 1 << 20;
    for (; i < n && !hit && n < maxst; i++) {
        unpack(q[i], &x);
        for (int B = 0; B < b; B++) for (int T = 0; T < b; T++) pred(0, B, T, B, T);
        if (verbose && i >= nxt) { fprintf(stderr, "  done %lld of %lld\n", i, n); nxt += nxt < (1 << 24) ? nxt : (1 << 24); }
    }
    int r = hit ? 1 : i < n ? 2 : 0;
    if (verbose || r) printf("b=%d K=%d pat=%x sym=%d goals=%lld states=%lld edges=%lld %s\n", b, K, pat, nrot, ng, n, edges,
        r == 1 ? "REACHABLE" : r == 2 ? "CAPPED" : "EXCLUDED"), fflush(stdout);
    return r;
}
int main(int c, char **a) {
    b = atoi(a[1]); K = atoi(a[2]); maxst = atoll(a[3]); for (DB = 1; (1 << DB) < b; DB++);
    cap = maxst + (1 << 26); hcap = 1 << 21;
    q = mmap(0, cap * sizeof(S), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0); if (q == MAP_FAILED) return 1; h = calloc(hcap, sizeof *h);
    if (getenv("WIN")) w = atoi(getenv("WIN")); if (w > K) w = K; if (K > 31) return 1;
    if (c > 4) { unsigned t = strtoul(a[4], 0, 16);
        if (2 * K + __builtin_popcount(t) * DB > 8 * (int)sizeof(S)) { puts("state too wide"); return 1; }
        return run(t, 1); }
    long long cl = 0, tot[3] = {0}, mx = 0;
    for (unsigned t = 1; t < 1u << K; t++) {
        int w = __builtin_popcount(t); if (w & 1) continue;
        if (2 * K + w * DB > 8 * (int)sizeof(S)) { puts("state too wide"); return 1; }
        int rep = 1; for (int r = 1; r < K; r++) if (((t >> r | t << (K - r)) & ((1u << K) - 1)) < t) { rep = 0; break; }
        if (!rep) continue;
        cl++; tot[run(t, 0)]++; if (n > mx) mx = n;
    }
    printf("base %d K=%d: %lld classes, excluded %lld, reachable %lld, capped %lld, largest set %lld\n", b, K, cl, tot[0], tot[1], tot[2], mx);
}
