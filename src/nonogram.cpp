
#include "nonogram.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
using namespace std;

namespace {
constexpr int N = 15;
using Grid = array<array<bool, N>, N>;
using Counts = array<int, N>;
mt19937 rng{random_device{}()};

int rnd(int a, int b) { return uniform_int_distribution<int>(a, b)(rng); }

struct Box { int r0, c0, r1, c1; };  // r1, c1 inclusiv

// true daca intre cele doua casete exista cel putin o linie/coloana libera
bool apart(const Box& a, const Box& b) {
    return a.r1 < b.r0 - 1 || b.r1 < a.r0 - 1 ||
           a.c1 < b.c0 - 1 || b.c1 < a.c0 - 1;
}

void fillBox(Grid& g, const Box& b) {
    for (int r = b.r0; r <= b.r1; ++r)
        for (int c = b.c0; c <= b.c1; ++c) g[r][c] = true;
}

Box randomBox(int h, int w) {
    int r0 = rnd(0, N - h), c0 = rnd(0, N - w);
    return {r0, c0, r0 + h - 1, c0 + w - 1};
}

bool hasBlackNear(const Grid& g, int r, int c) {  // casuta + cei 8 vecini
    for (int dr = -1; dr <= 1; ++dr)
        for (int dc = -1; dc <= 1; ++dc) {
            int rr = r + dr, cc = c + dc;
            if (rr >= 0 && rr < N && cc >= 0 && cc < N && g[rr][cc]) return true;
        }
    return false;
}

void computeCounts(const Grid& g, Counts& rows, Counts& cols) {
    rows.fill(0);
    cols.fill(0);
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (g[r][c]) { ++rows[r]; ++cols[c]; }
}

// Returneaza "" daca tabla respecta regulile formelor, altfel mesajul erorii.
// Zonele negre se calculeaza cu vecinatate pe 8 directii: orice casuta care
// atinge o forma devine parte din ea, deci forma nu mai e dreptunghi plin.
string checkShapes(const Grid& g) {
    bool seen[N][N] = {};
    int squares = 0, rects = 0;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c) {
            if (!g[r][c] || seen[r][c]) continue;
            int minR = r, maxR = r, minC = c, maxC = c, size = 0;
            vector<pair<int, int>> st{{r, c}};
            seen[r][c] = true;
            while (!st.empty()) {
                auto [cr, cc] = st.back();
                st.pop_back();
                ++size;
                minR = min(minR, cr); maxR = max(maxR, cr);
                minC = min(minC, cc); maxC = max(maxC, cc);
                for (int dr = -1; dr <= 1; ++dr)
                    for (int dc = -1; dc <= 1; ++dc) {
                        int nr = cr + dr, nc = cc + dc;
                        if (nr >= 0 && nr < N && nc >= 0 && nc < N &&
                            g[nr][nc] && !seen[nr][nc]) {
                            seen[nr][nc] = true;
                            st.push_back({nr, nc});
                        }
                    }
            }
            int h = maxR - minR + 1, w = maxC - minC + 1;
            if (size != h * w || size < 2) continue;   // nu e dreptunghi plin
            if (h == w) ++squares; else ++rects;
        }
    if (squares != 1) return "Trebuie sa existe exact un patrat plin (latura >= 2), separat de restul.";
    if (rects != 1) return "Trebuie sa existe exact un dreptunghi plin (nepatrat), separat de restul.";
    return "";
}

struct Puzzle {
    Grid solution{};
    Counts rows{}, cols{};
};

Puzzle generate() {
    Puzzle p;
    Grid& g = p.solution;

    int s = rnd(2, 5);
    Box square = randomBox(s, s);
    fillBox(g, square);

    int h, w;
    do { h = rnd(1, 7); w = rnd(1, 7); } while (h == w);
    Box rect;
    do { rect = randomBox(h, w); } while (!apart(square, rect));
    fillBox(g, rect);

    // casute negre in plus, care nu ating nimic deja negru
    int extras = rnd(6, 16);
    for (int tries = 0; tries < 500 && extras > 0; ++tries) {
        int r = rnd(0, N - 1), c = rnd(0, N - 1);
        if (!hasBlackNear(g, r, c)) { g[r][c] = true; --extras; }
    }
    computeCounts(g, p.rows, p.cols);
    return p;
}

void print(const Puzzle& p, const Grid& cur) {
    cout << "\n      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << c + 1;
    cout << "\n      ";
    for (int c = 0; c < N; ++c) cout << setw(3) << p.cols[c];
    cout << "\n";
    for (int r = 0; r < N; ++r) {
        cout << setw(3) << r + 1 << " |" << setw(2) << p.rows[r] << " ";
        for (int c = 0; c < N; ++c) cout << setw(3) << (cur[r][c] ? '#' : '.');
        cout << "\n";
    }
}

// Mesaj gol = tabla corecta
string checkAll(const Puzzle& p, const Grid& cur) {
    Counts r, c;
    computeCounts(cur, r, c);
    if (r != p.rows || c != p.cols) return "Numarul de casute negre nu corespunde indiciilor.";
    return checkShapes(cur);
}
}  // namespace

void playNonogram() {
    Puzzle p = generate();
    Grid cur{};
    string line;
    cout << "\n--- NONOGRAM 15x15 ---\n"
            "Numerele indica cate casute negre are fiecare rand/coloana.\n"
            "Tabla are un patrat plin si un dreptunghi plin, separate de orice alta casuta neagra.\n"
            "Comenzi: 'r c' schimba o casuta | 'check' verifica | 'show' solutia | 'q' iesire\n";
    while (true) {
        print(p, cur);
        cout << "> ";
        if (!getline(cin, line) || line == "q") return;
        if (line == "show") { print(p, p.solution); return; }
        if (line == "check") {
            string err = checkAll(p, cur);
            if (err.empty()) { cout << "\nBravo, ai rezolvat puzzle-ul!\n"; return; }
            cout << err << "\n";
            continue;
        }
        istringstream in(line);
        int row, col;
        if (in >> row >> col && row >= 1 && row <= N && col >= 1 && col <= N)
            cur[row - 1][col - 1] = !cur[row - 1][col - 1];
        else
            cout << "Comanda invalida.\n";
    }
}