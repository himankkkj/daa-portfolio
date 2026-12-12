// Generates permutations, k-combinations and subsets of {1..n}.
// Input: n k
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include "common.h"
using namespace std;

void print(const vector<int>& v) {
    cout << "{";
    for (size_t i = 0; i < v.size(); ++i) cout << (i ? " " : "") << v[i];
    cout << "}";
}

// Next permutation in dictionary order; false if p is the last.
bool nextPermutation(vector<int>& p) {
    int i = (int)p.size() - 2;
    while (i >= 0 && p[i] > p[i + 1]) --i;  // rightmost ascent
    if (i < 0) return false;
    int j = p.size() - 1;
    while (p[j] < p[i]) --j;  // smallest larger value
    swap(p[i], p[j]);
    reverse(p.begin() + i + 1, p.end());
    return true;
}

// Next k-combination of 1..n.
bool nextCombination(vector<int>& c, int n) {
    int k = c.size(), i = k - 1;
    while (i >= 0 && c[i] == n - k + i + 1) --i;
    if (i < 0) return false;
    ++c[i];
    for (int j = i + 1; j < k; ++j) c[j] = c[j - 1] + 1;
    return true;
}

// Element that Gray code flips at step x.
int lowestBit(uint32_t x) { return __builtin_ctz(x); }

// All subset sums in Gray code order: one change per step.
uint64_t sumsByGrayCode(const vector<int>& w) {
    uint32_t total = 1u << w.size(), mask = 0;
    uint64_t sum = 0, check = 0;
    for (uint32_t step = 1; step < total; ++step) {
        int bit = lowestBit(step);
        mask ^= 1u << bit;
        if (mask >> bit & 1) sum += w[bit]; else sum -= w[bit];
        check += sum * sum;
    }
    return check;
}

// All subset sums in counting order: O(n) per subset.
uint64_t sumsByCounting(const vector<int>& w) {
    uint32_t total = 1u << w.size();
    uint64_t check = 0;
    for (uint32_t mask = 1; mask < total; ++mask) {
        uint64_t sum = 0;
        for (size_t i = 0; i < w.size(); ++i)
            if (mask >> i & 1) sum += w[i];
        check += sum * sum;
    }
    return check;
}

void benchmark() {
    cout << "n,counting_ms,gray_ms,subsets\n";
    for (int n : {16, 18, 20, 22, 24}) {
        vector<int> w;
        for (int i = 0; i < n; ++i) w.push_back(7 * i + 3);
        volatile uint64_t a = 0, b = 0;
        double t1 = medianMs(5, [&] { a = sumsByCounting(w); });
        double t2 = medianMs(5, [&] { b = sumsByGrayCode(w); });
        if (a != b) { cerr << "results differ\n"; exit(1); }
        cout << n << "," << t1 << "," << t2 << "," << (1u << n) << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    int n, k;
    if (!(cin >> n >> k) || n < 1 || n > 8 || k < 0 || k > n) {
        cout << "Invalid input: need 1 <= n <= 8 and 0 <= k <= n\n";
        return 0;
    }
    vector<int> p, c;
    for (int i = 1; i <= n; ++i) p.push_back(i);
    for (int i = 1; i <= k; ++i) c.push_back(i);

    int count = 0;
    cout << "Permutations of " << n << ":\n";
    do { print(p); cout << (++count % 6 ? " " : "\n"); } while (nextPermutation(p));
    cout << (count % 6 ? "\n" : "") << "count = " << count << "\n";

    count = 0;
    cout << "Combinations of " << n << " choose " << k << ":\n";
    do { print(c); cout << " "; ++count; } while (nextCombination(c, n));
    cout << "\ncount = " << count << "\n";

    cout << "Subsets in Gray code order:\n";
    uint32_t mask = 0;
    for (uint32_t step = 0; step < (1u << n); ++step) {
        int bit = step ? lowestBit(step) : 0;
        if (step) mask ^= 1u << bit;
        vector<int> s;
        for (int i = 0; i < n; ++i) if (mask >> i & 1) s.push_back(i + 1);
        if (mode == "trace") {
            cout << "step " << step << ": ";
            if (step) cout << (mask >> bit & 1 ? "add " : "remove ") << bit + 1 << " -> ";
            print(s);
            cout << "\n";
        } else { print(s); cout << " "; }
    }
    cout << (mode == "trace" ? "" : "\n") << "count = " << (1u << n) << "\n";
}
