#include <iostream>
#include <string>
#include "kakurasu.h"

int main() {
    std::string line;
    while (true) {
        std::cout << "\n=== PUZZLE GAME ===\n"
                  << "1. Kakurasu (4x4)\n"
                  << "0. Iesire\n> ";
        if (!std::getline(std::cin, line)) break;
        else if (line == "1") playKakurasu();
        else if (line == "0") break;
    }
    return 0;
}
