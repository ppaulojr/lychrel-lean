/* Check: F(x) with overflow is a palindrome  <=>  every pair sum s_i is 0 or 11,
   and, when the length n is odd, the middle digit is 0 (s_mid = 0). x = 1..10^7. */
#include <stdio.h>
static int dg(long x, int *a) { int n = 0; do { a[n++] = x % 10; x /= 10; } while (x); return n; }
int main(void) {
    long both = 0, onlyA = 0, onlyB = 0; int a[24], y[24];
    for (long x = 1; x <= 10000000; x++) {
        int n = dg(x, a), c = 0, cond = 1;
        for (int i = 0; i < n; i++) { int s = a[i] + a[n-1-i]; if (s != 0 && s != 11) cond = 0; int t = s + c; y[i] = t % 10; c = t / 10; }
        if ((n & 1) && a[n/2] != 0) cond = 0;
        int m = n, ov = c; if (c) y[m++] = 1;
        int pal = 1; for (int i = 0; i < m / 2; i++) if (y[i] != y[m-1-i]) pal = 0;
        int A = ov && pal;
        if (A && cond) both++; else if (A) onlyA++; else if (cond) onlyB++;
    }
    printf("overflow palindromes matching the condition: %ld; palindromes not matching: %ld; condition without overflow palindrome: %ld\n", both, onlyA, onlyB);
}
