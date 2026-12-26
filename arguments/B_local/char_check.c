/* char_check.c -- checks of the palindrome characterizations for F(x) = x + rev(x), base 10.
 *
 * THEOREM (overflow palindromes).  F(x) is a palindrome WITH overflow (c_n = 1)
 *     <=>  every pair sum s_i is in {0, 11}  and  s_0 = 11.
 *   (For odd n this forces the middle digit to be 0.)  Then F(x) = 11 * T, T = sum_i [s_i = 11] 10^i.
 * L1: F(x) is a palindrome WITHOUT overflow  <=>  every s_i <= 9.
 *
 * Part A: all x = 1 .. 10^7 (direct digits).
 * Part B: exhaustive over all symmetric pair-sum sequences for n = 1 .. NMAX (F(x) depends only on n and s);
 *         counts are weighted by the number of digit strings realizing each s, so they count n-digit x exactly.
 * Part C: random large x (n up to 3000): structured {0,11} sequences (must be overflow palindromes),
 *         single-level perturbations of them (must NOT be palindromes), all-s<=9 sequences and perturbations.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int Fs(const int *s, int n, int *y) {           /* from pair sums s[0..n-1] (symmetric), returns length of F */
    int c = 0;
    for (int i = 0; i < n; i++) { int t = s[i] + c; y[i] = t % 10; c = t / 10; }
    if (c) { y[n] = 1; return n + 1; }
    return n;
}
static int ispal(const int *y, int m) { for (int i = 0; i < m / 2; i++) if (y[i] != y[m - 1 - i]) return 0; return 1; }
static int pred_no(const int *s, int n) { for (int i = 0; i < n; i++) if (s[i] > 9) return 0; return 1; }
static int pred_ov(const int *s, int n) { if (s[0] != 11) return 0; for (int i = 0; i < n; i++) if (s[i] != 0 && s[i] != 11) return 0; return 1; }

static uint64_t rng = 88172645463325252ULL;
static uint64_t xr(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

int main(int argc, char **argv) {
    int NMAX = argc > 1 ? atoi(argv[1]) : 12;
    /* ---------------- Part A ---------------- */
    long badA = 0, nov = 0, nno = 0;
    {
        int a[24], s[24], y[26];
        for (long x = 1; x <= 10000000; x++) {
            long t = x; int n = 0; do { a[n++] = t % 10; t /= 10; } while (t);
            for (int i = 0; i < n; i++) s[i] = a[i] + a[n - 1 - i];
            int m = Fs(s, n, y), p = ispal(y, m), ov = (m > n);
            int pno = pred_no(s, n), pov = pred_ov(s, n);
            if ((p && !ov) != pno) badA++;
            if ((p && ov) != pov) badA++;
            if (p && ov) nov++;
            if (p && !ov) nno++;
        }
    }
    printf("Part A (x = 1..1e7): mismatches %ld; overflow palindromes %ld; no-overflow palindromes %ld\n", badA, nov, nno);

    /* ---------------- Part B ---------------- */
    int mult[19]; for (int v = 0; v <= 18; v++) mult[v] = v <= 9 ? v + 1 : 19 - v;
    for (int n = 1; n <= NMAX; n++) {
        int L = (n + 1) / 2, odd = n & 1;
        int lv[16], s[32], y[34];
        /* level 0: s0 in 1..18 (leading digit >= 1); if n == 1, level 0 is the middle: s = 2a, a = 1..9 */
        long double cnt_no = 0, cnt_ov = 0; long bad = 0, seqs = 0;
        for (int i = 0; i < L; i++) lv[i] = 0;
        /* initialise to the first admissible value */
        lv[0] = (n == 1) ? 2 : 1;
        for (;;) {
            /* build s */
            for (int i = 0; i < L; i++) { s[i] = lv[i]; s[n - 1 - i] = lv[i]; }
            int m = Fs(s, n, y), p = ispal(y, m), ov = (m > n);
            int pno = pred_no(s, n), pov = pred_ov(s, n);
            if ((p && !ov) != pno || (p && ov) != pov) bad++;
            seqs++;
            if (p) {
                long double w = 1;
                for (int i = 0; i < L; i++) {
                    int v = lv[i];
                    if (odd && i == L - 1) w *= 1;            /* middle digit: s = 2a, one digit a */
                    else if (i == 0) w *= mult[v] - (v <= 9 ? 1 : 0);   /* leading digit >= 1 */
                    else w *= mult[v];
                }
                if (n == 1) w = 1;
                if (ov) cnt_ov += w; else cnt_no += w;
            }
            /* odometer */
            int i = L - 1;
            for (; i >= 0; i--) {
                int step = (odd && i == L - 1) ? 2 : 1;
                int hi = 18;
                lv[i] += step;
                if (lv[i] <= hi) break;
                lv[i] = (odd && i == L - 1) ? ((n == 1) ? 2 : 0) : (i == 0 ? 1 : 0);
            }
            if (i < 0) break;
        }
        /* closed forms */
        long double f_ov = 0, f_no = 0;
        if (n >= 2) { f_ov = 8; for (int i = 1; i < n / 2; i++) f_ov *= 9; }
        if (n == 1) f_no = 4; else { f_no = 45; for (int i = 1; i < n / 2; i++) f_no *= 55; if (odd) f_no *= 5; }
        printf("Part B n=%2d: %ld pair-sum sequences, mismatches %ld; #x with overflow palindrome %.0Lf (formula 8*9^(floor(n/2)-1) = %.0Lf); no-overflow %.0Lf (formula %.0Lf)\n",
               n, seqs, bad, cnt_ov, f_ov, cnt_no, f_no);
        fflush(stdout);
    }

    /* ---------------- Part C ---------------- */
    {
        static int s[4000], y[4002];
        long t1 = 0, f1 = 0, t2 = 0, f2 = 0, t3 = 0, f3 = 0, t4 = 0, f4 = 0;
        for (int rep = 0; rep < 20000; rep++) {
            int n = 14 + xr() % 2987, L = (n + 1) / 2, odd = n & 1;
            /* (1) structured {0,11} */
            for (int i = 0; i < L; i++) { int v = (i == 0) ? 11 : ((xr() & 1) ? 11 : 0); if (odd && i == L - 1) v = 0; s[i] = s[n - 1 - i] = v; }
            int m = Fs(s, n, y); t1++; if (!(m == n + 1 && ispal(y, m))) f1++;
            /* also check F = 11*T digit pattern y_i = t_i + t_{i-1} */
            for (int i = 0; i <= n; i++) { int ti = (i < n && s[i] == 11), tm = (i >= 1 && s[i - 1] == 11); if (y[i] != ti + tm) { f1++; break; } }
            /* (2) perturb one level to a different value */
            int j = xr() % L, old = s[j], v;
            do { v = (odd && j == L - 1) ? 2 * (int)(xr() % 10) : (int)(xr() % 19); } while (v == old || (j == 0 && v == 0));
            s[j] = s[n - 1 - j] = v;
            m = Fs(s, n, y); t2++; if (ispal(y, m) != (pred_no(s, n) || pred_ov(s, n))) f2++;
            /* (3) all s <= 9 */
            for (int i = 0; i < L; i++) { int vv = (i == 0) ? 1 + xr() % 9 : xr() % 10; if (odd && i == L - 1) vv = 2 * (xr() % 5); s[i] = s[n - 1 - i] = vv; }
            m = Fs(s, n, y); t3++; if (!(m == n && ispal(y, m))) f3++;
            /* (4) perturb one level up to >= 10 */
            j = xr() % L; v = 10 + xr() % 9; if (odd && j == L - 1) v = 10 + 2 * (xr() % 5);
            s[j] = s[n - 1 - j] = v;
            m = Fs(s, n, y); t4++; if (ispal(y, m) != (pred_no(s, n) || pred_ov(s, n))) f4++;
        }
        printf("Part C (random n in [14,3000]): {0,11}-structured: %ld tests, %ld failures; perturbed: %ld tests, %ld mismatches with prediction;\n"
               "        all s<=9: %ld tests, %ld failures; one level raised to >=10: %ld tests, %ld mismatches\n", t1, f1, t2, f2, t3, f3, t4, f4);
    }
    return 0;
}
