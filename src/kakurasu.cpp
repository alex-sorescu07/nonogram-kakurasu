
#include "kakurasu.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
using namespace std;

namespace {
constexpr int N = 4;
using Sums = array<int, N>;
mt19937 rng{random_device{}()};

struct Puzzle {
    unsigned solution = 0;   // bit (r*N + c) = casuta neagra
    Sums rows{}, cols{};
};

void computeSums(unsigned mask, Sums& rows, Sums& cols) {
    rows.fill(0);
    cols.fill(0);
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (mask >> (r * N + c) & 1u) {
                rows[r] += c + 1;
                cols[c] += r + 1;
            }
}

// Numara solutiile prin brute force (2^16 table), oprindu-se la 2.
int countSolutions(const Sums& rows, const Sums& cols) {
    int count = 0;
    Sums r2, c2;
    for (unsigned m = 0; m < (1u << (N * N)); ++m) {
        computeSums(m, r2, c2);
        if (r2 == rows && c2 == cols && ++count > 1) return count;
    }
    return count;
}

Puzzle generate() {
    uniform_int_distribution<unsigned> dist(0, (1u << (N * N)) - 1);
    while (true) {
        Puzzle p;
        p.solution = dist(rng);
        if (__builtin_popcount(p.solution) < 4) continue; // evita table prea goale
        computeSums(p.solution, p.rows, p.cols);
        if (countSolutions(p.rows, p.cols) == 1) return p;  // doar solutie unica
    }
}

void print(const Puzzle& p, unsigned cur) {
    cout << "\n      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << c + 1;
    cout << "\n";
    for (int r = 0; r < N; ++r) {
        cout << "   " << r + 1 << "  ";
        for (int c = 0; c < N; ++c)
            cout << setw(3) << ((cur >> (r * N + c) & 1u) ? '#' : '.');
        cout << "  = " << p.rows[r] << "\n";
    }
    cout << "      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << p.cols[c];
    cout << "\n";
}
}  // namespace

void playKakurasu() {
    Puzzle p = generate();
    unsigned cur = 0;
    string line;
    cout << "\n--- KAKURASU ---\n"
            "Pe fiecare rand, suma pozitiilor (1-4) casutelor negre = numarul din dreapta.\n"
            "Pe fiecare coloana, suma numerelor de rand = numarul de jos.\n"
            "Comenzi: 'r c' schimba o casuta | 'show' solutia | 'q' iesire\n";
    while (true) {
        print(p, cur);
        Sums r, c;
        computeSums(cur, r, c);
        if (r == p.rows && c == p.cols) {
            cout << "\nBravo, ai rezolvat puzzle-ul!\n";
            return;
        }
        cout << "> ";
        if (!getline(cin, line) || line == "q") return;
        if (line == "show") { print(p, p.solution); return; }
        istringstream in(line);
        int row, col;
        if (in >> row >> col && row >= 1 && row <= N && col >= 1 && col <= N)
            cur ^= 1u << ((row - 1) * N + (col - 1));
        else
            cout << "Comanda invalida.\n";
    }
}
