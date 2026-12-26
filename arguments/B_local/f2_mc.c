/* f2_mc.c -- Monte Carlo check of f2_dp at n = 30 and 31: random n-digit w, frequency of F(F(w)) palindrome, by type */
#include <stdio.h>
#include <stdint.h>
static uint64_t r = 0x9E3779B97F4A7C15ULL;
static uint64_t xr(void) { r ^= r << 13; r ^= r >> 7; r ^= r << 17; return r; }
static int F(const int *a, int n, int *y) { int c = 0; for (int i = 0; i < n; i++) { int t = a[i] + a[n-1-i] + c; y[i] = t % 10; c = t / 10; } if (c) { y[n] = 1; return n + 1; } return n; }
static int pal(const int *y, int m) { for (int i = 0; i < m / 2; i++) if (y[i] != y[m-1-i]) return 0; return 1; }
int main(void) {
    for (int n = 30; n <= 31; n++) {
        long N = 20000000, A = 0, B = 0, O = 0; int a[40], x[42], y[44];
        for (long t = 0; t < N; t++) {
            for (int i = 0; i < n; i++) a[i] = xr() % 10; if (a[n-1] == 0) a[n-1] = 1 + xr() % 9;
            int m = F(a, n, x), m2 = F(x, m, y);
            if (pal(y, m2)) { if (m2 > m) O++; else if (m == n) A++; else B++; }
        }
        printf("n=%d: %ld samples: A_no %.3e  B_no %.3e  overflow-pal %ld\n", n, N, (double)A / N, (double)B / N, O);
    }
}
