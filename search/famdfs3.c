/*
 * famdfs3 — parallel, resumable version of famdfs2: generalised outside-in search for self-reproducing reverse-and-add families.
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
 *   famdfs3 <base> <K> <dmax> <Pmax> <Wmax> <Qmax> <max_solutions> <node_cap> <memo_bits> <workers> <prefix>
 *
 * famdfs3 splits the search by overflow pattern o[] (which steps carry out of the top digit).
 * The window-state key contains o[] in full, so states of different patterns never meet:
 * running the patterns as independent jobs explores exactly the same tree as famdfs2.
 * Workers (forked processes) take jobs from a shared counter. Each finished job appends one
 * line to <prefix>.jobs; a restart skips the jobs already listed there (resume after a crash
 * or a spot-instance stop). Solutions go to <prefix>.sol.<worker>.
 *   memo_bits : each worker's memo has 2^memo_bits slots of 16 bytes (30 -> 16 GiB).
 *   node_cap  : per job.  max_solutions : per job.
 *   FAMDFS_SHARD=i/n (optional) : this machine runs only jobs with index % n == i.
 *   FAMDFS_ONLY=<hex pattern> (optional) : run just that overflow pattern.
 *   FAMDFS_PROGRESS=<seconds> (optional) : progress lines on stderr for long jobs.
 * Exhaustive = every job listed, all with cuts=0 and nodecap=0.
 *
 * Output: SOL2 b K | piece | piece | ...   (msb first; L:d,d,..  literal,  B:d:delta  block)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>

#define KMAX 24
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
static int MEMO_BITS = 26;
static unsigned target_o;   /* famdfs3: the overflow pattern of the current job */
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
static long long wcalls; static time_t t_start, t_last; static int prog_every;
static void progress(void) {
    time_t now = time(NULL);
    if (now - t_last < prog_every) return;
    t_last = now;
    fprintf(stderr, "PROGRESS job %x: %lld nodes, %lld states (memo %.0f%% full), maxW=%d, cuts=%lld, %ld s\n",
            target_o, nodes, memo_n, 100.0 * memo_n / (double)(1ULL << MEMO_BITS), maxw, cuts, (long)(now - t_start));
}
static void window(void) {
    if (stop()) return;
    if (prog_every && (++wcalls & 0xFFFFF) == 0) progress();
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
        if (co != (int)((target_o >> s) & 1u)) continue;   /* famdfs3: one overflow pattern per job */
        L0.B[s + 1] = bn; L0.T[s + 1] = tn; L0.cb[s] = cbo; L0.ct[s] = ci; L0.td[s] = d; o[s] = co;
        level0_rec(s + 1);
    }
}

static unsigned only_o; static int only_set;
static void clear_memo(void) {
    memset(memo1, 0, 8ULL << MEMO_BITS); memset(memo2, 0, 8ULL << MEMO_BITS); memo_n = 0;
}
static void run_job(void) {
    nodes = cuts = 0; nsol = 0; memo_full = 0; maxw = maxq = 0;
    for (int T0 = 1; T0 < b && !stop(); T0++)
        for (int B0 = 0; B0 < b && !stop(); B0++) {
            L0.B[0] = B0; L0.T[0] = T0;
            level0_rec(0);
        }
}
typedef struct { volatile long long next; } Shared;

static void worker(int w, const unsigned *jobs, int njobs, const char *done, Shared *sh,
                   const char *prefix, int sh_i, int sh_n) {
    char path[1024];
    snprintf(path, sizeof path, "%s.sol.%d", prefix, w);
    if (!freopen(path, "a", stdout)) { perror(path); _exit(1); }
    setvbuf(stdout, NULL, _IOLBF, 0);
    snprintf(path, sizeof path, "%s.jobs", prefix);
    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) { perror(path); _exit(1); }
    WCAP = Wmax + 4; win = calloc(WCAP, sizeof(Level)); maskw = calloc(WCAP, sizeof(int));
    memo1 = calloc(1ULL << MEMO_BITS, 8); memo2 = calloc(1ULL << MEMO_BITS, 8);
    if (!win || !maskw || !memo1 || !memo2) { fprintf(stderr, "worker %d: out of memory\n", w); _exit(1); }
    for (;;) {
        long long i = __sync_fetch_and_add(&sh->next, 1);
        if (i >= njobs) break;
        if (sh_n > 1 && i % sh_n != sh_i) continue;
        unsigned p = jobs[i];
        if (done[p]) continue;
        if (only_set && p != only_o) continue;
        if (memo_n > (long long)(0.5 * (1ULL << MEMO_BITS))) clear_memo();
        time_t t0 = time(NULL); t_start = t_last = t0;
        long long st0 = memo_n, sk0 = memo_skips;
        target_o = p;
        run_job();
        if (memo_full && st0 > 0) {          /* the memo was shared with earlier jobs: retry clean */
            clear_memo(); st0 = 0; sk0 = memo_skips;
            run_job();
        }
        char line[400];
        int n = snprintf(line, sizeof line,
            "JOB %x sol=%d nodes=%lld cuts=%lld states=%lld skips=%lld maxW=%d maxQ=%d memofull=%d nodecap=%d secs=%ld w=%d\n",
            p, nsol, nodes, cuts, memo_n - st0, memo_skips - sk0, maxw, maxq, memo_full,
            nodes > node_cap, (long)(time(NULL) - t0), w);
        if (write(fd, line, n) != n) perror("write");
    }
    close(fd);
}

int main(int argc, char **argv) {
    if (argc < 12) {
        fprintf(stderr, "usage: famdfs3 b K dmax Pmax Wmax Qmax max_sol node_cap memo_bits workers prefix\n");
        return 1;
    }
    b = atoi(argv[1]); K = atoi(argv[2]); dmax = atoi(argv[3]); Pmax = atoi(argv[4]);
    Wmax = atoi(argv[5]); Qmax = atoi(argv[6]); max_sol = atoi(argv[7]); node_cap = atoll(argv[8]);
    MEMO_BITS = atoi(argv[9]); int workers = atoi(argv[10]); const char *prefix = argv[11];
    if (K < 2 || K > KMAX || Qmax >= DMAX - 2 || Pmax > PM || MEMO_BITS < 10 || MEMO_BITS > 36) {
        fprintf(stderr, "limits\n"); return 1;
    }
    int sh_i = 0, sh_n = 1;
    if (getenv("FAMDFS_SHARD")) sscanf(getenv("FAMDFS_SHARD"), "%d/%d", &sh_i, &sh_n);
    if (getenv("FAMDFS_ONLY")) { only_o = (unsigned)strtoul(getenv("FAMDFS_ONLY"), NULL, 16); only_set = 1; }
    if (getenv("FAMDFS_PROGRESS")) prog_every = atoi(getenv("FAMDFS_PROGRESS"));
    for (int i = 0; i <= KMAX; i++) L0.st[i] = PAIR;
    unsigned *jobs = malloc(sizeof(unsigned) << K);
    char *done = calloc(1u << K, 1);
    int njobs = 0;
    for (unsigned p = 1; p < (1u << K); p++) {
        int c = __builtin_popcount(p);
        if (c % 2 == 0 && c <= 2 * Pmax * dmax) jobs[njobs++] = p;
    }
    char path[1024]; snprintf(path, sizeof path, "%s.jobs", prefix);
    int ndone = 0;
    FILE *f = fopen(path, "r");
    if (f) {
        char line[512]; unsigned p; int nc1;
        while (fgets(line, sizeof line, f)) {
            char *q = strstr(line, "nodecap=");
            if (sscanf(line, "JOB %x", &p) == 1 && p < (1u << K) && q && sscanf(q, "nodecap=%d", &nc1) == 1)
                done[p] = !nc1;            /* the latest line for a pattern wins; capped jobs run again */
        }
        fclose(f);
        for (unsigned p2 = 0; p2 < (1u << K); p2++) ndone += done[p2];
    }
    fprintf(stderr, "famdfs3 base %d K=%d: %d jobs, %d already done, %d worker(s), memo 2^%d slots each (%.1f GiB)\n",
            b, K, njobs, ndone, workers, MEMO_BITS, (double)(16ULL << MEMO_BITS) / (1 << 30));
    Shared *sh = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    if (sh == MAP_FAILED) { perror("mmap"); return 1; }
    sh->next = 0;
    fflush(stdout); fflush(stderr);
    for (int w = 0; w < workers; w++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) { worker(w, jobs, njobs, done, sh, prefix, sh_i, sh_n); _exit(0); }
    }
    int status, bad = 0;
    while (wait(&status) > 0) if (!WIFEXITED(status) || WEXITSTATUS(status)) bad = 1;
    /* summary over the whole jobs file: the latest line for each pattern counts */
    unsigned NP = 1u << K;
    int *Ssol = calloc(NP, sizeof(int)), *Smw = calloc(NP, sizeof(int));
    long long *Snd = calloc(NP, sizeof(long long)), *Sct = calloc(NP, sizeof(long long)), *Sst = calloc(NP, sizeof(long long));
    char *Smf = calloc(NP, 1), *Snc = calloc(NP, 1), *Sseen = calloc(NP, 1);
    f = fopen(path, "r");
    if (f) {
        char line[512]; unsigned p; int sol, mw, mq, mf, nc1; long long nd, ct, stt, sk;
        while (fgets(line, sizeof line, f))
            if (sscanf(line, "JOB %x sol=%d nodes=%lld cuts=%lld states=%lld skips=%lld maxW=%d maxQ=%d memofull=%d nodecap=%d",
                       &p, &sol, &nd, &ct, &stt, &sk, &mw, &mq, &mf, &nc1) == 10 && p < NP) {
                Sseen[p] = 1; Ssol[p] = sol; Snd[p] = nd; Sct[p] = ct; Sst[p] = stt; Smf[p] = mf; Snc[p] = nc1; Smw[p] = mw;
            }
        fclose(f);
    }
    long long tn = 0, tc = 0, ts = 0; int tsol = 0, nf = 0, nc = 0, listed = 0, maxW = 0;
    for (unsigned p = 0; p < NP; p++) if (Sseen[p]) {
        listed++; tsol += Ssol[p]; tn += Snd[p]; tc += Sct[p]; ts += Sst[p]; nf += Smf[p]; nc += Snc[p];
        if (Smw[p] > maxW) maxW = Smw[p];
        if (Snc[p]) fprintf(stderr, "  capped: job %x (%lld nodes) -- rerun with a larger node_cap\n", p, Snd[p]);
    }
    int complete = listed == njobs;
    fprintf(stderr, "base %d K=%d dmax=%d Pmax=%d W<=%d Q<=%d: jobs %d/%d, %d solution(s), %lld nodes, maxW=%d, cuts=%lld, states=%lld, memo-full jobs=%d, node-cap jobs=%d%s -> %s\n",
            b, K, dmax, Pmax, Wmax, Qmax, listed, njobs, tsol, tn, maxW, tc, ts, nf, nc, bad ? ", WORKER FAILED" : "",
            !complete ? "INCOMPLETE (run again to resume)" : (tc == 0 && nc == 0 ? "EXHAUSTIVE" : "NOT EXHAUSTIVE"));
    return 0;
}
