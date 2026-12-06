// src/main.cpp

#include <iostream>

#include "ship.hpp"

int main() {
    Ship ship("HMS Victory", 104, 100);

    std::cout << ship << "\n";

    return 0;
}
