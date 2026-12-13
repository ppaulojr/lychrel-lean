/*
 * famdfs2 — generalised outside-in search for self-reproducing reverse-and-add families.
 *
 * Shape (most significant first), with P = number of block pairs:
 *
 *     S0  B1  S1  B2  ...  BP  SP  BP'  ...  S1'  B1'  S0'
 *
 * Si/Si' are explicit segments paired with each other (SP is the self-paired centre),
 * Bj/Bj' is a pair of single-digit blocks of length delta_j * n at mirrored positions.
 * Compared with famdfs.c:
 *   - block digits are arbitrary; a block level only has to be a *carry fixed point*
 *     (the carry it receives equals the carry it passes on, on both chains, at every step);
 *     u + v = b-1 is the special case that passes any carry;
 *   - several nested block pairs, each growing by its own delta_j per lap;
 *   - non-palindromicity is no longer automatic and is checked step by step;
 *   - branches still alive at the depth limits are counted ("cuts"). If a run ends with
 *     cuts = 0 and the node cap was not hit, the class was searched exhaustively for numbers
 *     of every size.
 *
 *   famdfs2 <base> <K> <dmax> <Pmax> <Wmax> <Qmax> <max_solutions> <node_cap>
 *
 * Output: SOL2 b K | piece | piece | ...   (msb first; L:d,d,..  literal,  B:d:delta  block)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KMAX 16
#define DMAX 600
#define PM 8
enum { PAIR = 0, MID = 1, ABSENT = 2 };
#define NONE (-1)

typedef struct { int B[KMAX + 1], T[KMAX + 1], cb[KMAX], ct[KMAX], td[KMAX], st[KMAX + 1]; } Level;
typedef struct { int u[KMAX + 1], v[KMAX + 1], tdb[KMAX], cb[KMAX], ct[KMAX], delta; } Block;

static int b, K, dmax, Pmax, Wmax, Qmax, max_sol, nsol;
static long long nodes, node_cap, cuts;
static int o[KMAX], Ocum[KMAX + 1], Osum;
static Level *win, inn[DMAX];
static int WCAP;
static int nwin, maxw, maxq;
static Block blk[PM];
static int nblk, segstart[PM + 2], shiftv[PM + 2];

static int stop(void) { return nsol >= max_sol || nodes > node_cap; }
static int status_of(int q, int V) {
    int h = V / 2;
    if (q < h) return PAIR;
    if ((V & 1) && q == h) return MID;
    return ABSENT;
}
static int sumdelta(void) { int s = 0; for (int j = 0; j < nblk; j++) s += blk[j].delta; return s; }

/* ---------------- emit ---------------- */
static void emit(int V0, int qend) {
    /* non-palindrome check: every step needs an unequal pair somewhere */
    int segP = segstart[nblk], h = V0 / 2;
    for (int s = 0; s < K; s++) {
        int asym = 0;
        for (int p = 0; p < nwin && !asym; p++) if (win[p].B[s] != win[p].T[s]) asym = 1;
        for (int j = 0; j < nblk && !asym; j++) if (blk[j].u[s] != blk[j].v[s]) asym = 1;
        for (int q = 0; q < qend && !asym; q++) {
            if (inn[q].st[s] == PAIR && inn[q].B[s] != NONE && inn[q].B[s] != inn[q].T[s]) asym = 1;
        }
        if (!asym) return;
    }
    printf("SOL2 %d %d |", b, K);
    /* top half */
    printf(" L:");
    for (int p = 0; p < nwin; p++) printf("%s%d", p ? "," : "", win[p].T[0]);
    for (int j = 0; j < nblk; j++) {
        printf(" | B:%d:%d |", blk[j].u[0], blk[j].delta);
        int a = segstart[j + 1], e = (j + 1 < nblk) ? segstart[j + 2] : segP + h;
        printf(" L:");
        int first = 1;
        for (int q = a; q < e; q++) { printf("%s%d", first ? "" : ",", inn[q].T[0]); first = 0; }
        if (j + 1 == nblk) {
            if (V0 & 1) { printf("%s%d", first ? "" : ",", inn[segP + h].B[0]); first = 0; }
            for (int q = segP + h - 1; q >= segP; q--) { printf("%s%d", first ? "" : ",", inn[q].B[0]); first = 0; }
        }
    }
    /* bottom half, from the centre outwards */
    for (int j = nblk - 1; j >= 0; j--) {
        printf(" | B:%d:%d |", blk[j].v[0], blk[j].delta);
        printf(" L:");
        int first = 1;
        if (j == 0) {
            for (int p = nwin - 1; p >= 0; p--) { printf("%s%d", first ? "" : ",", win[p].B[0]); first = 0; }
        } else {
            for (int q = segstart[j + 1] - 1; q >= segstart[j]; q--) { printf("%s%d", first ? "" : ",", inn[q].B[0]); first = 0; }
        }
    }
    printf("\n");
    fflush(stdout);
    nsol++;
}

/* ---------------- generic level enumeration (as in famdfs.c) ---------------- */
typedef void (*LevelCB)(Level *L, void *ctx);
static int probe_only, probe_hit;

static void level_rec(Level *L, int s, const int *st, const int *closure,
                      const int *cb_in, const int *ct_req, const int *ptd,
                      int tB, int tT, LevelCB cb, void *ctx) {
    nodes++;
    if (stop() || (probe_only && probe_hit)) return;
    if (s == K) {
        if (st[K] == ABSENT) { if (L->B[K] != NONE) return; }
        else if (tB != NONE && (L->B[K] != tB || L->T[K] != tT)) return;
        if (probe_only) { probe_hit = 1; return; }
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
                if (probe_only && probe_hit) return;
            }
    } else if (st[0] == MID) {
        for (int m = 0; m < b && !stop(); m++) {
            L.B[0] = L.T[0] = m;
            level_rec(&L, 0, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
            if (probe_only && probe_hit) return;
        }
    } else {
        L.B[0] = L.T[0] = NONE;
        level_rec(&L, 0, st, closure, cb_in, ct_req, ptd, tB, tT, cb, ctx);
    }
}

/* is there at least one valid next level? (used to decide whether a depth limit cut anything) */
static int has_child(const int *st, const int *cb_in, const int *ct_req, const int *ptd, int tB, int tT) {
    probe_only = 1; probe_hit = 0;
    level_all(st, NULL, cb_in, ct_req, ptd, tB, tT, NULL, NULL);
    probe_only = 0;
    return probe_hit;
}

/* ---------------- inner segments ---------------- */
static void inner(int q, int V0, const int *cb_in, const int *ct_req, const int *ptd);
static void insert_block(const Level *prev, int q, int is_window);

typedef struct { int q, V0; } InnerCtx;
static int same_as_block(const Level *L, const Block *B) {
    for (int s = 0; s <= K; s++) if (L->st[s] != PAIR || L->B[s] != B->v[s] || L->T[s] != B->u[s]) return 0;
    return 1;
}
static void inner_cb(Level *L, void *vctx) {
    InnerCtx *c = vctx;
    int j = nblk, r = c->q - segstart[j];
    if (r == 0 && same_as_block(L, &blk[j - 1])) return;   /* canonical: block would be longer */
    inn[c->q] = *L;
    inner(c->q + 1, c->V0, inn[c->q].cb, inn[c->q].ct, inn[c->q].td);
}

static void inner(int q, int V0, const int *cb_in, const int *ct_req, const int *ptd) {
    if (stop() || q >= DMAX - 2) return;
    int j = nblk, r = q - segstart[j], sh = shiftv[j];
    int st[KMAX + 1], closure[KMAX], *cl = NULL;
    int tB, tT;
    if (r < sh) { tB = blk[j - 1].v[0]; tT = blk[j - 1].u[0]; }
    else { tB = inn[segstart[j] + r - sh].B[0]; tT = inn[segstart[j] + r - sh].T[0]; }
    if (V0 < 0) {
        if (q > maxq) maxq = q;
        /* another block pair before this level */
        if (r >= 1 && r >= sh && nblk < Pmax) insert_block(&inn[q - 1], q, 0);
        /* close the centre here (all blocks placed: total growth must match the overflows) */
        if (2 * sumdelta() == Osum) {
            inner(q, 2 * r + 1, cb_in, ct_req, ptd);
            inner(q, 2 * r + 2, cb_in, ct_req, ptd);
        }
        for (int s = 0; s <= K; s++) st[s] = PAIR;
        if (q + 1 >= Qmax) {
            if (has_child(st, cb_in, ct_req, ptd, tB, tT)) cuts++;
            return;
        }
    } else {
        int Vs[KMAX + 1];
        for (int s = 0; s <= K; s++) Vs[s] = V0 + Ocum[s];
        if (r >= Vs[K] / 2 + (Vs[K] & 1)) { emit(V0, q); return; }
        for (int s = 0; s <= K; s++) st[s] = status_of(r, Vs[s]);
        for (int s = 0; s < K; s++) closure[s] = (Vs[s] % 2 == 0 && r == Vs[s] / 2 - 1);
        cl = closure;
        if (st[K] == ABSENT) tB = tT = NONE;
    }
    InnerCtx c = { q, V0 };
    level_all(st, cl, cb_in, ct_req, ptd, tB, tT, inner_cb, &c);
}

/* ---------------- blocks ---------------- */
static void insert_block(const Level *prev, int q, int is_window) {
    int j = nblk, sh = shiftv[j];
    for (int u0 = 0; u0 < b && !stop(); u0++)
        for (int v0 = 0; v0 < b && !stop(); v0++) {
            /* the last `sh` levels of the current segment must show this block's digits at step 0 */
            int ok = 1;
            for (int i = 1; i <= sh && ok; i++) {
                const Level *L = &inn[q - i];
                if (q - i < segstart[j] || L->B[0] != v0 || L->T[0] != u0) ok = 0;
            }
            if (!ok) continue;
            Block B; B.u[0] = u0; B.v[0] = v0;
            for (int s = 0; s < K && ok; s++) {
                int cb = prev->cb[s], ct = prev->ct[s], sig = B.u[s] + B.v[s];
                if ((sig + cb) / b != cb || (sig + ct) / b != ct) { ok = 0; break; }   /* carry fixed point */
                int un = (sig + ct) % b, vn = (sig + cb) % b;
                if (o[s] && prev->td[s] != un) { ok = 0; break; }                     /* slid digit fits */
                B.u[s + 1] = un; B.v[s + 1] = vn; B.tdb[s] = un; B.cb[s] = cb; B.ct[s] = ct;
            }
            if (!ok || B.u[K] != u0 || B.v[K] != v0) continue;
            /* canonical: the previous level must not itself be a copy of the block */
            /* (inner segments only: in the window this would make the subtree depend on the
               previous level's digits, which the memo key deliberately leaves out) */
            if (!is_window && same_as_block(prev, &B)) continue;
            for (int d = 1; d <= dmax && !stop(); d++) {
                if (2 * (sumdelta() + d) > Osum) break;
                B.delta = d;
                blk[nblk] = B;
                shiftv[nblk + 1] = sh + d;
                segstart[nblk + 1] = q;
                nblk++;
                inner(q, -1, blk[nblk - 1].cb, blk[nblk - 1].ct, blk[nblk - 1].tdb);
                nblk--;
            }
        }
}


/* ---------------- window-state memo (loop removal + dead states) ----------------
 * The subtree below a window level depends only on: that level's carries/top digits
 * passed on, its digits (canonical checks), the window asymmetry mask, nwin == 1, and the
 * overflow pattern o[]. Two 64-bit hashes make an accidental merge of different states
 * astronomically unlikely (~2^-100 per pair).                                            */
#define MEMO_BITS 27
static unsigned long long *memo1, *memo2;
static long long memo_n, memo_skips;
static int *maskw;
static unsigned long long mix(unsigned long long h, unsigned long long x) {
    h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    h *= 0xff51afd7ed558ccdULL; h ^= h >> 33; return h;
}
static void wkey(const Level *L, int mask, int first, unsigned long long *k1, unsigned long long *k2) {
    unsigned long long a = 1469598103934665603ULL, c = 0x84222325cbf29ce4ULL;
    int v[8 * KMAX + 16], n = 0;
    /* only what the subtree reads: carries on both chains, and the top digit at the steps
       where it slides into the next level (o[s] = 1) */
    for (int s = 0; s < K; s++) { v[n++] = L->cb[s]; v[n++] = L->ct[s]; v[n++] = o[s] ? L->td[s] : -1; v[n++] = o[s]; }
    v[n++] = mask; v[n++] = first; v[n++] = Osum;
    for (int i = 0; i < n; i++) { a = mix(a, (unsigned long long)(v[i] + 7)); c = mix(c ^ 0x5bd1e995ULL, (unsigned long long)(v[i] * 31 + 11)); }
    *k1 = a | 1; *k2 = c;
}
static int memo_has(unsigned long long k1, unsigned long long k2) {
    unsigned long long m = (1ULL << MEMO_BITS) - 1, i = k1 & m;
    while (memo1[i]) { if (memo1[i] == k1 && memo2[i] == k2) return 1; i = (i + 1) & m; }
    return 0;
}
static int memo_full;
static void memo_add(unsigned long long k1, unsigned long long k2) {
    if (memo_n > (long long)(0.7 * (1ULL << MEMO_BITS))) { memo_full = 1; return; }  /* full: stop memoising */
    unsigned long long m = (1ULL << MEMO_BITS) - 1, i = k1 & m;
    while (memo1[i]) { if (memo1[i] == k1 && memo2[i] == k2) return; i = (i + 1) & m; }
    memo1[i] = k1; memo2[i] = k2; memo_n++;
}

/* ---------------- window ---------------- */
static void window(void);
static void window_cb(Level *L, void *ctx) {
    (void)ctx;
    if (L->B[K] != L->B[0] || L->T[K] != L->T[0]) return;
    int m = maskw[nwin - 1];
    for (int s = 0; s < K; s++) if (L->B[s] != L->T[s]) m |= 1 << s;
    maskw[nwin] = m;
    win[nwin++] = *L;
    window();
    nwin--;
}
static void window_body(void);
static void window(void) {
    if (stop()) return;
    unsigned long long k1, k2;
    wkey(&win[nwin - 1], maskw[nwin - 1], nwin == 1, &k1, &k2);
    /* visited-once: the subtree depends only on the key, so a state already entered (on this
       path or any earlier one) has been or is being explored in full */
    if (memo_has(k1, k2)) { memo_skips++; return; }
    memo_add(k1, k2);
    window_body();
}
static void window_body(void) {
    if (nwin > maxw) maxw = nwin;
    insert_block(&win[nwin - 1], 0, 1);
    if (stop()) return;
    int st[KMAX + 1];
    for (int s = 0; s <= K; s++) st[s] = PAIR;
    Level *last = &win[nwin - 1];
    int cbx[KMAX], ctx[KMAX], tdx[KMAX];
    memcpy(cbx, last->cb, sizeof cbx); memcpy(ctx, last->ct, sizeof ctx); memcpy(tdx, last->td, sizeof tdx);
    if (nwin >= Wmax) {
        /* would a window level with the cycle property exist? (target = its own step-0 digits,
           which we cannot fix in advance; probe all and test the cycle in the callback) */
        probe_only = 0;
        int found = 0;
        Level L; memcpy(L.st, st, sizeof st);
        for (int T0 = 0; T0 < b && !found; T0++)
            for (int B0 = 0; B0 < b && !found; B0++) {
                probe_only = 1; probe_hit = 0;
                L.B[0] = B0; L.T[0] = T0;
                level_rec(&L, 0, st, NULL, cbx, ctx, tdx, B0, T0, NULL, NULL);
                probe_only = 0;
                if (probe_hit) found = 1;
            }
        if (found) {
            cuts++;
            if (getenv("DUMPCUT") && cuts <= 3) {
                fprintf(stderr, "CUT top:");
                for (int p = 0; p < nwin; p++) fprintf(stderr, "%d", win[p].T[0]);
                fprintf(stderr, "\nCUT bot:");
                for (int p = 0; p < nwin; p++) fprintf(stderr, "%d", win[p].B[0]);
                fprintf(stderr, "\nCUT o:");
                for (int i = 0; i < K; i++) fprintf(stderr, "%d", o[i]);
                fprintf(stderr, "\n");
            }
        }
        return;
    }
    level_all(st, NULL, cbx, ctx, tdx, NONE, NONE, window_cb, NULL);
}

/* ---------------- level 0 ---------------- */
static Level L0;
static void level0_rec(int s) {
    nodes++;
    if (stop()) return;
    if (s == K) {
        int sum = 0;
        for (int i = 0; i < K; i++) sum += o[i];
        if (L0.B[K] != L0.B[0] || L0.T[K] != L0.T[0]) return;
        if (sum == 0 || sum % 2 || sum > 2 * Pmax * dmax) return;
        Osum = sum; Ocum[0] = 0;
        for (int i = 0; i < K; i++) Ocum[i + 1] = Ocum[i] + o[i];
        win[0] = L0; nwin = 1; nblk = 0; shiftv[0] = 0;
        { int m = 0; for (int i = 0; i < K; i++) if (L0.B[i] != L0.T[i]) m |= 1 << i; maskw[0] = m; }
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
    if (argc < 9) { fprintf(stderr, "usage: famdfs2 b K dmax Pmax Wmax Qmax max_sol node_cap\n"); return 1; }
    b = atoi(argv[1]); K = atoi(argv[2]); dmax = atoi(argv[3]); Pmax = atoi(argv[4]);
    Wmax = atoi(argv[5]); Qmax = atoi(argv[6]); max_sol = atoi(argv[7]); node_cap = atoll(argv[8]);
    if (K > KMAX || Qmax >= DMAX - 2 || Pmax > PM) { fprintf(stderr, "limits\n"); return 1; }
    WCAP = Wmax + 4; win = calloc(WCAP, sizeof(Level)); maskw = calloc(WCAP, sizeof(int));
    for (int i = 0; i <= KMAX; i++) L0.st[i] = PAIR;
    memo1 = calloc(1ULL << MEMO_BITS, 8); memo2 = calloc(1ULL << MEMO_BITS, 8);
    for (int T0 = 1; T0 < b && !stop(); T0++)
        for (int B0 = 0; B0 < b && !stop(); B0++) {
            L0.B[0] = B0; L0.T[0] = T0;
            level0_rec(0);
        }
    fprintf(stderr, "base %d K=%d dmax=%d Pmax=%d W<=%d Q<=%d: %d solution(s), %lld nodes, maxW=%d maxQ=%d, cuts=%lld, states=%lld skips=%lld%s%s\n",
            b, K, dmax, Pmax, Wmax, Qmax, nsol, nodes, maxw, maxq, cuts, memo_n, memo_skips, memo_full ? ", MEMO FULL" : "", nodes > node_cap ? ", NODE CAP HIT" : "");
    return 0;
}
