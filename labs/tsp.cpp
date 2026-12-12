// Travelling salesperson by least-cost branch and bound, compared with brute force.
// Input: n, then the n*n cost matrix. Use -1 where there is no road.
#include <cstdlib>
#include <iostream>
#include <queue>
#include <random>
#include <string>
#include "common.h"
using namespace std;

using Matrix = vector<vector<int>>;
const int INF = 1000000000;

struct Tour {
    int cost = INF;
    vector<int> path;
    long long nodes = 0;
};

// Row and column reduction; returns the total subtracted.
int reduce(Matrix& m) {
    int n = m.size(), total = 0;
    for (int i = 0; i < n; ++i) {
        int low = *min_element(m[i].begin(), m[i].end());
        if (low == 0 || low == INF) continue;
        total += low;
        for (int& x : m[i]) if (x != INF) x -= low;
    }
    for (int j = 0; j < n; ++j) {
        int low = INF;
        for (int i = 0; i < n; ++i) low = min(low, m[i][j]);
        if (low == 0 || low == INF) continue;
        total += low;
        for (int i = 0; i < n; ++i) if (m[i][j] != INF) m[i][j] -= low;
    }
    return total;
}

struct State {
    int bound;
    vector<int> path;
    Matrix reduced;
};
struct HigherBound {
    bool operator()(const State& a, const State& b) const { return a.bound > b.bound; }
};

void show(const vector<int>& path) {
    for (size_t i = 0; i < path.size(); ++i) cout << (i ? "-" : "") << path[i];
}

Tour branchAndBound(const Matrix& cost, bool trace = false) {
    int n = cost.size();
    Tour best;
    if (n == 1) { best.cost = 0; best.path = {0, 0}; best.nodes = 1; return best; }

    priority_queue<State, vector<State>, HigherBound> live;
    State root{0, {0}, cost};
    for (int i = 0; i < n; ++i) root.reduced[i][i] = INF;
    root.bound = reduce(root.reduced);
    live.push(root);

    while (!live.empty()) {
        State s = live.top();
        live.pop();
        if (s.bound >= best.cost) break;  // nothing better left
        ++best.nodes;
        if (trace) { cout << "expand "; show(s.path); cout << " (bound " << s.bound << ")\n"; }
        int u = s.path.back();

        for (int v = 1; v < n; ++v) {
            if (find(s.path.begin(), s.path.end(), v) != s.path.end()) continue;
            if (s.reduced[u][v] == INF) continue;  // no road
            State c = s;
            c.path.push_back(v);
            if ((int)c.path.size() == n) {  // complete tour
                if (cost[v][0] == INF) continue;
                int total = cost[v][0];
                for (int i = 1; i < n; ++i) total += cost[c.path[i - 1]][c.path[i]];
                if (trace) { cout << "  tour "; show(c.path); cout << "-0 costs " << total << "\n"; }
                if (total < best.cost) {
                    best.cost = total;
                    best.path = c.path;
                    best.path.push_back(0);
                }
                continue;
            }
            for (int k = 0; k < n; ++k) c.reduced[u][k] = c.reduced[k][v] = INF;
            c.reduced[v][0] = INF;
            c.bound = s.bound + s.reduced[u][v] + reduce(c.reduced);
            if (trace) { cout << "  child "; show(c.path); cout << " bound " << c.bound << "\n"; }
            if (c.bound < best.cost) live.push(c);
        }
    }
    return best;
}

// Tries every order of the cities after city 0.
Tour bruteForce(const Matrix& cost) {
    int n = cost.size();
    Tour best;
    vector<int> order;
    for (int i = 1; i < n; ++i) order.push_back(i);
    do {
        ++best.nodes;
        long long total = 0;
        int at = 0;
        for (int v : order) { total += cost[at][v]; at = v; }
        if (n > 1) total += cost[at][0];
        if (total < best.cost) {
            best.cost = total;
            best.path = {0};
            best.path.insert(best.path.end(), order.begin(), order.end());
            best.path.push_back(0);
        }
    } while (next_permutation(order.begin(), order.end()));
    return best;
}

void benchmark() {
    cout << "n,brute_ms,bnb_ms,tours_tried,states_expanded\n";
    mt19937 rng(42);
    for (int n : {7, 8, 9, 10, 11, 12}) {
        const int cases = 5;  // average of five random maps
        double t1 = 0, t2 = 0;
        long long tours = 0, states = 0;
        for (int c = 0; c < cases; ++c) {
            Matrix m(n, vector<int>(n));
            for (auto& row : m) for (int& x : row) x = 1 + rng() % 99;
            for (int i = 0; i < n; ++i) m[i][i] = INF;
            Tour a, b;
            t1 += medianMs(1, [&] { a = bruteForce(m); });
            t2 += medianMs(3, [&] { b = branchAndBound(m); });
            if (a.cost != b.cost) { cerr << "results differ\n"; exit(1); }
            tours += a.nodes;
            states += b.nodes;
        }
        cout << n << "," << t1 / cases << "," << t2 / cases << "," << tours / cases << ","
             << states / cases << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    int n;
    if (!(cin >> n) || n < 1 || n > 12) { cout << "Invalid size: need 1 <= n <= 12\n"; return 0; }
    Matrix cost(n, vector<int>(n));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            if (!(cin >> cost[i][j])) { cout << "Invalid input: not enough numbers\n"; return 0; }
            if (cost[i][j] < 0 || (i == j && n > 1)) cost[i][j] = INF;
        }
    Tour a = branchAndBound(cost, mode == "trace"), b = bruteForce(cost);
    if (a.cost >= INF) cout << "No tour visits every city\n";
    else { cout << "Best tour: "; show(a.path); cout << "\nCost: " << a.cost << "\n"; }
    cout << "States expanded: " << a.nodes << ", tours tried by brute force: " << b.nodes << "\n";
    cout << "Same cost as brute force: " << (a.cost == b.cost ? "yes" : "NO") << "\n";
}
