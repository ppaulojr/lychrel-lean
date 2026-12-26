/* ext <digitfile> <J> <outprefix>: apply F J times to the number in <digitfile> (most significant first);
 * write <outprefix>_j<j>.txt for j = 0..J and <outprefix>_ov.txt (overflow flag of step j, j=1..J). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "r"); fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char *s = malloc(sz + 1); long r = fread(s, 1, sz, f); s[r] = 0; fclose(f);
    while (r > 0 && (s[r-1] < '0' || s[r-1] > '9')) s[--r] = 0;
    int J = atoi(argv[2]); long n = r, cap = n + J + 8;
    uint8_t *a = malloc(cap), *b = malloc(cap);
    for (long i = 0; i < n; i++) a[i] = s[n - 1 - i] - '0';
    char path[512]; snprintf(path, sizeof path, "%s_ov.txt", argv[3]); FILE *O = fopen(path, "w");
    for (int j = 0; j <= J; j++) {
        snprintf(path, sizeof path, "%s_j%d.txt", argv[3], j); FILE *D = fopen(path, "w");
        for (long i = n - 1; i >= 0; i--) fputc('0' + a[i], D); fputc('\n', D); fclose(D);
        if (j == J) break;
        int c = 0; for (long i = 0; i < n; i++) { int t = a[i] + a[n-1-i] + c; b[i] = t % 10; c = t / 10; }
        long nn = n; if (c) b[nn++] = 1;
        fprintf(O, "%d\n", c);
        uint8_t *t = a; a = b; b = t; n = nn;
    }
    fclose(O); return 0;
}
