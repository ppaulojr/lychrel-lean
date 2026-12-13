/*
 * brute — independent control for famdfs2's negative results.
 * Enumerates every number  X u^n Y v^n Z  (msb first) with |X|,|Z| <= xl, |Y| <= yl,
 * any block digits u, v, and tests by plain reverse-and-add whether, for n = N,
 * K steps (K <= Kmax) give exactly X u^(n+1) Y v^(n+1) Z without a palindrome on the way.
 *
 *   brute <base> <xl> <yl> <Kmax> [N=12]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int b, xl, yl, Kmax, N;
static int X[8], Y[8], Z[8], nx, ny, nz;

static int build(int *d, int n, int u, int v) {  /* lsb first */
    int m = 0, t[256];
    for (int i = 0; i < nx; i++) t[m++] = X[i];
    for (int i = 0; i < n; i++) t[m++] = u;
    for (int i = 0; i < ny; i++) t[m++] = Y[i];
    for (int i = 0; i < n; i++) t[m++] = v;
    for (int i = 0; i < nz; i++) t[m++] = Z[i];
    for (int i = 0; i < m; i++) d[i] = t[m - 1 - i];
    return m;
}
static int pal(const int *d, int m) { for (int i = 0, j = m - 1; i < j; i++, j--) if (d[i] != d[j]) return 0; return 1; }
static int step(int *d, int m) {
    int t[300], c = 0;
    for (int i = 0; i < m; i++) { int s = d[i] + d[m - 1 - i] + c; t[i] = s % b; c = s / b; }
    if (c) t[m++] = 1;
    memcpy(d, t, sizeof(int) * m);
    return m;
}

int main(int argc, char **argv) {
    b = atoi(argv[1]); xl = atoi(argv[2]); yl = atoi(argv[3]); Kmax = atoi(argv[4]);
    N = argc > 5 ? atoi(argv[5]) : 12;
    long tested = 0, found = 0;
    int d[300], target[300];
    for (nx = 1; nx <= xl; nx++)
    for (nz = 1; nz <= xl; nz++)
    for (ny = 1; ny <= yl; ny++) {
        long cx = 1, cy = 1, cz = 1;
        for (int i = 0; i < nx; i++) cx *= b;
        for (int i = 0; i < ny; i++) cy *= b;
        for (int i = 0; i < nz; i++) cz *= b;
        for (long ix = 0; ix < cx; ix++) {
            long t = ix; for (int i = nx - 1; i >= 0; i--) { X[i] = t % b; t /= b; }
            if (X[0] == 0) continue;
            for (long iy = 0; iy < cy; iy++) {
                t = iy; for (int i = ny - 1; i >= 0; i--) { Y[i] = t % b; t /= b; }
                for (long iz = 0; iz < cz; iz++) {
                    t = iz; for (int i = nz - 1; i >= 0; i--) { Z[i] = t % b; t /= b; }
                    for (int u = 0; u < b; u++) for (int v = 0; v < b; v++) {
                        if (u == v) continue;          /* blocks must differ somewhere to matter */
                        tested++;
                        int m = build(d, N, u, v);
                        int tm = build(target, N + 1, u, v);
                        for (int k = 1; k <= Kmax; k++) {
                            if (pal(d, m)) break;
                            m = step(d, m);
                            if (m == tm && !memcmp(d, target, sizeof(int) * m)) {
                                found++;
                                printf("FOUND b=%d K=%d X=", b, k);
                                for (int i = 0; i < nx; i++) printf("%d", X[i]);
                                printf(" u=%d Y=", u);
                                for (int i = 0; i < ny; i++) printf("%d", Y[i]);
                                printf(" v=%d Z=", v);
                                for (int i = 0; i < nz; i++) printf("%d", Z[i]);
                                printf("\n");
                                break;
                            }
                            if (m > tm) break;
                        }
                    }
                }
            }
        }
    }
    fprintf(stderr, "base %d |X|,|Z|<=%d |Y|<=%d K<=%d: %ld candidates, %ld families\n", b, xl, yl, Kmax, tested, found);
    return 0;
}
