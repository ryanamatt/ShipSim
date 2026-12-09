// src/main.cpp

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <span>
#include <vector>

#include "raylib.h"

#include "render/camera.hpp"
#include "core/color.hpp"
#include "sim/fleet.hpp"
#include "sim/ship.hpp"
#include "ai/wanderer.hpp"
#include "render/water.hpp"

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kMaxFrameTime = 0.05; // clamp spikes so physics stays stable
constexpr int kWidth = 1280;
constexpr int kHeight = 800;

struct ShipSpec {
    const char *name;
    double mass; // scaled tonnage
    int guns;
    int hull;
};

constexpr std::array<ShipSpec, 4> kBritishShips{{
    {.name = "HMS Victory", .mass = 250, .guns = 104, .hull = 850},
    {.name = "HMS Temeraire", .mass = 200, .guns = 98, .hull = 738},
    {.name = "HMS Neptune", .mass = 200, .guns = 98, .hull = 750},
    {.name = "HMS Conqueror", .mass = 205, .guns = 100, .hull = 760},
},};

constexpr std::array<ShipSpec, 4> kSpanishShips{{
    {.name = "Santisima Trinidad", .mass = 280, .guns = 136, .hull = 900},
    {.name = "Santa Ana", .mass = 240, .guns = 112, .hull = 820},
    {.name = "Principe de Asturias", .mass = 240, .guns = 112, .hull = 810},
    {.name = "San Juan Nepomuceno", .mass = 170, .guns = 74, .hull = 650},
},};

// Builds a fleet in line ahead: the first spec is the flagship at `start`,
// and each following ship sits one spacing further astern (to the west).
Fleet make_fleet(std::span<const ShipSpec> specs, Vec2 start, Colors color) {
    constexpr double kSpacing = 60.0;
    Fleet fleet(kSpacing);
    Vec2 pos = start;
    for (const ShipSpec &s : specs) {
        fleet.add_ship(Ship(s.name, s.mass, s.guns, s.hull, pos, color));
        pos.x -= kSpacing;
    }
    return fleet;
}

// A fleet and the autopilot that steers its flagship.
struct Navy {
    Fleet fleet;
    Wanderer wanderer;
    Colors color; // for the HUD
    double desired_heading = 0.0;
};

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
    DrawCircleV(center, radius, Fade(to_raylib_color(Colors::RayWhite), 0.85F));
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), radius, to_raylib_color(Colors::DarkGray));
    DrawText("N", static_cast<int>(center.x) - 5, static_cast<int>(center.y - radius) - 18, 16, to_raylib_color(Colors::RayWhite));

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
    DrawLineEx(center, tip, 3.0F, to_raylib_color(Colors::SignalRed));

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
        DrawLineEx(tip, end, 3.0F, to_raylib_color(Colors::SignalRed));
    }

    DrawCircleV(center, 4.0F, to_raylib_color(Colors::DarkGray));
}

} // namespace

int main() {
    InitWindow(800, 600, "1700-1800 Ship Simulation");
    SetTargetFPS(60);

    std::random_device seed;
    std::array<Navy, 2> navies{{
        {.fleet = make_fleet(kBritishShips, {.x = 250.0, .y = 250.0}, Colors::BritishRed),
         .wanderer = Wanderer(kWidth, kHeight, seed()),
         .color = Colors::BritishRed,},
        {.fleet = make_fleet(kSpanishShips, {.x = 250.0, .y = 500.0}, Colors::SpanishYellow),
         .wanderer = Wanderer(kWidth, kHeight, seed()),
         .color = Colors::SpanishYellow,},
    },};
    const Fleet &british = navies[0].fleet;

    // Start with the wind blowing down the screen (from the north), a beam reach for a ship heading east.
    WindModel wind;
    wind.direction = kPi / 2.0;

    Water water;
    CameraController camera(british.flagship().position());

    while (!WindowShouldClose()) {
        const double dt = std::min(static_cast<double>(GetFrameTime()), kMaxFrameTime);

        wind.update(dt);
        const Vec2 wind_force = wind.current();

        std::vector<const Ship *> all_ships;
        for (Navy &navy : navies) {
            navy.desired_heading = navy.wanderer.update(dt, navy.fleet.flagship(), wind_force);
            navy.fleet.update(dt, wind_force, navy.desired_heading);
            for (const Ship &ship : navy.fleet.ships()) { all_ships.push_back(&ship); }
        }

        water.update(dt, wind_force, all_ships);
        camera.update(dt, british.flagship().position());

        BeginDrawing();
        ClearBackground(to_raylib_color(Colors::SeaColor));
        // World space: moves and zooms with the camera.
        BeginMode2D(camera.get());
        water.draw(camera.get());
        for (const Navy &navy : navies) { navy.fleet.draw(); }
        EndMode2D();

        // Screen space (HUD): drawn last so it stays on top.
        DrawText("Ship Simulation", 10, 10, 20, to_raylib_color(Colors::RayWhite));
        DrawText("WASD / right drag: pan   Wheel: zoom   F: flagship", 10, 34, 16, to_raylib_color(Colors::LightGray));
        int hud_y = 56;
        for (const Navy &navy : navies) {
            const Ship &flag = navy.fleet.flagship();
            DrawText(TextFormat("speed %.1f  heading %.0f deg  desired %.0f deg", flag.speed(),
                                flag.heading() * 180.0 / kPi, navy.desired_heading * 180.0 / kPi),
                     10, hud_y, 16, to_raylib_color(navy.color));
            hud_y += 22;
        }

        draw_compass(wind_force, {.x = static_cast<float>(GetScreenWidth()) - 70.0F, .y = 70.0F}, 50.0F);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
