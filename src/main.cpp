// src/main.cpp

#include "raylib.h"

#include <iostream>

#include "ship.hpp"

int main() {
    InitWindow(800, 600, "1700-1800 Ship Simulation");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Ship Simulation", 400, 300, 20, LIGHTGRAY);
        EndDrawing();
    }

    Ship ship("HMS Victory", 104, 100);

    std::cout << ship << "\n";

    return 0;
}
