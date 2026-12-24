/*
 * back -- backward search for self-reproducing reverse-and-add families with single-digit blocks.
 *
 * Model (as in famdfs3.c). A family member is read as levels: level i pairs the i-th digit from
 * the bottom with the i-th digit from the top. Over the K steps of a lap, a level outside every
 * block comes back to its own digits. Between a level and the next one inwards passes
 *     X = ( cb[s], ct[s] for every step s ;  td[s] for the steps with o[s] = 1 )
 * cb = carry up the bottom chain, ct = carry the level takes from the next level on the top
 * chain, td = top digit it computes, which slides one level inwards at an overflow step.
 *
 *   S0    = what the outside of the number passes to level 0: cb = 0, ct = o, td = 1.
 *   goals = interfaces where a block pair (u u ... u on top, v v ... v at the bottom) fits. These
 *           are exactly the interfaces that some cycling level passes on unchanged.
 *
 * Every family of this kind needs a chain of cycling levels from S0 to a goal: its outer fixed
 * part, then its first block. The program computes, backwards from the goals, every interface
 * from which a goal can be reached. If S0 is not among them, no family has this overflow pattern,
 * whatever the number of block pairs, their growth per lap, the inner part or the length of the
 * fixed parts. The leading digit, the inner part, the centre and non-palindromicity are not used;
 * leaving them out only makes the test weaker, so REACHABLE does not mean that a family exists.
 *
 * Symmetry: a rotation of the steps that leaves o unchanged maps chains to chains, so one
 * interface per orbit is stored. A rotation of o gives the same problem, so one pattern per
 * rotation class is run. Patterns with an odd number of overflows are skipped: the growth per
 * lap is twice the total block growth.
 *
 * Window filter: for a start f and width w, forget the rest of the lap and compute forwards from
 * S0 every piece of interface over steps f..f+w-1 that can occur (without the cycle condition this
 * is a superset). An interface with an impossible piece is on no chain from S0 and is dropped.
 * This loses no family. Each start gets the widest window, up to WMAX steps, whose table costs at
 * most WCOST to build (entries times base squared). A window is checked as soon as its last step
 * is known, so a short window that ends before a longer one still prunes earlier and is kept.
 *
 *   back <base> <K> <max_states> <hex pattern>               one pattern, progress on stderr
 *   back sweep <base> <K> <max_states> <workers> <results>   all classes, in parallel
 *       One line per pattern is appended to the results file. A rerun skips patterns already
 *       settled there, so a stopped sweep resumes. CAPPED = the set grew past max_states: rerun
 *       with a larger max_states (and fewer workers) to settle it.
 *   environment: WMAX (default 8), WCOST (default 5e8), WIN=0 turns the filter off,
 *   WDIR (folder where window tables are kept, default ./wtab; they depend only on the base).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/stat.h>

typedef unsigned __int128 S;
#define KM 26
typedef struct { int cb[KM], ct[KM], td[KM]; } X;

static int b, K, o[KM];
static long long maxst, n, cap, hcap, edges;
static S *q; static unsigned *h;
static int narrow;        /* this pattern's interfaces fit in 64 bits: store them in 8 bytes */
static inline S qget(long long i) { return narrow ? (S)((unsigned long long *)q)[i] : q[i]; }
static inline void qset(long long i, S k) { if (narrow) ((unsigned long long *)q)[i] = (unsigned long long)k; else q[i] = k; }
static int rots[KM], nrot, hit, capped;
static S S0;
static int verbose, worker_id = -1;
static unsigned cur_pat;

/* ---------- states: mixed radix (2 bits per step, times b at overflow steps) ---------- */
static S pack(const X *x, int r) {
    S k = 0;
    for (int i = 0, s = r; i < K; i++, s = (s + 1 == K) ? 0 : s + 1) {
        k = (k << 2) | (S)(x->cb[s] << 1 | x->ct[s]);
        if (o[s]) k = k * (unsigned)b + (unsigned)x->td[s];
    }
    return k;
}
static S canon(const X *x) {
    S m = pack(x, 0);
    for (int i = 1; i < nrot; i++) { S t = pack(x, rots[i]); if (t < m) m = t; }
    return m;
}
static void unpack(S k, X *x) {
    for (int s = K - 1; s >= 0; s--) {
        if (o[s]) { x->td[s] = (int)(k % (unsigned)b); k /= (unsigned)b; }
        x->ct[s] = (int)(k & 1); x->cb[s] = (int)(k >> 1 & 1); k >>= 2;
    }
}
static long double span(void) { long double v = 1; for (int s = 0; s < K; s++) v *= o[s] ? 4.0L * b : 4.0L; return v; }
static int fits(void) { return span() < 3.0e38L; }        /* every interface fits in 128 bits */
static unsigned long long hs(S k) {
    unsigned long long a = (unsigned long long)k * 0x9e3779b97f4a7c15ULL ^ (unsigned long long)(k >> 64) * 0xff51afd7ed558ccdULL;
    a ^= a >> 32; a *= 0xc4ceb9fe1a85ec53ULL; return a ^ (a >> 29);
}
static void add(S k) {
    if (k == S0) hit = 1;
    unsigned long long i = hs(k) & (hcap - 1);
    while (h[i]) { if (qget(h[i] - 1) == k) return; i = (i + 1) & (hcap - 1); }
    if (n == cap) { capped = 1; return; }
    qset(n, k); n++; h[i] = (unsigned)n;
    if (n * 10 > hcap * 7) {
        free(h); hcap *= 2; h = calloc(hcap, sizeof *h);
        if (!h) { fprintf(stderr, "out of memory (hash, %lld states)\n", n); exit(3); }
        for (long long j = 0; j < n; j++) { i = hs(qget(j)) & (hcap - 1); while (h[i]) i = (i + 1) & (hcap - 1); h[i] = (unsigned)(j + 1); }
    }
}

/* ---------- window tables (bitsets), cached by (width, local overflow bits) ---------- */
static int WMAX = 8, WON = 1; static double WCOST = 5e8;
typedef struct { int w; unsigned bits; unsigned char *t; } Tab;
static Tab cache[8192]; static int ncache;
static int wf[KM], use_w[KM]; static unsigned char *wt[KM];
static int endl[KM][KM], nendl[KM], wrapl[KM], nwrap;

static long long tsize(int w, unsigned bits) {
    long long t = 1; for (int i = 0; i < w; i++) t *= (bits >> i & 1) ? 4LL * b : 4; return t;
}
static int bw, bo[KM], icb[KM], ict[KM], itd[KM], ocb[KM], oct_[KM], otd[KM];
static unsigned char *bv; static unsigned *bq; static long long bn, bqcap;
static void bpush(void) {
    unsigned long long k = 0;
    for (int s = 0; s < bw; s++) { k = k * 4 + (unsigned)(ocb[s] * 2 + oct_[s]); if (bo[s]) k = k * b + (unsigned)otd[s]; }
    if (bv[k >> 3] >> (k & 7) & 1) return;
    bv[k >> 3] |= (unsigned char)(1 << (k & 7));
    if (bn == bqcap) { bqcap *= 2; bq = realloc(bq, bqcap * sizeof *bq); if (!bq) { fprintf(stderr, "out of memory (window)\n"); exit(3); } }
    bq[bn++] = (unsigned)k;
}
static void brec(int s, int B, int T) {      /* one relaxed level over the window, forwards */
    if (s == bw) { bpush(); return; }
    int g = B + T, nb = (g + icb[s]) % b;
    ocb[s] = (g + icb[s]) / b;
    for (int i = 0; i < 2; i++) if ((g + i) / b == ict[s]) {
        oct_[s] = i; otd[s] = (g + i) % b;
        brec(s + 1, nb, bo[s] ? itd[s] : otd[s]);
    }
}
static const char *WDIR = "wtab";            /* tables are kept on disk and shared by runs */
static unsigned char *table(int w, unsigned bits) {
    for (int i = 0; i < ncache; i++) if (cache[i].w == w && cache[i].bits == bits) return cache[i].t;
    if (ncache == 8192) { fprintf(stderr, "window cache full\n"); exit(3); }
    long long t = tsize(w, bits); size_t nb = (size_t)((t + 7) / 8);
    char path[1024], tmp[1100];
    snprintf(path, sizeof path, "%s/b%d_w%d_%x.bit", WDIR, b, w, bits);
    int fd = open(path, O_RDONLY);
    if (fd >= 0) {
        off_t sz = lseek(fd, 0, SEEK_END);
        void *m = sz == (off_t)nb ? mmap(NULL, nb, PROT_READ, MAP_SHARED, fd, 0) : MAP_FAILED;
        close(fd);
        if (m != MAP_FAILED) { cache[ncache].w = w; cache[ncache].bits = bits; cache[ncache].t = m; ncache++; return m; }
    }
    bw = w; for (int s = 0; s < w; s++) bo[s] = bits >> s & 1;
    bv = calloc((size_t)((t + 7) / 8), 1); bqcap = 1 << 16; bq = malloc(bqcap * sizeof *bq); bn = 0;
    if (!bv || !bq) { fprintf(stderr, "out of memory (window)\n"); exit(3); }
    for (int s = 0; s < w; s++) { ocb[s] = 0; oct_[s] = bo[s]; otd[s] = 1; }
    bpush();
    for (long long i = 0; i < bn; i++) {
        unsigned long long k = bq[i];
        for (int s = w - 1; s >= 0; s--) { if (bo[s]) { itd[s] = (int)(k % b); k /= b; } ict[s] = (int)(k & 1); icb[s] = (int)(k >> 1 & 1); k >>= 2; }
        for (int B = 0; B < b; B++) for (int T = 0; T < b; T++) brec(0, B, T);
    }
    free(bq);
    snprintf(tmp, sizeof tmp, "%s.%d.tmp", path, (int)getpid());
    fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
        int ok = write(fd, bv, nb) == (ssize_t)nb;
        close(fd);
        if (!ok || rename(tmp, path)) unlink(tmp);
    }
    cache[ncache].w = w; cache[ncache].bits = bits; cache[ncache].t = bv; ncache++;
    return bv;
}
static unsigned localbits(int f, int w) { unsigned v = 0; for (int i = 0; i < w; i++) v |= (unsigned)o[(f + i) % K] << i; return v; }
static void setup_windows(void) {
    for (int s = 0; s < K; s++) nendl[s] = 0;
    nwrap = 0;
    for (int f = 0; f < K; f++) {
        wf[f] = 0; use_w[f] = 0;
        if (!WON) continue;
        int top = WMAX < K ? WMAX : K;
        for (int w = 1; w <= top; w++) if ((double)tsize(w, localbits(f, w)) * b * b <= WCOST) wf[f] = w;
    }
    for (int f = 0; f < K && WON; f++) {
        if (!wf[f]) continue;
        int red = 0;              /* a longer window with the same last step implies this one */
        for (int g = 0; g < K && !red; g++) {
            if (g == f || !wf[g]) continue;
            if ((g + wf[g]) % K == (f + wf[f]) % K && wf[g] > wf[f]) red = 1;
        }
        if (red) continue;
        use_w[f] = 1; wt[f] = table(wf[f], localbits(f, wf[f]));
        int e = f + wf[f] - 1;
        if (e < K) endl[e][nendl[e]++] = f; else wrapl[nwrap++] = f;
    }
}
static inline int piece(const X *y, int f) {
    unsigned long long k = 0;
    for (int i = 0, s = f; i < wf[f]; i++, s = (s + 1 == K) ? 0 : s + 1) {
        k = k * 4 + (unsigned)(y->cb[s] * 2 + y->ct[s]);
        if (o[s]) k = k * b + (unsigned)y->td[s];
    }
    return wt[f][k >> 3] >> (k & 7) & 1;
}
static inline int ends_ok(const X *y, int s) { for (int i = 0; i < nendl[s]; i++) if (!piece(y, endl[s][i])) return 0; return 1; }
static int wrap_ok(const X *y) { for (int i = 0; i < nwrap; i++) if (!piece(y, wrapl[i])) return 0; return 1; }

/* ---------- goals: interfaces that a cycling block pair (u, v) passes on unchanged ---------- */
static X g;
static void goals(int s, int u, int v, int u0, int v0) {
    if (s == K) {
        if (u == u0 && v == v0 && wrap_ok(&g)) add(canon(&g));
        return;
    }
    int sig = u + v;
    for (int cb = 0; cb < 2; cb++) if ((sig + cb) / b == cb)
        for (int ct = 0; ct < 2; ct++) if ((sig + ct) / b == ct) {
            g.cb[s] = cb; g.ct[s] = ct; g.td[s] = (sig + ct) % b;
            if (!ends_ok(&g, s)) continue;
            goals(s + 1, (sig + ct) % b, (sig + cb) % b, u0, v0);
        }
}
/* ---------- predecessors: x = what a level passes inwards, p = what it received ----------
 * F[s][B+T] = the starting digits (B0,T0) that a level with digits (B,T) at step s < K can come
 * back to at step K, given x (index B0*b+T0, a bitset). It depends on B+T only. Computed once
 * per x; the search below then follows only paths that can still close the cycle (without it,
 * almost all paths die at the last step).                                                       */
static X x, p;
static int NW, BB, NS;
static unsigned long long *F, *U;
#define FS(s, g) (F + ((size_t)(s) * NS + (g)) * NW)
static inline void orset(unsigned long long *r, const unsigned long long *f) { for (int j = 0; j < NW; j++) r[j] |= f[j]; }
static void reach(void) {
    for (int s = K - 1; s >= 0; s--) {
        if (o[s]) for (int nb = 0; nb < b; nb++) {                  /* any slid digit t */
            unsigned long long *u = U + (size_t)nb * NW;
            for (int j = 0; j < NW; j++) u[j] = 0;
            if (s + 1 == K) for (int t = 0; t < b; t++) { int k = nb * b + t; u[k >> 6] |= 1ULL << (k & 63); }
            else for (int t = 0; t < b; t++) orset(u, FS(s + 1, nb + t));
        }
        for (int sig = 0; sig < NS; sig++) {
            unsigned long long *r = FS(s, sig);
            for (int j = 0; j < NW; j++) r[j] = 0;
            int d = (sig + x.ct[s]) % b;
            if (o[s] && d != x.td[s]) continue;
            for (int c = 0; c < 2; c++) if ((sig + c) / b == x.cb[s]) {
                int nb = (sig + c) % b;
                if (o[s]) orset(r, U + (size_t)nb * NW);
                else if (s + 1 == K) { int k = nb * b + d; r[k >> 6] |= 1ULL << (k & 63); }
                else orset(r, FS(s + 1, nb + d));
            }
        }
    }
}
static int i0, gB0, gT0;  /* the digits the path has to come back to */
static inline int can(int s, int B, int T) {
    if (s == K) return B == gB0 && T == gT0;
    return FS(s, B + T)[i0 >> 6] >> (i0 & 63) & 1;
}
static void pred(int s, int B, int T, int B0, int T0) {
    edges++;
    if (s == K) { if (B == B0 && T == T0 && wrap_ok(&p)) add(canon(&p)); return; }
    int sig = B + T, raw = sig + x.ct[s], d = raw % b;
    if (o[s] && d != x.td[s]) return;
    p.ct[s] = raw / b;
    for (int c = 0; c < 2; c++) if ((sig + c) / b == x.cb[s]) {
        p.cb[s] = c;
        int nb = (sig + c) % b;
        if (o[s]) { for (int t = 0; t < b; t++) if (can(s + 1, nb, t)) { p.td[s] = t; if (ends_ok(&p, s)) pred(s + 1, nb, t, B0, T0); } }
        else if (can(s + 1, nb, d) && ends_ok(&p, s)) pred(s + 1, nb, d, B0, T0);
    }
}

/* ---------- one pattern ---------- */
static const char *RES[] = { "EXCLUDED", "REACHABLE", "CAPPED", "TOOWIDE" };
static long long ngoals;
static int run(unsigned pat) {
    cur_pat = pat;
    for (int s = 0; s < K; s++) o[s] = pat >> s & 1;
    n = 0; hit = 0; capped = 0; edges = 0; ngoals = 0;
    if (!fits()) return 3;
    narrow = span() < 1.8e19L;
    nrot = 0;
    for (int r = 0; r < K; r++) { int ok = 1; for (int s = 0; s < K; s++) if (o[s] != o[(s + r) % K]) ok = 0; if (ok) rots[nrot++] = r; }
    setup_windows();
    memset(h, 0, hcap * sizeof *h);
    X z; for (int s = 0; s < K; s++) { z.cb[s] = 0; z.ct[s] = o[s]; z.td[s] = 1; }
    S0 = canon(&z);
    for (int u = 0; u < b; u++) for (int v = 0; v < b; v++) goals(0, u, v, u, v);
    ngoals = n;
    long long i = 0, nxt = 1 << 22; time_t t0 = time(NULL), tl = t0;
    for (; i < n && !hit && n < maxst && !capped; i++) {
        unpack(qget(i), &x);
        reach();
        for (int B = 0; B < b; B++) for (int T = 0; T < b; T++) { i0 = B * b + T; gB0 = B; gT0 = T; if (can(0, B, T)) pred(0, B, T, B, T); }
        if (i >= nxt) {
            nxt += 1 << 22; time_t now = time(NULL);
            if (verbose || now - tl >= 300) {
                tl = now;
                if (worker_id >= 0) fprintf(stderr, "  worker %d, pattern %x: %lld of %lld states, %ld s\n", worker_id, pat, i, n, (long)(now - t0));
                else fprintf(stderr, "  %lld of %lld states, %ld s\n", i, n, (long)(now - t0));
            }
        }
    }
    return hit ? 1 : (i < n || capped) ? 2 : 0;
}
static int maxwin(void) { int m = 0; for (int f = 0; f < K; f++) if (use_w[f] && wf[f] > m) m = wf[f]; return m; }

/* ---------- all patterns, in parallel, resumable ---------- */
static int is_rep(unsigned t) {
    unsigned mask = (K == 32) ? 0xffffffffu : (1u << K) - 1;
    for (int r = 1; r < K; r++) if ((((t >> r) | (t << (K - r))) & mask) < t) return 0;
    return 1;
}
typedef struct { volatile long long next; } Shared;
static int sweep(int workers, const char *path) {
    int np = 0; unsigned *pats = malloc(sizeof(unsigned) << (K > 24 ? 24 : K));
    for (unsigned t = 1; t < (1u << K); t++) if (!(__builtin_popcount(t) & 1) && is_rep(t)) pats[np++] = t;
    char *done = calloc(1u << K, 1);
    FILE *f = fopen(path, "r");
    if (f) {
        char line[512]; unsigned pt; char res[32]; long long ms;
        while (fgets(line, sizeof line, f)) {
            char *m = strstr(line, "maxst=");
            if (sscanf(line, "PAT %x %31s", &pt, res) == 2 && pt < (1u << K) && m && sscanf(m, "maxst=%lld", &ms) == 1)
                done[pt] = !strcmp(res, "EXCLUDED") || !strcmp(res, "REACHABLE") || !strcmp(res, "TOOWIDE") || (!strcmp(res, "CAPPED") && ms >= maxst);
        }
        fclose(f);
    }
    int todo = 0; for (int i = 0; i < np; i++) todo += !done[pats[i]];
    fprintf(stderr, "base %d K=%d: %d classes, %d still to run, %d worker(s), up to %lld states each\n", b, K, np, todo, workers, maxst);
    /* shuffle so that hard patterns spread over the run (fixed seed: same order on every run) */
    unsigned long long rs = 0x2545F4914F6CDD1DULL ^ (unsigned)K;
    for (int i = np - 1; i > 0; i--) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; int j = (int)(rs % (unsigned)(i + 1)); unsigned tmp = pats[i]; pats[i] = pats[j]; pats[j] = tmp; }
    Shared *sh = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    sh->next = 0;
    fflush(stdout); fflush(stderr);
    for (int w = 0; w < workers && todo; w++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return 1; }
        if (pid) continue;
        worker_id = w;
        int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd < 0) { perror(path); _exit(1); }
        for (;;) {
            long long i = __sync_fetch_and_add(&sh->next, 1);
            if (i >= np) break;
            if (done[pats[i]]) continue;
            time_t t0 = time(NULL);
            int r = run(pats[i]);
            char line[256];
            int len = snprintf(line, sizeof line, "PAT %x %s states=%lld goals=%lld edges=%lld secs=%ld win=%d maxst=%lld w=%d\n",
                               pats[i], RES[r], n, ngoals, edges, (long)(time(NULL) - t0), maxwin(), maxst, w);
            if (write(fd, line, len) != len) perror("write");
        }
        close(fd);
        _exit(0);
    }
    int st, bad = 0;
    while (wait(&st) > 0) if (!WIFEXITED(st) || WEXITSTATUS(st)) bad = 1;
    /* summary: the last line for each pattern counts */
    memset(done, 0, 1u << K);
    long long cnt[4] = {0}, big = 0; unsigned bigp = 0;
    f = fopen(path, "r");
    if (f) {
        char line[512]; unsigned pt; char res[32]; long long ns;
        while (fgets(line, sizeof line, f))
            if (sscanf(line, "PAT %x %31s states=%lld", &pt, res, &ns) == 3 && pt < (1u << K)) {
                int r = !strcmp(res, "EXCLUDED") ? 1 : !strcmp(res, "REACHABLE") ? 2 : !strcmp(res, "CAPPED") ? 3 : 4;
                done[pt] = (char)r;
                if (ns > big) { big = ns; bigp = pt; }
            }
        fclose(f);
    }
    int listed = 0;
    for (int i = 0; i < np; i++) if (done[pats[i]]) { listed++; cnt[done[pats[i]] - 1]++; }
    printf("base %d K=%d: classes %d, listed %d: excluded %lld, reachable %lld, capped %lld, too wide %lld; largest set %lld (pattern %x)%s -> %s\n",
           b, K, np, listed, cnt[0], cnt[1], cnt[2], cnt[3], big, bigp, bad ? ", A WORKER FAILED" : "",
           listed < np ? "INCOMPLETE (run again to resume)" : cnt[1] + cnt[2] + cnt[3] == 0 ? "ALL EXCLUDED" : "NOT ALL EXCLUDED");
    for (int i = 0; i < np; i++) if (done[pats[i]] >= 2) printf("  %s %x\n", RES[done[pats[i]] - 1], pats[i]);
    return 0;
}

int main(int argc, char **argv) {
    int sw = argc > 1 && !strcmp(argv[1], "sweep");
    if (argc < (sw ? 7 : 5)) {
        fprintf(stderr, "usage: back <base> <K> <max_states> <hex pattern>\n       back sweep <base> <K> <max_states> <workers> <results file>\n");
        return 1;
    }
    char **a = argv + sw;
    b = atoi(a[1]); K = atoi(a[2]); maxst = atoll(a[3]);
    if (b < 2 || b > 64 || K < 1 || K > 24 || maxst < 1) { fprintf(stderr, "limits: 2 <= base <= 64, 1 <= K <= 24\n"); return 1; }
    if (getenv("WMAX")) WMAX = atoi(getenv("WMAX"));
    if (getenv("WCOST")) WCOST = atof(getenv("WCOST"));
    if (getenv("WIN") && !atoi(getenv("WIN"))) WON = 0;
    if (getenv("WDIR")) WDIR = getenv("WDIR");
    mkdir(WDIR, 0755);
    BB = b * b; NW = (BB + 63) / 64; NS = 2 * b - 1;
    F = malloc((size_t)K * NS * NW * sizeof *F); U = malloc((size_t)b * NW * sizeof *U);
    cap = maxst + (1 << 22); hcap = 1 << 22;
    q = mmap(NULL, (size_t)cap * sizeof(S), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    h = calloc(hcap, sizeof *h);
    if (q == MAP_FAILED || !h) { fprintf(stderr, "out of memory\n"); return 3; }
    if (sw) return sweep(atoi(a[4]), a[5]);
    verbose = 1;
    unsigned pat = (unsigned)strtoul(a[4], NULL, 16);
    time_t t0 = time(NULL);
    int r = run(pat);
    printf("base %d K=%d pattern %x: %s, states=%lld goals=%lld edges=%lld secs=%ld win=%d\n",
           b, K, pat, RES[r], n, ngoals, edges, (long)(time(NULL) - t0), maxwin());
    return r == 1 ? 10 : r;
}
