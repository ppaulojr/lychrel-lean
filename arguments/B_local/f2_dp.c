/* f2_dp.c -- exact counts of n-digit w with F(F(w)) a palindrome WITHOUT overflow at the 2nd step,
 * split by whether the 1st step overflows (B_no) or not (A_no), via an outside-in two-ended automaton
 * over levels (state = low carry L_i, high carry H_i [, previous pair sum for B]).
 * Validated against f2_check exhaustive counts for n <= 12; prints fractions and per-level decay ratios.
 */
#include <stdio.h>
#include <string.h>
typedef long double R;
static int mult(int s) { return s <= 9 ? s + 1 : 19 - s; }

/* A_no: state (L,H) */
static R countA(int n) {
    int m = n / 2, odd = n & 1;
    R st[2][2] = {{0}}; st[0][0] = 1;            /* L_0 = 0, H_0 = c_n = 0 */
    for (int i = 0; i < m; i++) {
        R nx[2][2] = {{0}};
        for (int L = 0; L < 2; L++) for (int H = 0; H < 2; H++) if (st[L][H] != 0)
            for (int s = (i == 0 ? 1 : 0); s <= 18; s++) {
                R w = (i == 0) ? mult(s) - (s <= 9) : mult(s);
                for (int H1 = 0; H1 < 2; H1++) {
                    if (((s + H1) >= 10) != H) continue;
                    int e = (L == H1), r = s % 10;
                    int ok = e ? ((s + L) % 10 <= 4) : (r <= 4 || r == 9);
                    if (!ok) continue;
                    nx[(s + L) >= 10][H1] += st[L][H] * w;
                }
            }
        memcpy(st, nx, sizeof st);
    }
    R tot = 0;
    if (!odd) { tot = st[0][0] + st[1][1]; }
    else {
        for (int L = 0; L < 2; L++) for (int H = 0; H < 2; H++) if (st[L][H] != 0)
            for (int a = (n == 1 ? 1 : 0); a <= 9; a++) {
                int s = 2 * a;
                if (((s + L) >= 10) != H) continue;
                if ((s + L) % 10 <= 4) tot += st[L][H];
            }
    }
    return tot;
}

/* B_no: state (L,H,sprev) */
static R countB(int n) {
    int m = n / 2, odd = n & 1;
    static R st[2][2][19], nx[2][2][19];
    memset(st, 0, sizeof st);
    /* level 0 handled explicitly: L_0 = 0, H_0 = 1 */
    for (int s = 1; s <= 18; s++) {
        if (s % 10 > 8) continue;
        R w = mult(s) - (s <= 9);
        for (int H1 = 0; H1 < 2; H1++) {
            if (((s + H1) >= 10) != 1) continue;
            if (m == 0) continue;
            st[s >= 10][H1][s] += w;
        }
    }
    if (n == 1) return 0;  /* single digit: no overflow images with palindromic next step counted here */
    for (int i = 1; i < m; i++) {
        memset(nx, 0, sizeof nx);
        for (int L = 0; L < 2; L++) for (int H = 0; H < 2; H++) for (int sp = 0; sp <= 18; sp++) if (st[L][H][sp] != 0)
            for (int s = 0; s <= 18; s++)
                for (int H1 = 0; H1 < 2; H1++) {
                    if (((s + H1) >= 10) != H) continue;
                    if ((s + L) % 10 + (sp + H) % 10 > 9) continue;
                    nx[(s + L) >= 10][H1][s] += st[L][H][sp] * mult(s);
                }
        memcpy(st, nx, sizeof st);
    }
    R tot = 0;
    for (int L = 0; L < 2; L++) for (int H = 0; H < 2; H++) for (int sp = 0; sp <= 18; sp++) if (st[L][H][sp] != 0) {
        if (!odd) {
            if (L != H) continue;
            if (2 * ((sp + L) % 10) <= 9) tot += st[L][H][sp];
        } else {
            for (int a = 0; a <= 9; a++) {
                int s = 2 * a;
                if (((s + L) >= 10) != H) continue;
                if ((s + L) % 10 + (sp + H) % 10 <= 9) tot += st[L][H][sp];
            }
        }
    }
    return tot;
}

int main(void) {
    static R hA[402], hB[402];
    for (int n = 2; n <= 400; n++) {
        R all = 9; for (int i = 1; i < n; i++) all *= 10;
        hA[n] = countA(n) / all; hB[n] = countB(n) / all;
        if (n <= 12 || n == 30 || n == 31 || n % 50 == 0 || n == 101 || n == 399)
            printf("n=%3d  A_no %.4Le  B_no %.4Le   ratio vs n-2: A %.5Lf  B %.5Lf\n", n, hA[n], hB[n],
                   n >= 4 ? hA[n] / hA[n - 2] : 0.0L, n >= 4 ? hB[n] / hB[n - 2] : 0.0L);
    }
    return 0;
}
