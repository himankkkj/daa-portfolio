// Skip list with insert, search and erase, compared with std::set.
// Input: one command per line: I key, S key, D key, or P to print every level.
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include "common.h"
using namespace std;

class SkipList {
    static const int MAX_LEVEL = 20;

    struct Node {
        int key;
        vector<Node*> next;
        Node(int k, int height) : key(k), next(height, nullptr) {}
    };

    Node head{0, MAX_LEVEL};
    int levels = 1;
    mt19937 rng{336};  // fixed seed

    int randomHeight() {  // coin flips
        int h = 1;
        while (h < MAX_LEVEL && (rng() & 1)) ++h;
        return h;
    }

    // before[i] = last node on level i with a smaller key
    Node* descend(int key, Node** before, bool trace = false) {
        Node* x = &head;
        for (int i = levels - 1; i >= 0; --i) {
            while (x->next[i] && x->next[i]->key < key) {
                x = x->next[i];
                if (trace) cout << "  level " << i << ": move right to " << x->key << "\n";
            }
            if (trace) {
                cout << "  level " << i << ": next is ";
                if (x->next[i]) cout << x->next[i]->key; else cout << "end";
                cout << (i ? ", go down\n" : ", stop\n");
            }
            before[i] = x;
        }
        return x->next[0];
    }

public:
    SkipList() = default;
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;
    ~SkipList() {
        for (Node* x = head.next[0]; x;) { Node* n = x->next[0]; delete x; x = n; }
    }

    bool contains(int key, bool trace = false) {
        Node* before[MAX_LEVEL];
        Node* x = descend(key, before, trace);
        return x && x->key == key;
    }

    bool insert(int key) {
        Node* before[MAX_LEVEL];
        Node* x = descend(key, before);
        if (x && x->key == key) return false;  // no duplicates
        int h = randomHeight();
        while (levels < h) before[levels++] = &head;
        Node* n = new Node(key, h);
        for (int i = 0; i < h; ++i) {  // link on each level
            n->next[i] = before[i]->next[i];
            before[i]->next[i] = n;
        }
        return true;
    }

    bool erase(int key) {
        Node* before[MAX_LEVEL];
        Node* x = descend(key, before);
        if (!x || x->key != key) return false;
        for (size_t i = 0; i < x->next.size(); ++i) before[i]->next[i] = x->next[i];
        delete x;
        while (levels > 1 && !head.next[levels - 1]) --levels;
        return true;
    }

    void print() {
        for (int i = levels - 1; i >= 0; --i) {
            cout << "L" << i << ":";
            for (Node* x = head.next[i]; x; x = x->next[i]) cout << " " << x->key;
            cout << "\n";
        }
    }
};

void benchmark() {
    cout << "n,skip_search_ms,set_search_ms,skip_insert_ms,set_insert_ms\n";
    mt19937 rng(42);
    for (int n : {10000, 20000, 40000, 80000, 160000}) {
        vector<int> keys(n), queries(n);
        for (int& k : keys) k = rng() % (4 * n);
        for (int& q : queries) q = rng() % (4 * n);
        double si = medianMs(5, [&] { SkipList s; for (int k : keys) s.insert(k); });
        double ti = medianMs(5, [&] { set<int> s; for (int k : keys) s.insert(k); });
        SkipList a;
        set<int> b;
        for (int k : keys) { a.insert(k); b.insert(k); }
        int hitA = 0, hitB = 0;
        double ss = medianMs(5, [&] { hitA = 0; for (int q : queries) hitA += a.contains(q); });
        double ts = medianMs(5, [&] { hitB = 0; for (int q : queries) hitB += b.count(q); });
        if (hitA != hitB) { cerr << "results differ\n"; exit(1); }
        cout << n << "," << ss << "," << ts << "," << si << "," << ti << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    SkipList s;
    char op;
    int key;
    while (cin >> op) {
        if (op == 'P') { s.print(); continue; }
        if (!(cin >> key)) { cout << "Missing key\n"; return 0; }
        if (op == 'I') cout << "insert " << key << ": " << (s.insert(key) ? "added" : "already present") << "\n";
        else if (op == 'D') cout << "erase " << key << ": " << (s.erase(key) ? "removed" : "not found") << "\n";
        else if (op == 'S') {
            if (mode == "trace") cout << "searching " << key << "\n";
            bool found = s.contains(key, mode == "trace");
            cout << "search " << key << ": " << (found ? "found" : "not found") << "\n";
        } else cout << "Unknown command " << op << "\n";
    }
}
