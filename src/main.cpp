#include <iostream>
#include <string>
#include "kakurasu.h"
#include "nonogram.h"


int main() {
    std::string line;
    while (true) {
        std::cout << "\n=== PUZZLE GAME ===\n"
                  << "1. Nonogram (15x15)\n"
                  << "2. Kakurasu (4x4)\n"
                  << "0. Iesire\n> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "1") playNonogram();
        else if (line == "2") playKakurasu();
        else if (line == "0") break;
    }
    return 0;
}
