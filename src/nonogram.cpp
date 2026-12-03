#include "nonogram.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

namespace {
constexpr int N = 6;   // dimensiunea tablei
constexpr int K = 6;   // numarul de regiuni (daca generarea dureaza mult, incearca 5 sau 7)
using Regions = array<array<int, N>, N>;
using Grid = array<array<bool, N>, N>;   // true = casuta colorata
using Shape = vector<pair<int, int>>;    // lista de casute (rand, coloana)

const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};

mt19937 rng{random_device{}()};
int rnd(int a, int b) { return uniform_int_distribution<int>(a, b)(rng); }
bool inside(int r, int c) { return r >= 0 && r < N && c >= 0 && c < N; }

// ---------- forme ----------
Shape normalize(Shape s) {
    int mr = 100, mc = 100;
    for (auto& p : s) { mr = min(mr, p.first); mc = min(mc, p.second); }
    for (auto& p : s) { p.first -= mr; p.second -= mc; }
    sort(s.begin(), s.end());
    return s;
}

// toate rotirile + oglindirile unei forme, fara duplicate
vector<Shape> allOrientations(Shape s) {
    set<Shape> out;
    for (int refl = 0; refl < 2; ++refl) {
        for (int rot = 0; rot < 4; ++rot) {
            out.insert(normalize(s));
            for (auto& p : s) p = {p.second, -p.first};   // rotire 90 grade
        }
        for (auto& p : s) p.second = -p.second;            // oglindire
    }
    return {out.begin(), out.end()};
}

struct Placement {
    int type;      // 0=L, 1=I, 2=T, 3=S
    Shape cells;   // casutele formei
    Shape nb;      // vecinii formei (pe laterale), fara forma insasi
};

// ---------- regiuni ----------
bool makeRegions(Regions& reg) {
    for (auto& row : reg) row.fill(-1);
    for (int id = 0; id < K;) {                       // K seminte distincte
        int r = rnd(0, N - 1), c = rnd(0, N - 1);
        if (reg[r][c] == -1) reg[r][c] = id++;
    }
    int left = N * N - K;
    while (left > 0) {
        vector<array<int, 3>> cand;                    // {r, c, id regiune vecina}
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c) {
                if (reg[r][c] != -1) continue;
                for (int d = 0; d < 4; ++d) {
                    int nr = r + DR[d], nc = c + DC[d];
                    if (inside(nr, nc) && reg[nr][nc] != -1)
                        cand.push_back({r, c, reg[nr][nc]});
                }
            }
        auto pick = cand[rnd(0, (int)cand.size() - 1)];
        reg[pick[0]][pick[1]] = pick[2];
        --left;
    }
    vector<int> size(K, 0);
    for (auto& row : reg) for (int id : row) ++size[id];
    for (int s : size) if (s < 4) return false;        // regiune prea mica
    return true;
}

vector<vector<Placement>> buildPlacements(const Regions& reg) {
    Shape base[4] = {
        {{0,0},{1,0},{2,0},{2,1}},   // L
        {{0,0},{1,0},{2,0},{3,0}},   // I
        {{0,0},{0,1},{0,2},{1,1}},   // T
        {{0,1},{0,2},{1,0},{1,1}}    // S
    };
    vector<vector<Placement>> result(K);
    for (int t = 0; t < 4; ++t)
        for (const Shape& o : allOrientations(base[t]))
            for (int r0 = 0; r0 < N; ++r0)
                for (int c0 = 0; c0 < N; ++c0) {
                    bool ok = true;
                    int id = -1;
                    Shape cells;
                    for (auto [pr, pc] : o) {
                        int r = r0 + pr, c = c0 + pc;
                        if (r >= N || c >= N) { ok = false; break; }
                        if (id == -1) id = reg[r][c];
                        if (reg[r][c] != id) { ok = false; break; }
                        cells.push_back({r, c});
                    }
                    if (!ok) continue;

                    Grid inShape{}, isNb{};
                    for (auto [r, c] : cells) inShape[r][c] = true;
                    Shape nb;
                    for (auto [r, c] : cells)
                        for (int d = 0; d < 4; ++d) {
                            int nr = r + DR[d], nc = c + DC[d];
                            if (inside(nr, nc) && !inShape[nr][nc] && !isNb[nr][nc]) {
                                isNb[nr][nc] = true;
                                nb.push_back({nr, nc});
                            }
                        }
                    result[id].push_back({t, cells, nb});
                }
    return result;
}

// ---------- reguli globale ----------
bool connected(const Grid& g) {
    int total = 0, sr = -1, sc = -1;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (g[r][c]) { ++total; if (sr == -1) { sr = r; sc = c; } }
    if (total == 0) return true;

    Grid seen{};
    vector<pair<int, int>> st{{sr, sc}};
    seen[sr][sc] = true;
    int count = 1;
    while (!st.empty()) {
        auto [r, c] = st.back();
        st.pop_back();
        for (int d = 0; d < 4; ++d) {
            int nr = r + DR[d], nc = c + DC[d];
            if (inside(nr, nc) && g[nr][nc] && !seen[nr][nc]) {
                seen[nr][nc] = true;
                ++count;
                st.push_back({nr, nc});
            }
        }
    }
    return count == total;
}

// verifica doar blocurile 2x2 care contin casuta (r, c)
bool makesBlock2x2(const Grid& g, int r, int c) {
    for (int top = r - 1; top <= r; ++top)
        for (int left = c - 1; left <= c; ++left) {
            if (top < 0 || left < 0 || top + 1 >= N || left + 1 >= N) continue;
            if (g[top][left] && g[top][left + 1] && g[top + 1][left] && g[top + 1][left + 1])
                return true;
        }
    return false;
}

// ---------- rezolvator (backtracking) ----------
struct Solver {
    const vector<vector<Placement>>& pl;
    int found = 0;
    Grid solution{};
    Grid shaded{};
    int typeAt[N][N];   // tipul formei din casuta, sau -1

    explicit Solver(const vector<vector<Placement>>& p) : pl(p) {
        for (auto& row : typeAt) for (int& x : row) x = -1;
    }

    bool fits(const Placement& p) {
        // doua forme de acelasi tip nu se ating pe laterala
        for (auto [r, c] : p.nb)
            if (typeAt[r][c] == p.type) return false;
        // fara blocuri 2x2 (punem temporar forma)
        for (auto [r, c] : p.cells) shaded[r][c] = true;
        bool block = false;
        for (auto [r, c] : p.cells)
            if (makesBlock2x2(shaded, r, c)) { block = true; break; }
        for (auto [r, c] : p.cells) shaded[r][c] = false;
        return !block;
    }

    void rec(int region) {
        if (found >= 2) return;
        if (region == K) {
            if (connected(shaded)) {
                if (found == 0) solution = shaded;
                ++found;
            }
            return;
        }
        for (const Placement& p : pl[region]) {
            if (!fits(p)) continue;
            for (auto [r, c] : p.cells) { shaded[r][c] = true; typeAt[r][c] = p.type; }
            rec(region + 1);
            for (auto [r, c] : p.cells) { shaded[r][c] = false; typeAt[r][c] = -1; }
        }
    }
};

struct Puzzle {
    Regions regions{};
    Grid solution{};
};

Puzzle generate() {
    while (true) {
        Puzzle p;
        if (!makeRegions(p.regions)) continue;
        auto pl = buildPlacements(p.regions);
        bool empty = false;
        for (auto& v : pl) if (v.empty()) empty = true;
        if (empty) continue;
        Solver s(pl);
        s.rec(0);
        if (s.found == 1) { p.solution = s.solution; return p; }
    }
}

void print(const Puzzle& p, const Grid& cur) {
    cout << "\n     ";
    for (int c = 0; c < N; ++c) cout << c + 1 << ' ';
    cout << "\n";
    for (int r = 0; r < N; ++r) {
        cout << "  " << r + 1 << "  ";
        for (int c = 0; c < N; ++c)
            cout << (cur[r][c] ? '#' : char('a' + p.regions[r][c])) << ' ';
        cout << "\n";
    }
}
}  // namespace

void playNonogram() {
    cout << "\nSe genereaza puzzle-ul...\n";
    Puzzle p = generate();
    Grid cur{};
    string line;
    cout << "\n--- LITS 6x6 ---\n"
            "Literele a, b, c... marcheaza regiunile.\n"
            "In fiecare regiune coloreaza 4 casute lipite in forma L, I, T sau S.\n"
            "Toate casutele colorate trebuie sa fie conectate, fara blocuri 2x2,\n"
            "iar doua forme de acelasi tip nu se ating pe laterala.\n"
            "Comenzi: 'r c' schimba o casuta | 'show' solutia | 'q' iesire\n";
    while (true) {
        print(p, cur);
        if (cur == p.solution) { cout << "\nBravo, ai rezolvat puzzle-ul!\n"; return; }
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