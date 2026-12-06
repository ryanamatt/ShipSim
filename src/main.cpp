// src/main.cpp

#include "raylib.h"

#include "ship.hpp"

int main() {
    InitWindow(800, 600, "1700-1800 Ship Simulation");
    SetTargetFPS(60);

    Ship ship("HMS Victory", 104, 100, {.x = 100.0, .y = 300.0});
    const Vec2 wind_force = {.x = 50.0, .y = 0.0};

    while (!WindowShouldClose()) {
        double dt = GetFrameTime();

        ship.apply_force(wind_force);
        ship.update(dt);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Ship Simulation", 10, 10, 20, LIGHTGRAY);

        ship.draw();

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
