// src/render/water.cpp

#include "render/water.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "core/color.hpp"

namespace {

// Waves
constexpr double kCell = 45.0;        // roughly one wave per cell
constexpr double kDriftFactor = 0.25; // surface speed as a fraction of wind speed
constexpr double kCalmWind = 30.0;    // smallest waves at or below this
constexpr double kRoughWind = 70.0;   // biggest waves at or above this

// Wakes
constexpr double kWakeLife = 7.0;   // seconds
constexpr double kWakeSpread = 7.0; // how fast the V opens, px/s
constexpr double kWakeStep = 6.0;   // distance between wake points
constexpr double kSternOffset = 15.0;
constexpr double kHalfBeam = 7.0;

// Cheap repeatable random number in [0, 1), so waves need no stored state.
float hash01(int x, int y, int salt) {
    auto h = (static_cast<std::uint32_t>(x) * 374761393U) + (static_cast<std::uint32_t>(y) * 668265263U) +
             (static_cast<std::uint32_t>(salt) * 2246822519U);
    h = (h ^ (h >> 13U)) * 1274126177U;
    h ^= h >> 16U;
    return static_cast<float>(h & 0xFFFFFFU) / static_cast<float>(0x1000000U);
}

Vector2 to_vector2(Vec2 v) { return {.x = static_cast<float>(v.x), .y = static_cast<float>(v.y)}; }

} // namespace

void Water::update(double delta_time, Vec2 wind, const std::vector<const Ship *> &ships) {
    time_ += delta_time;
    wind_ = wind;
    const Vec2 carried = wind * (kDriftFactor * delta_time);
    drift_ += carried;

    wakes_.resize(ships.size());
    for (std::size_t i = 0; i < ships.size(); ++i) {
        auto &wake = wakes_[i];
        for (WakePoint &p : wake) {
            p.age += delta_time;
            p.pos += carried;
        }
        while (!wake.empty() && wake.front().age > kWakeLife) { wake.pop_front(); }

        const Ship &ship = *ships[i];
        const Vec2 forward = Vec2::from_angle(ship.heading());
        const Vec2 stern = ship.position() - (forward * kSternOffset);
        if (wake.empty() || stern.distance_to(wake.back().pos) >= kWakeStep) {
            const auto strength = static_cast<float>(std::clamp(ship.speed() / 30.0, 0.0, 1.0));
            wake.push_back({.pos = stern, .side = forward.perp(), .age = 0.0, .strength = strength});
        }
    }
}

void Water::draw(const Camera2D &camera) const {
    draw_waves(camera);
    draw_wakes();
}

void Water::draw_waves(const Camera2D &camera) const {
    const double speed = wind_.length();
    const double rough = std::clamp((speed - kCalmWind) / (kRoughWind - kCalmWind), 0.0, 1.0);
    const Vec2 downwind = wind_.normalized();
    const Vec2 across = downwind.perp(); // crests lie across the wind

    const Vector2 min = GetScreenToWorld2D({.x = 0.0F, .y = 0.0F}, camera);
    const Vector2 max = GetScreenToWorld2D(
        {.x = static_cast<float>(GetScreenWidth()), .y = static_cast<float>(GetScreenHeight())}, camera);

    // The wave grid slides with drift_, so find which cells are on screen now.
    const int min_col = static_cast<int>(std::floor((min.x - drift_.x) / kCell)) - 1;
    const int max_col = static_cast<int>(std::floor((max.x - drift_.x) / kCell)) + 1;
    const int min_row = static_cast<int>(std::floor((min.y - drift_.y) / kCell)) - 1;
    const int max_row = static_cast<int>(std::floor((max.y - drift_.y) / kCell)) + 1;

    for (int row = min_row; row <= max_row; ++row) {
        for (int col = min_col; col <= max_col; ++col) {
            // Each cell's wave swells, fades, then reappears somewhere else in the cell.
            const double period = 3.0 + (3.0 * hash01(col, row, 0));
            const double clock = (time_ / period) + hash01(col, row, 1);
            const int cycle = static_cast<int>(clock);
            const auto swell = static_cast<float>(std::sin((clock - cycle) * PI));

            const int salt = (cycle * 4) + 2;
            const Vec2 center = Vec2{.x = (static_cast<float>(col) + hash01(col, row, salt)) * kCell,
                                     .y = (static_cast<float>(row) + hash01(col, row, salt + 1)) * kCell,} +
                                drift_;

            const double half = (4.0 + (6.0 * rough)) * (0.6 + (0.4 * swell));
            const Vec2 tip = center + (downwind * (half * 0.45));
            const Vector2 left = to_vector2(center - (across * half));
            const Vector2 right = to_vector2(center + (across * half));

            // Stronger wind turns some crests into whitecaps.
            const bool whitecap = hash01(col, row, salt + 2) < (rough - 0.4) * 0.25;
            const Color color = whitecap
                                    ? Fade(to_raylib_color(Colors::RayWhite), 0.85F * swell)
                                    : Fade(to_raylib_color(Colors::SkyBlue), (0.25F + (0.3F * static_cast<float>(rough))) * swell);
            const float width = whitecap ? 2.5F : 1.5F;

            DrawLineEx(left, to_vector2(tip), width, color);
            DrawLineEx(to_vector2(tip), right, width, color);
        }
    }
}

void Water::draw_wakes() const {
    for (const auto &wake : wakes_) {
        for (std::size_t i = 1; i < wake.size(); ++i) {
            const WakePoint &a = wake[i - 1];
            const WakePoint &b = wake[i];
            const float fade = b.strength * static_cast<float>(std::max(0.0, 1.0 - (b.age / kWakeLife)));

            // Churned water directly astern, widening as it fades.
            DrawLineEx(to_vector2(a.pos), to_vector2(b.pos), 4.0F + static_cast<float>(b.age),
                       Fade(to_raylib_color(Colors::RayWhite), 0.2F * fade));

            // The two arms of the V.
            for (const double sign : {-1.0, 1.0}) {
                const Vec2 from = a.pos + (a.side * (sign * (kHalfBeam + (kWakeSpread * a.age))));
                const Vec2 to = b.pos + (b.side * (sign * (kHalfBeam + (kWakeSpread * b.age))));
                DrawLineEx(to_vector2(from), to_vector2(to), 1.5F, Fade(to_raylib_color(Colors::RayWhite), 0.6F * fade));
            }
        }
    }
}
