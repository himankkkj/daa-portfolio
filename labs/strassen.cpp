// Strassen's matrix multiplication, checked against the conventional method.
// Input: n, then the n*n values of A, then the n*n values of B.
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include "common.h"
using namespace std;

using Matrix = vector<vector<long long>>;

long long multiplications = 0;

Matrix zero(int n) { return Matrix(n, vector<long long>(n, 0)); }

// X + sign * Y
Matrix combine(const Matrix& X, const Matrix& Y, int sign) {
    int n = X.size();
    Matrix R = zero(n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) R[i][j] = X[i][j] + sign * Y[i][j];
    return R;
}

// Conventional O(n^3) method.
Matrix conventional(const Matrix& A, const Matrix& B) {
    int n = A.size();
    Matrix C = zero(n);
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < n; ++k)
            for (int j = 0; j < n; ++j) C[i][j] += A[i][k] * B[k][j];
    multiplications += 1LL * n * n * n;
    return C;
}

// Copy an h*h block starting at (r, c).
Matrix block(const Matrix& M, int r, int c, int h) {
    Matrix R = zero(h);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < h; ++j) R[i][j] = M[r + i][c + j];
    return R;
}

// Recursive Strassen; n is a power of two.
Matrix strassen(const Matrix& A, const Matrix& B, int cutoff, bool trace = false) {
    int n = A.size();
    if (n <= cutoff) return conventional(A, B);
    int h = n / 2;

    Matrix a = block(A, 0, 0, h), b = block(A, 0, h, h);
    Matrix c = block(A, h, 0, h), d = block(A, h, h, h);
    Matrix e = block(B, 0, 0, h), f = block(B, 0, h, h);
    Matrix g = block(B, h, 0, h), k = block(B, h, h, h);

    // Seven products
    Matrix M[8];
    M[1] = strassen(combine(a, d, 1), combine(e, k, 1), cutoff);
    M[2] = strassen(combine(c, d, 1), e, cutoff);
    M[3] = strassen(a, combine(f, k, -1), cutoff);
    M[4] = strassen(d, combine(g, e, -1), cutoff);
    M[5] = strassen(combine(a, b, 1), k, cutoff);
    M[6] = strassen(combine(c, a, -1), combine(e, f, 1), cutoff);
    M[7] = strassen(combine(b, d, -1), combine(g, k, 1), cutoff);
    if (trace)
        for (int i = 1; i <= 7; ++i) cout << "M" << i << " = " << M[i][0][0] << "\n";

    Matrix C = zero(n);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < h; ++j) {
            C[i][j] = M[1][i][j] + M[4][i][j] - M[5][i][j] + M[7][i][j];
            C[i][j + h] = M[3][i][j] + M[5][i][j];
            C[i + h][j] = M[2][i][j] + M[4][i][j];
            C[i + h][j + h] = M[1][i][j] - M[2][i][j] + M[3][i][j] + M[6][i][j];
        }
    return C;
}

// Pad to a power of two, multiply, trim.
Matrix strassenAnySize(Matrix A, Matrix B, int cutoff, bool trace = false) {
    int n = A.size(), m = 1;
    while (m < n) m *= 2;
    for (Matrix* X : {&A, &B}) {
        X->resize(m);
        for (auto& row : *X) row.resize(m, 0);
    }
    Matrix C = strassen(A, B, cutoff, trace);
    C.resize(n);
    for (auto& row : C) row.resize(n);
    return C;
}

void benchmark() {
    cout << "n,conventional_ms,strassen_ms,conventional_mults,strassen_mults\n";
    mt19937 rng(42);
    for (int n : {64, 128, 256, 512, 1024}) {
        Matrix A = zero(n), B = zero(n), C1, C2;
        for (Matrix* X : {&A, &B})
            for (auto& row : *X)
                for (auto& v : row) v = rng() % 100;
        int runs = n <= 256 ? 9 : 3;
        double t1 = medianMs(runs, [&] { multiplications = 0; C1 = conventional(A, B); });
        long long m1 = multiplications;
        double t2 = medianMs(runs, [&] { multiplications = 0; C2 = strassen(A, B, 64); });
        if (C1 != C2) { cerr << "results differ\n"; exit(1); }
        cout << n << "," << t1 << "," << t2 << "," << m1 << "," << multiplications << "\n";
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "bench") { benchmark(); return 0; }

    int n;
    if (!(cin >> n) || n < 1) { cout << "Invalid size: n must be at least 1\n"; return 0; }
    Matrix A = zero(n), B = zero(n);
    for (Matrix* X : {&A, &B})
        for (auto& row : *X)
            for (auto& v : row)
                if (!(cin >> v)) { cout << "Invalid input: not enough numbers\n"; return 0; }

    Matrix check = conventional(A, B);
    long long conventionalCount = multiplications;
    multiplications = 0;
    Matrix C = strassenAnySize(A, B, 1, mode == "trace" && n == 2);

    cout << "Product:\n";
    for (auto& row : C) {
        for (size_t j = 0; j < row.size(); ++j) cout << (j ? " " : "") << row[j];
        cout << "\n";
    }
    cout << "Scalar multiplications: Strassen " << multiplications << ", conventional "
         << conventionalCount << "\n";
    cout << "Matches conventional method: " << (C == check ? "yes" : "NO") << "\n";
}
