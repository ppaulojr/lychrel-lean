/*
 * famdfs — C port of famdfs.py (outside-in search for self-reproducing families
 *          X u^n Y v^n Z, u + v = b-1, that return to themselves after K steps with n+delta).
 *
 *   famdfs <base> <K> <delta> <Wmax> <Qmax> <max_solutions> <node_cap>
 *
 * Output, one line per family (all digits are step-0 digits):
 *   SOL b K delta W V0 u0 | top window T[0..W-1] | bottom window B[0..W-1] |
 *       inner top T[0..h-1] | inner middle (or -) | inner bottom B[0..h-1]
 * Window/inner "bottom" digits are listed from the outside in (least significant first).
 * Logic mirrors famdfs.py, which was checked level-by-level against plain reverse-and-add.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KMAX 16
#define DMAX 512
enum { PAIR = 0, MID = 1, ABSENT = 2 };
#define NONE (-1)

typedef struct { int B[KMAX + 1], T[KMAX + 1], cb[KMAX], ct[KMAX], td[KMAX], st[KMAX + 1]; } Level;

static int b, K, delta, Wmax, Qmax, max_sol, nsol;
static long long nodes, node_cap;
static int o[KMAX], Ocum[KMAX + 1];
static Level win[DMAX], inn[DMAX];
static int nwin;
static int bu[KMAX + 1], bv[KMAX + 1], tdb[KMAX];

static int stop(void) { return nsol >= max_sol || nodes > node_cap; }
static int status_of(int q, int V) {
    int h = V / 2;
    if (q < h) return PAIR;
    if ((V & 1) && q == h) return MID;
    return ABSENT;
}

static void emit(int V0) {
    int h = V0 / 2;
    printf("SOL %d %d %d %d %d %d |", b, K, delta, nwin, V0, bu[0]);
    for (int p = 0; p < nwin; p++) printf(" %d", win[p].T[0]);
    printf(" |");
    for (int p = 0; p < nwin; p++) printf(" %d", win[p].B[0]);
    printf(" |");
    for (int q = 0; q < h; q++) printf(" %d", inn[q].T[0]);
    printf(" |");
    if (V0 & 1) printf(" %d", inn[h].B[0]); else printf(" -");
    printf(" |");
    for (int q = 0; q < h; q++) printf(" %d", inn[q].B[0]);
    printf("\n");
    fflush(stdout);
    nsol++;
}

/* ---- generic level: statuses st[], closure[], inputs (cb_in, ct_req, ptd) ---- */
typedef void (*LevelCB)(Level *L, void *ctx);

static void level_rec(Level *L, int s, const int *st, const int *closure,
                      const int *cb_in, const int *ct_req, const int *ptd,
                      int tB, int tT, LevelCB cb, void *ctx) {
    nodes++;
    if (stop()) return;
    if (s == K) {
        if (st[K] == ABSENT) { if (L->B[K] != NONE) return; }
        else if (tB != NONE && (L->B[K] != tB || L->T[K] != tT)) return;
        cb(L, ctx);
        return;
    }
    int cur = st[s], nxt = st[s + 1];
    if (cur == PAIR) {
        int sig = L->B[s] + L->T[s];
        int tb = sig + cb_in[s], bn = tb % b, cbo = tb / b;
        int lo = 0, hi = 1;
        if (closure && closure[s]) lo = hi = cbo;
        for (int ci = lo; ci <= hi; ci++) {
            int tt = sig + ci, d = tt % b, co = tt / b;
            if (co != ct_req[s]) continue;
            L->B[s + 1] = bn; L->T[s + 1] = o[s] ? ptd[s] : d;
            L->cb[s] = cbo; L->ct[s] = (closure && closure[s]) ? NONE : ci; L->td[s] = d;
            level_rec(L, s + 1, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
        }
    } else if (cur == MID) {
        int m = L->B[s], tb = 2 * m + cb_in[s], nm = tb % b, co = tb / b;
        if (co != ct_req[s]) return;
        L->B[s + 1] = nm; L->T[s + 1] = (nxt == MID) ? nm : ptd[s];
        L->cb[s] = L->ct[s] = L->td[s] = NONE;
        level_rec(L, s + 1, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
    } else {
        if (nxt == MID) { L->B[s + 1] = L->T[s + 1] = ptd[s]; }
        else { L->B[s + 1] = L->T[s + 1] = NONE; }
        L->cb[s] = L->ct[s] = L->td[s] = NONE;
        level_rec(L, s + 1, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
    }
}

static void level_all(const int *st, const int *closure, const int *cb_in, const int *ct_req,
                      const int *ptd, int tB, int tT, LevelCB cb, void *ctx) {
    Level L;
    memcpy(L.st, st, sizeof(int) * (K + 1));
    if (st[0] == PAIR) {
        for (int T0 = 0; T0 < b && !stop(); T0++)
            for (int B0 = 0; B0 < b && !stop(); B0++) {
                L.B[0] = B0; L.T[0] = T0;
                level_rec(&L, 0, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
            }
    } else if (st[0] == MID) {
        for (int m = 0; m < b && !stop(); m++) {
            L.B[0] = L.T[0] = m;
            level_rec(&L, 0, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
        }
    } else {
        L.B[0] = L.T[0] = NONE;
        level_rec(&L, 0, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
    }
}

/* ---- inner region ---- */
static void inner(int q, int V0, const int *cb_in, const int *ct_req, const int *ptd);

typedef struct { int q, V0; } InnerCtx;
static int blocklike(const Level *L) {
    for (int s = 0; s <= K; s++) if (L->st[s] != PAIR || L->B[s] != bv[s] || L->T[s] != bu[s]) return 0;
    return 1;
}
static void inner_cb(Level *L, void *vctx) {
    InnerCtx *c = vctx;
    if (c->q == 0 && blocklike(L)) return;
    inn[c->q] = *L;
    inner(c->q + 1, c->V0, inn[c->q].cb, inn[c->q].ct, inn[c->q].td);
}

static void inner(int q, int V0, const int *cb_in, const int *ct_req, const int *ptd) {
    if (stop() || q >= DMAX) return;
    int st[KMAX + 1], closure[KMAX], *cl = NULL;
    if (V0 < 0) {
        inner(q, 2 * q + 1, cb_in, ct_req, ptd);
        inner(q, 2 * q + 2, cb_in, ct_req, ptd);
        if (q + 1 >= Qmax) return;
        for (int s = 0; s <= K; s++) st[s] = PAIR;
    } else {
        int Vs[KMAX + 1];
        for (int s = 0; s <= K; s++) Vs[s] = V0 + Ocum[s];
        if (q >= Vs[K] / 2 + (Vs[K] & 1)) { emit(V0); return; }
        for (int s = 0; s <= K; s++) st[s] = status_of(q, Vs[s]);
        for (int s = 0; s < K; s++) closure[s] = (Vs[s] % 2 == 0 && q == Vs[s] / 2 - 1);
        cl = closure;
    }
    int tB, tT;
    if (q < delta) { tB = bv[0]; tT = bu[0]; }
    else { tB = inn[q - delta].B[0]; tT = inn[q - delta].T[0]; }
    InnerCtx c = { q, V0 };
    level_all(st, cl, cb_in, ct_req, ptd, tB, tT, inner_cb, &c);
}

/* ---- blocks ---- */
static void try_block(void) {
    Level *last = &win[nwin - 1];
    {   /* last window level complementary for every step -> the block could start earlier */
        int all = 1;
        for (int s = 0; s <= K; s++) if (last->B[s] + last->T[s] != b - 1 || (last->B[s] != 0 && last->B[s] != b - 1)) all = 0;
        if (all && nwin > 1) return;
    }
    for (int pass = 0; pass < 2 && !stop(); pass++) {
        int u0 = pass ? 0 : b - 1, ok = 1;
        bu[0] = u0; bv[0] = b - 1 - u0;
        for (int s = 0; s < K; s++) {
            int cb = last->cb[s], ct = last->ct[s];
            if (cb == ct) { ok = 0; break; }
            int un = (b - 1 + ct) % b, vn = (b - 1 + cb) % b;
            if (o[s] && last->td[s] != un) { ok = 0; break; }
            bu[s + 1] = un; bv[s + 1] = vn; tdb[s] = un;
        }
        if (!ok || bu[K] != bu[0]) continue;
        int cbx[KMAX], ctx[KMAX];
        memcpy(cbx, last->cb, sizeof cbx); memcpy(ctx, last->ct, sizeof ctx);
        inner(0, -1, cbx, ctx, tdb);
    }
}

/* ---- window levels ---- */
static void window(void);
static void window_cb(Level *L, void *ctx) {
    (void)ctx;
    if (L->B[K] != L->B[0] || L->T[K] != L->T[0]) return;
    win[nwin++] = *L;
    window();
    nwin--;
}
static void window(void) {
    if (stop()) return;
    try_block();
    if (nwin >= Wmax || stop()) return;
    int st[KMAX + 1];
    for (int s = 0; s <= K; s++) st[s] = PAIR;
    Level *last = &win[nwin - 1];
    int cbx[KMAX], ctx[KMAX], tdx[KMAX];
    memcpy(cbx, last->cb, sizeof cbx); memcpy(ctx, last->ct, sizeof ctx); memcpy(tdx, last->td, sizeof tdx);
    level_all(st, NULL, cbx, ctx, tdx, NONE, NONE, window_cb, NULL);
}

/* ---- level 0 ---- */
static Level L0;
static void level0_rec(int s) {
    nodes++;
    if (stop()) return;
    if (s == K) {
        int sum = 0;
        for (int i = 0; i < K; i++) sum += o[i];
        if (L0.B[K] != L0.B[0] || L0.T[K] != L0.T[0] || sum != 2 * delta) return;
        Ocum[0] = 0;
        for (int i = 0; i < K; i++) Ocum[i + 1] = Ocum[i] + o[i];
        win[0] = L0; nwin = 1;
        window();
        return;
    }
    int sig = L0.B[s] + L0.T[s], bn = sig % b, cbo = sig / b;
    for (int ci = 0; ci <= 1; ci++) {
        int tt = sig + ci, d = tt % b, co = tt / b, tn = co ? 1 : d;
        if (tn == 0) continue;
        L0.B[s + 1] = bn; L0.T[s + 1] = tn; L0.cb[s] = cbo; L0.ct[s] = ci; L0.td[s] = d; o[s] = co;
        level0_rec(s + 1);
    }
}

int main(int argc, char **argv) {
    if (argc < 8) { fprintf(stderr, "usage: famdfs b K delta Wmax Qmax max_sol node_cap\n"); return 1; }
    b = atoi(argv[1]); K = atoi(argv[2]); delta = atoi(argv[3]);
    Wmax = atoi(argv[4]); Qmax = atoi(argv[5]); max_sol = atoi(argv[6]); node_cap = atoll(argv[7]);
    if (K > KMAX || Wmax >= DMAX || Qmax >= DMAX) { fprintf(stderr, "limits\n"); return 1; }
    for (int i = 0; i <= KMAX; i++) L0.st[i] = PAIR;
    for (int T0 = 1; T0 < b && !stop(); T0++)
        for (int B0 = 0; B0 < b && !stop(); B0++) {
            L0.B[0] = B0; L0.T[0] = T0;
            level0_rec(0);
        }
    fprintf(stderr, "base %d K=%d delta=%d: %d solution(s), %lld nodes%s\n", b, K, delta, nsol, nodes,
            nodes > node_cap ? " (node cap hit)" : "");
    return 0;
}
