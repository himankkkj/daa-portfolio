// Topological sorting by depth-first search, compared with Kahn's algorithm.
// Input: V E, then E lines "u v" meaning u must come before v. Vertices are 0..V-1.
#include <cstdlib>
#include <iostream>
#include <queue>
#include <random>
#include <string>
#include "common.h"
using namespace std;

using Graph = vector<vector<int>>;
enum Colour { WHITE, GREY, BLACK };  // not seen, on the current path, finished

struct Result {
    vector<int> order;  // filled when the graph is a DAG
    vector<int> cycle;  // filled when it is not
};

// DFS with an explicit stack.
Result dfsSort(const Graph& g, bool trace = false) {
    int n = g.size();
    vector<int> colour(n, WHITE), next(n, 0), path;
    Result r;
    for (int s = 0; s < n; ++s) {
        if (colour[s] != WHITE) continue;
        colour[s] = GREY;
        path.push_back(s);
        if (trace) cout << "start  " << s << "\n";
        while (!path.empty()) {
            int u = path.back();
            if (next[u] == (int)g[u].size()) {  // all neighbours done
                colour[u] = BLACK;
                r.order.push_back(u);
                path.pop_back();
                if (trace) cout << "finish " << u << "\n";
                continue;
            }
            int v = g[u][next[u]++];
            if (colour[v] == GREY) {  // back edge: cycle
                r.cycle.assign(find(path.begin(), path.end(), v), path.end());
                r.cycle.push_back(v);
                r.order.clear();
                return r;
            }
            if (colour[v] == WHITE) {
                colour[v] = GREY;
                path.push_back(v);
                if (trace) cout << "visit  " << v << " from " << u << "\n";
            } else if (trace) {
                cout << "skip   " << v << " from " << u << " (already finished)\n";
            }
        }
    }
    reverse(r.order.begin(), r.order.end());
    return r;
}

// Kahn's algorithm: remove vertices with in-degree 0.
vector<int> kahnSort(const Graph& g) {
    vector<int> indegree(g.size(), 0), order;
    for (auto& out : g) for (int v : out) ++indegree[v];
    queue<int> ready;
    for (size_t v = 0; v < g.size(); ++v) if (!indegree[v]) ready.push(v);
    while (!ready.empty()) {
        int u = ready.front();
        ready.pop();
        order.push_back(u);
        for (int v : g[u]) if (--indegree[v] == 0) ready.push(v);
    }
    return order;
}

bool valid(const Graph& g, const vector<int>& order) {
    if (order.size() != g.size()) return false;
    vector<int> position(g.size());
    for (size_t i = 0; i < order.size(); ++i) position[order[i]] = i;
    for (size_t u = 0; u < g.size(); ++u)
        for (int v : g[u]) if (position[u] >= position[v]) return false;
    return true;
}

void benchmark() {
    cout << "V,dfs_ms,kahn_ms,E\n";
    mt19937 rng(42);
    for (int n : {20000, 40000, 80000, 160000, 320000}) {
        // Random DAG
        vector<int> label(n);
        for (int i = 0; i < n; ++i) label[i] = i;
        shuffle(label.begin(), label.end(), rng);
        Graph g(n);
        int edges = 5 * n;
        for (int i = 0; i < edges; ++i) {
            int a = rng() % n, b = rng() % n;
            while (a == b) b = rng() % n;
            g[label[min(a, b)]].push_back(label[max(a, b)]);
        }
        vector<int> o1, o2;
        double t1 = medianMs(9, [&] { o1 = dfsSort(g).order; });
        double t2 = medianMs(9, [&] { o2 = kahnSort(g); });
        if (!valid(g, o1) || !valid(g, o2)) { cerr << "bad order\n"; exit(1); }
        cout << n << "," << t1 << "," << t2 << "," << edges << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    int n, m;
    if (!(cin >> n >> m) || n < 1 || m < 0) { cout << "Invalid input\n"; return 0; }
    Graph g(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        if (!(cin >> u >> v) || u < 0 || v < 0 || u >= n || v >= n) {
            cout << "Invalid edge\n";
            return 0;
        }
        g[u].push_back(v);
    }
    Result r = dfsSort(g, mode == "trace");
    vector<int> k = kahnSort(g);
    if (!r.cycle.empty()) {
        cout << "No topological order. Cycle:";
        for (int v : r.cycle) cout << " " << v;
        cout << "\nKahn placed " << k.size() << " of " << n << " vertices\n";
        return 0;
    }
    cout << "DFS order: ";
    for (int v : r.order) cout << " " << v;
    cout << "\nKahn order:";
    for (int v : k) cout << " " << v;
    cout << "\nBoth valid: " << (valid(g, r.order) && valid(g, k) ? "yes" : "NO") << "\n";
}
