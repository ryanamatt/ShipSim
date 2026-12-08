// src/main.cpp

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <numbers>
#include <random>

#include "raylib.h"

#include "camera.hpp"
#include "color.hpp"
#include "fleet.hpp"
#include "ship.hpp"
#include "wanderer.hpp"

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kMaxFrameTime = 0.05; // clamp spikes so physics stays stable
constexpr std::size_t kWakeLength = 240;
constexpr int kWidth = 1280;
constexpr int kHeight = 800;

// Wind that slowly changes direction and gusts in strength.
struct WindModel {
    double direction = 0.0; // radians, direction the wind blows TOWARD
    double base_speed = 50.0;
    double time = 0.0;
    double drift = 0.05; // radians per sqrt(second) of random walk

    std::mt19937 rng{std::random_device{}()};
    std::normal_distribution<double> jitter{0.0, 1.0};

    void update(double dt) {
        time += dt;
        direction += jitter(rng) * drift * std::sqrt(dt);
    }

    [[nodiscard]] Vec2 current() const {
        // Two slow sine waves give smooth, non-repeating-looking gusts.
        const double gust = 1.0 + (0.2 * std::sin(0.7 * time)) + (0.1 * std::sin((1.9 * time) + 1.0));
        const Vec2 dir = {.x = std::cos(direction), .y = std::sin(direction)};
        return dir * (base_speed * gust);
    }
};

void draw_compass(const Vec2 &wind, Vector2 center, float radius) {
    // Dial
    DrawCircleV(center, radius, Fade(LIGHTGRAY, 0.4F));
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), radius, DARKGRAY);
    DrawText("N", static_cast<int>(center.x) - 5, static_cast<int>(center.y - radius) - 18, 16, DARKGRAY);

    // Nothing to draw if there is no wind
    const double speed = wind.length();
    if (speed == 0.0) { return; }

    // Unit vector in the wind direction
    const Vec2 dir = wind / speed;
    const double arrow_len = radius * 0.8;

    const Vector2 tip = {
        .x = center.x + static_cast<float>(dir.x * arrow_len),
        .y = center.y + static_cast<float>(dir.y * arrow_len),
    };
    DrawLineEx(center, tip, 3.0F, RED);

    // Arrowhead: two short lines swept back from the tip
    const double head_len = radius * 0.3;
    for (const double angle : {2.6, -2.6}) {
        Vec2 back = dir;
        back.rotate(angle);
        back *= head_len;
        const Vector2 end = {
            .x = tip.x + static_cast<float>(back.x),
            .y = tip.y + static_cast<float>(back.y),
        };
        DrawLineEx(tip, end, 3.0F, RED);
    }

    DrawCircleV(center, 4.0F, DARKGRAY);
}

void draw_wake(const std::deque<Vector2> &wake) {
    for (std::size_t i = 1; i < wake.size(); ++i) {
        const float age = static_cast<float>(i) / static_cast<float>(wake.size());
        DrawLineV(wake[i - 1], wake[i], Fade(SKYBLUE, age));
    }
}

// World-space grid covering the visible area, so camera movement is easy to see.
void draw_sea_grid(const Camera2D &camera) {
    constexpr float kCell = 100.0F;
    const Vector2 min = GetScreenToWorld2D({.x = 0.0F, .y = 0.0F}, camera);
    const Vector2 max = GetScreenToWorld2D(
        {.x = static_cast<float>(GetScreenWidth()), .y = static_cast<float>(GetScreenHeight())}, camera);
    const Color line = Fade(LIGHTGRAY, 0.5F);

    const int min_col = static_cast<int>(std::floor(min.x / kCell));
    const int max_col = static_cast<int>(std::floor(max.x / kCell));
    for (int col = min_col; col <= max_col; ++col) {
        const float x = static_cast<float>(col) * kCell;
        DrawLineV({.x = x, .y = min.y}, {.x = x, .y = max.y}, line);
    }

    const int min_row = static_cast<int>(std::floor(min.y / kCell));
    const int max_row = static_cast<int>(std::floor(max.y / kCell));
    for (int row = min_row; row <= max_row; ++row) {
        const float y = static_cast<float>(row) * kCell;
        DrawLineV({.x = min.x, .y = y}, {.x = max.x, .y = y}, line);
    }
}

} // namespace

int main() {
    InitWindow(800, 600, "1700-1800 Ship Simulation");
    SetTargetFPS(60);

    struct ShipSpec {
        std::string name;
        int mass;   // e.g., tonnage or scaled weight
        int guns;     // gun count
        int hull;
    };

    Fleet fleet;
    const std::array<ShipSpec, 4> specs = {{
        {.name="HMS Victory", .mass=250, .guns=104, .hull=850},
        {.name="HMS Temeraire", .mass=200,  .guns=98, .hull=738},
        {.name="HMS Neptune", .mass=200,  .guns=98, .hull=750},
        {.name="HMS Conqueror", .mass=205, .guns=100, .hull=760},
    },};

    for (int i = 0; i < 4; ++i) {
        const auto& s = specs[i];
        fleet.add_ship(Ship(
            s.name,
            s.mass,
            s.guns,
            s.hull,
            {.x = 250.0 - (i * 60.0), .y = 300.0},
            Colors::BritishRed
        ));
    }

    // Start with the wind blowing down the screen (from the north), a beam reach for a ship heading east.
    WindModel wind;
    wind.direction = kPi / 2.0;

    Wanderer wanderer(kWidth, kHeight, std::random_device{}());
    std::deque<Vector2> wake;
    CameraController camera(fleet.flagship().position());

    while (!WindowShouldClose()) {
        const double dt = std::min(static_cast<double>(GetFrameTime()), kMaxFrameTime);

        wind.update(dt);
        const Vec2 wind_force = wind.current();

        const double desired_heading = wanderer.update(dt, fleet.flagship(), wind_force);
        fleet.update(dt, wind_force, desired_heading);

        const Vec2 pos = fleet.flagship().position();
        wake.push_back({.x = static_cast<float>(pos.x), .y = static_cast<float>(pos.y)});
        if (wake.size() > kWakeLength) { wake.pop_front(); }

        camera.update(dt, pos);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        // World space: moves and zooms with the camera.
        BeginMode2D(camera.get());
        draw_sea_grid(camera.get());
        draw_wake(wake);
        fleet.draw();
        EndMode2D();

        // Screen space (HUD): drawn last so it stays on top.
        DrawText("Ship Simulation", 10, 10, 20, LIGHTGRAY);
        DrawText("WASD / right drag: pan   Wheel: zoom   F: flagship", 10, 34, 16, LIGHTGRAY);
        DrawText(TextFormat("speed %.1f  heading %.0f deg  desired %.0f deg", fleet.flagship().speed(),
                            fleet.flagship().heading() * 180.0 / kPi, desired_heading * 180.0 / kPi),
                 10, 56, 16, DARKGRAY);


        draw_compass(wind_force, {.x = static_cast<float>(GetScreenWidth()) - 70.0F, .y = 70.0F}, 50.0F);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
