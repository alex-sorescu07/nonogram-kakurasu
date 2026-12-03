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
using Grid = array<array<bool, N>, N>;   // true = casuta neagra
using Sums = array<int, N>;
mt19937 rng{random_device{}()};

struct Puzzle {
    Grid solution{};
    Sums rows{}, cols{};
};

void computeSums(const Grid& g, Sums& rows, Sums& cols) {
    rows.fill(0);
    cols.fill(0);
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (g[r][c]) {
                rows[r] += c + 1;
                cols[c] += r + 1;
            }
}

// Numara solutiile prin backtracking rand cu rand, oprindu-se la 2.
void countRec(int r, int c, Grid& g, const Sums& rows, const Sums& cols, int& count) {
    if (count > 1) return;
    if (c == N) {                               // rand complet: verificam suma lui
        int s = 0;
        for (int j = 0; j < N; ++j) if (g[r][j]) s += j + 1;
        if (s != rows[r]) return;
        c = 0;
        ++r;
    }
    if (r == N) {                               // tabla completa: verificam coloanele
        Sums r2, c2;
        computeSums(g, r2, c2);
        if (c2 == cols) ++count;
        return;
    }
    for (bool v : {false, true}) {
        g[r][c] = v;
        countRec(r, c + 1, g, rows, cols, count);
    }
    g[r][c] = false;
}

int countSolutions(const Sums& rows, const Sums& cols) {
    Grid g{};
    int count = 0;
    countRec(0, 0, g, rows, cols, count);
    return count;
}

Puzzle generate() {
    while (true) {
        Puzzle p;
        int filled = 0;
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) {
                p.solution[r][c] = rng() % 2;
                if (p.solution[r][c]) ++filled;
            }
        if (filled < 4) continue;               // evita table prea goale
        computeSums(p.solution, p.rows, p.cols);
        if (countSolutions(p.rows, p.cols) == 1) return p;   // solutie unica
    }
}

void print(const Puzzle& p, const Grid& cur) {
    cout << "\n      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << c + 1;
    cout << "\n";
    for (int r = 0; r < N; ++r) {
        cout << "   " << r + 1 << "  ";
        for (int c = 0; c < N; ++c)
            cout << setw(3) << (cur[r][c] ? '#' : '.');
        cout << "  = " << p.rows[r] << "\n";
    }
    cout << "      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << p.cols[c];
    cout << "\n";
}
}  // namespace

void playKakurasu() {
    Puzzle p = generate();
    Grid cur{};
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
            cur[row - 1][col - 1] = !cur[row - 1][col - 1];
        else
            cout << "Comanda invalida.\n";
    }
}