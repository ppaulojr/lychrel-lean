// fibres.cpp -- exact images and fibres of F^k on n-digit numbers (base 10), small n.
//   ./fibres NMAX KMAX
// For each n <= NMAX: enumerate the admissible pair-sum vectors s of n-digit x with multiplicity
// (number of x with that s), build F(x) from s, check that s -> F(x) is injective, then iterate F on
// the weighted image (sorting + merging equal values).  For k = 1..KMAX prints:
//   n k |image| log10|image|/n  maxfibre  H(F^k X) in digits  P(F^k X palindrome)  P(first pal at k)  P(no pal in 1..k)
// Values are kept as unsigned __int128 (< 3.4e38); stop for this n when any value reaches 10^37.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include <algorithm>
typedef unsigned __int128 u128;
struct E { u128 v; uint64_t m; uint64_t clean; };
static u128 P10[40];
static int digits(u128 v, uint8_t *d) {           // d[0] = units digit; returns length
    uint64_t hi = (uint64_t)(v / (u128)10000000000000000000ULL), lo = (uint64_t)(v % (u128)10000000000000000000ULL);
    int n = 0;
    if (hi == 0) { do { d[n++] = lo % 10; lo /= 10; } while (lo); return n; }
    for (int i = 0; i < 19; i++) { d[n++] = lo % 10; lo /= 10; }
    while (hi) { d[n++] = hi % 10; hi /= 10; }
    return n;
}
static u128 fromdig(const uint8_t *d, int n) {
    u128 v = 0; for (int i = n - 1; i >= 0; i--) v = v * 10 + d[i]; return v;
}
static bool ispal(const uint8_t *d, int n) { for (int i = 0; i < n / 2; i++) if (d[i] != d[n-1-i]) return false; return true; }
static u128 F(u128 v, bool *pal_out) {
    uint8_t d[48], y[48]; int n = digits(v, d);
    int c = 0; for (int i = 0; i < n; i++) { int t = d[i] + d[n-1-i] + c; y[i] = t % 10; c = t / 10; }
    int m = n; if (c) y[m++] = 1;
    *pal_out = ispal(y, m);
    return fromdig(y, m);
}
static int mult(int s) { return s <= 9 ? s + 1 : 19 - s; }
int main(int argc, char **argv) {
    int NMAX = atoi(argv[1]), KMAX = atoi(argv[2]);
    P10[0] = 1; for (int i = 1; i < 40; i++) P10[i] = P10[i-1] * 10;
    int NMIN = argc > 3 ? atoi(argv[3]) : 1;
    for (int n = NMIN; n <= NMAX; n++) {
        std::vector<E> a;
        int h = n / 2; bool odd = n & 1;
        double total = 9.0 * pow(10.0, n - 1);
        if (n == 1) { for (int d = 1; d <= 9; d++) a.push_back({(u128)(2 * d), 1, 1}); }
        else {
            // enumerate s_0..s_{h-1} (+ middle digit) with multiplicities
            std::vector<int> s(h, 0);
            long long cnt = 0;
            // iterative odometer
            s[0] = 1; for (int i = 1; i < h; i++) s[i] = 0;
            while (true) {
                uint64_t mu = mult(s[0]) - (s[0] <= 9 ? 1 : 0);    // exclude leading digit 0
                for (int i = 1; i < h; i++) mu *= mult(s[i]);
                u128 base = 0;
                for (int i = 0; i < h; i++) base += (u128)s[i] * (P10[i] + P10[n-1-i]);
                if (odd) for (int md = 0; md <= 9; md++) a.push_back({base + (u128)(2 * md) * P10[h], mu, mu});
                else a.push_back({base, mu, mu});
                cnt++;
                int i = h - 1;
                while (i >= 0) { s[i]++; if (s[i] <= 18) break; s[i] = (i == 0 ? 1 : 0); i--; }
                if (i < 0) break;
            }
        }
        // k = 1 image: check injectivity (distinct values) and palindromes
        auto cmp = [](const E &x, const E &y) { return x.v < y.v; };
        auto merge = [&](std::vector<E> &v) {
            std::sort(v.begin(), v.end(), cmp);
            size_t w = 0;
            for (size_t r = 0; r < v.size(); r++) {
                if (w > 0 && v[w-1].v == v[r].v) { v[w-1].m += v[r].m; v[w-1].clean += v[r].clean; }
                else v[w++] = v[r];
            }
            v.resize(w);
        };
        size_t before = a.size();
        merge(a);
        if (a.size() != before) printf("# n=%d: s -> F(x) NOT injective: %zu vectors, %zu values\n", n, before, a.size());
        else printf("# n=%d: s -> F(x) injective on %zu admissible pair-sum vectors\n", n, before);
        double clean_prev = 1.0;
        for (int k = 1; k <= KMAX; k++) {
            if (k > 1) {
                bool stop = false;
                for (auto &e : a) { if (e.v >= P10[37]) { stop = true; break; } }
                if (stop) { printf("# n=%d: stop at k=%d (values reach 10^37)\n", n, k); break; }
                for (auto &e : a) { bool p; e.v = F(e.v, &p); }
                merge(a);
            }
            // palindromes among current values
            double ppal = 0, firstpal = 0, H = 0; uint64_t mx = 0;
            for (auto &e : a) {
                uint8_t d[48]; int L = digits(e.v, d);
                double pr = e.m / total;
                if (pr > 0) H -= pr * log10(pr);
                if (e.m > mx) mx = e.m;
                if (ispal(d, L)) { ppal += pr; firstpal += e.clean / total; e.clean = 0; }
            }
            double clean = 0; for (auto &e : a) clean += e.clean / total;
            printf("%d %d %zu %.4f %llu %.4f %.6e %.6e %.6e\n", n, k, a.size(), log10((double)a.size()) / n,
                   (unsigned long long)mx, H, ppal, firstpal, clean);
            fflush(stdout);
            clean_prev = clean;
        }
    }
    return 0;
}
