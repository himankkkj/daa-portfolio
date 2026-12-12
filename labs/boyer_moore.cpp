// Boyer-Moore string matching with both shift rules, compared with brute force.
// Input: the text on the first line, the pattern on the second.
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include "common.h"
using namespace std;

long long comparisons = 0;

// Bad character table: last index of each character, or -1.
vector<int> lastOccurrence(const string& p) {
    vector<int> last(256, -1);
    for (size_t i = 0; i < p.size(); ++i) last[(unsigned char)p[i]] = i;
    return last;
}

// Good suffix table: shift when p[j..] has matched.
vector<int> goodSuffix(const string& p) {
    int m = p.size();
    vector<int> shift(m + 1, 0), border(m + 1);
    int i = m, j = m + 1;
    border[i] = j;
    while (i > 0) {  // suffix appears again
        while (j <= m && p[i - 1] != p[j - 1]) {
            if (!shift[j]) shift[j] = j - i;
            j = border[j];
        }
        border[--i] = --j;
    }
    j = border[0];  // prefix matches part of suffix
    for (i = 0; i <= m; ++i) {
        if (!shift[i]) shift[i] = j;
        if (i == j) j = border[j];
    }
    return shift;
}

vector<int> boyerMoore(const string& t, const string& p, bool trace = false) {
    vector<int> found;
    int n = t.size(), m = p.size();
    if (m == 0 || m > n) return found;
    vector<int> last = lastOccurrence(p), good = goodSuffix(p);
    int s = 0;  // current shift
    while (s <= n - m) {
        int j = m - 1;
        while (j >= 0 && (++comparisons, p[j] == t[s + j])) --j;  // right to left
        if (j < 0) {
            found.push_back(s);
            if (trace) cout << "at " << s << ": match, shift " << good[0] << "\n";
            s += good[0];
        } else {
            int bad = j - last[(unsigned char)t[s + j]], suffix = good[j + 1];
            int shift = max(1, max(bad, suffix));
            if (trace)
                cout << "at " << s << ": text '" << t[s + j] << "' against '" << p[j]
                     << "', bad character " << bad << ", good suffix " << suffix
                     << ", shift " << shift << "\n";
            s += shift;
        }
    }
    return found;
}

vector<int> bruteForce(const string& t, const string& p) {
    vector<int> found;
    int n = t.size(), m = p.size();
    if (m == 0) return found;
    for (int s = 0; s <= n - m; ++s) {
        int j = 0;
        while (j < m && (++comparisons, p[j] == t[s + j])) ++j;
        if (j == m) found.push_back(s);
    }
    return found;
}

void benchmark() {
    cout << "n,brute_ms,bm_ms,brute_comparisons,bm_comparisons\n";
    mt19937 rng(42);
    for (int n : {250000, 500000, 1000000, 2000000, 4000000}) {
        string t(n, 'a');
        for (char& c : t) c = 'a' + rng() % 26;
        string p = t.substr(n - 12);
        vector<int> a, b;
        double t1 = medianMs(9, [&] { comparisons = 0; a = bruteForce(t, p); });
        long long c1 = comparisons;
        double t2 = medianMs(9, [&] { comparisons = 0; b = boyerMoore(t, p); });
        if (a != b) { cerr << "results differ\n"; exit(1); }
        cout << n << "," << t1 << "," << t2 << "," << c1 << "," << comparisons << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    string t, p;
    getline(cin, t);
    getline(cin, p);
    for (string* s : {&t, &p}) if (!s->empty() && s->back() == '\r') s->pop_back();
    if (p.empty()) { cout << "Invalid input: the pattern is empty\n"; return 0; }

    vector<int> a = boyerMoore(t, p, mode == "trace");
    long long bm = comparisons;
    comparisons = 0;
    vector<int> b = bruteForce(t, p);
    cout << "Matches at:";
    for (int s : a) cout << " " << s;
    if (a.empty()) cout << " none";
    cout << "\nComparisons: Boyer-Moore " << bm << ", brute force " << comparisons << "\n";
    cout << "Same answer as brute force: " << (a == b ? "yes" : "NO") << "\n";
}
