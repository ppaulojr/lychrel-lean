/* f2_check.c -- structure of F^{-2}(palindromes).
 * For w with n digits, pair sums s_i, carries c_i (c_0 = 0), x = F(w):
 *  Case A (c_n = 0): level i of x is (u_i, v_i) = ((s_i + c_i) mod 10, (s_i + c_{n-1-i}) mod 10).
 *   A_no : F(x) palindrome without overflow  <=>  for all i:
 *            c_i == c_{n-1-i} and (s_i + c_i) mod 10 <= 4,   or   c_i != c_{n-1-i} and s_i mod 10 in {0,1,2,3,4,9}.
 *   A_ov : F(x) palindrome with overflow     <=>  for all i:
 *            c_i == c_{n-1-i} and (s_i + c_i) mod 10 == 0,   or   c_i != c_{n-1-i} and s_i mod 10 == 5,
 *          and at level 0 the second option holds (then s_0 = 5, x = 6...5).
 *  Case B (c_n = 1): x has n+1 digits, x_j = (s_j + c_j) mod 10 (j < n), x_n = 1.
 *   B_no : F(x) palindrome without overflow  <=>  s_0 mod 10 <= 8 and for 1 <= i <= n/2:
 *            (s_i + c_i) mod 10 + (s_{i-1} + c_{n-i}) mod 10 <= 9.
 *   B_ov : impossible (leading digit of x is 1, so its level-0 pair sum is <= 10 < 11).
 * Checked for all w = 1..1e7 and exhaustively over pair-sum sequences for n <= NMAX (F^2 depends only on n and s).
 */
#include <stdio.h>
#include <stdlib.h>

static int F(const int *a, int n, int *y) {
    int c = 0;
    for (int i = 0; i < n; i++) { int t = a[i] + a[n - 1 - i] + c; y[i] = t % 10; c = t / 10; }
    if (c) { y[n] = 1; return n + 1; }
    return n;
}
static int ispal(const int *y, int m) { for (int i = 0; i < m / 2; i++) if (y[i] != y[m - 1 - i]) return 0; return 1; }

/* predicted class from s[0..n-1]: 0 none, 1 A_no, 2 A_ov, 3 B_no */
static int predict(const int *s, int n) {
    int c[64]; c[0] = 0;
    for (int i = 0; i < n; i++) c[i + 1] = (s[i] + c[i]) / 10;
    if (c[n] == 0) {
        int okno = 1, okov = 1;
        for (int i = 0; i < n; i++) {
            int e = (c[i] == c[n - 1 - i]);
            int r = s[i] % 10;
            if (!(e ? ((s[i] + c[i]) % 10 <= 4) : (r <= 4 || r == 9))) okno = 0;
            if (!(e ? ((s[i] + c[i]) % 10 == 0) : (r == 5))) okov = 0;
        }
        if (c[n - 1] == c[0]) okov = 0;               /* level 0 must be of the second kind */
        if (okno) return 1;
        if (okov) return 2;
        return 0;
    } else {
        if (s[0] % 10 > 8) return 0;
        for (int i = 1; i <= n / 2; i++)
            if ((s[i] + c[i]) % 10 + (s[i - 1] + c[n - i]) % 10 > 9) return 0;
        return 3;
    }
}

int main(int argc, char **argv) {
    int NMAX = argc > 1 ? atoi(argv[1]) : 11;
    long bad = 0, cls[4] = {0, 0, 0, 0}, byn[12][4] = {{0}};
    int a[32], s[32], x[34], y[36];
    for (long w = 1; w <= 10000000; w++) {
        long t = w; int n = 0; do { a[n++] = t % 10; t /= 10; } while (t);
        for (int i = 0; i < n; i++) s[i] = a[i] + a[n - 1 - i];
        int m = F(a, n, x), m2 = F(x, m, y);
        int p = ispal(y, m2), actual = 0;
        if (p) actual = (m == n) ? ((m2 == m) ? 1 : 2) : ((m2 == m) ? 3 : 4);
        int pr = predict(s, n);
        if (pr != actual) bad++;
        cls[actual < 4 ? actual : 0]++;
        if (actual == 4) bad++;
        byn[n][actual < 4 ? actual : 0]++;
    }
    printf("w = 1..1e7: mismatches %ld;  A_no %ld, A_ov %ld, B_no %ld\n", bad, cls[1], cls[2], cls[3]);
    for (int n = 1; n <= 7; n++) printf("  n=%d: A_no %ld A_ov %ld B_no %ld\n", n, byn[n][1], byn[n][2], byn[n][3]);

    int mult[19]; for (int v = 0; v <= 18; v++) mult[v] = v <= 9 ? v + 1 : 19 - v;
    for (int n = 2; n <= NMAX; n++) {
        int L = (n + 1) / 2, odd = n & 1, lv[16];
        for (int i = 0; i < L; i++) lv[i] = 0; lv[0] = 1;
        long double cnt[4] = {0, 0, 0, 0}, tot = 0; long badn = 0;
        for (;;) {
            for (int i = 0; i < L; i++) s[i] = s[n - 1 - i] = lv[i];
            /* realise one w with these pair sums: a_i = min(s_i, 9) on the high side */
            for (int i = 0; i < L; i++) {
                int v = lv[i];
                if (odd && i == L - 1) { a[i] = v / 2; continue; }
                int hi = v <= 9 ? v : 9; if (i == 0 && hi == 0) hi = 1;
                a[n - 1 - i] = hi; a[i] = v - hi;
            }
            int m = F(a, n, x), m2 = F(x, m, y), p = ispal(y, m2), actual = 0;
            if (p) actual = (m == n) ? ((m2 == m) ? 1 : 2) : ((m2 == m) ? 3 : 4);
            int pr = predict(s, n);
            if (pr != actual || actual == 4) badn++;
            long double wgt = 1;
            for (int i = 0; i < L; i++) {
                int v = lv[i];
                if (odd && i == L - 1) continue;
                wgt *= (i == 0) ? mult[v] - (v <= 9 ? 1 : 0) : mult[v];
            }
            tot += wgt; if (actual >= 1 && actual <= 3) cnt[actual] += wgt;
            int i = L - 1;
            for (; i >= 0; i--) {
                int step = (odd && i == L - 1) ? 2 : 1;
                lv[i] += step;
                if (lv[i] <= 18) break;
                lv[i] = (i == 0) ? 1 : 0;
            }
            if (i < 0) break;
        }
        printf("exhaustive n=%2d: mismatches %ld; fraction of n-digit w with F^2(w) palindrome: A_no %.3Le A_ov %.3Le B_no %.3Le; total %.3Le\n",
               n, badn, cnt[1] / tot, cnt[2] / tot, cnt[3] / tot, (cnt[1] + cnt[2] + cnt[3]) / tot);
        fflush(stdout);
    }
    return 0;
}
