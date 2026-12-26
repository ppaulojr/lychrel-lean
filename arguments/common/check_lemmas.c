/* Brute-force check, x = 1 .. 10^7:
 * L1: if F(x) has no overflow, F(x) palindrome  <=>  every s_i <= 9 (no carry at all).
 * L2: if y = F(w) with no overflow, each level of y holds equal digits or digits differing by 1 mod 10.
 * Also counts overflow palindromes, for the record. */
#include <stdio.h>
static int dg(long x, int *a) { int n = 0; do { a[n++] = x % 10; x /= 10; } while (x); return n; }
int main(void) {
    long bad1 = 0, bad2 = 0, ovpal = 0, nopal = 0, l2checked = 0;
    int a[24], y[24];
    for (long x = 1; x <= 10000000; x++) {
        int n = dg(x, a), c = 0, carryfree = 1;
        for (int i = 0; i < n; i++) { int s = a[i] + a[n-1-i]; if (s > 9) carryfree = 0; int t = s + c; y[i] = t % 10; c = t / 10; }
        int m = n; if (c) y[m++] = 1;
        int pal = 1; for (int i = 0; i < m / 2; i++) if (y[i] != y[m-1-i]) pal = 0;
        if (!c) { if (pal != carryfree) bad1++; if (pal) nopal++;
            l2checked++;
            for (int i = 0; i < m / 2; i++) { int d = (y[m-1-i] - y[i] + 10) % 10; if (!(d == 0 || d == 1 || d == 9)) bad2++; } }
        else if (pal) ovpal++;
    }
    printf("L1 violations: %ld (no-overflow palindromes: %ld)\nL2 violations: %ld (over %ld non-overflow images)\noverflow palindromes F(x), x<=1e7: %ld\n", bad1, nopal, bad2, l2checked, ovpal);
}
