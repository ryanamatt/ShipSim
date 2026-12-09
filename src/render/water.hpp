// src/render/water.hpp

#pragma once

#include <deque>
#include <vector>

#include "raylib.h"

#include "sim/ship.hpp"
#include "core/vec.hpp"

// The sea surface: wind driven wave crests and a foam wake behind every ship.
// Purely visual, it has no effect on the physics.
class Water {
public:
    void update(double delta_time, Vec2 wind, const std::vector<const Ship *> &ships);

    // Call inside BeginMode2D, before drawing the ships.
    void draw(const Camera2D &camera) const;

private:
    struct WakePoint {
        Vec2 pos;
        Vec2 side;    // unit vector across the ship's track
        double age;   // seconds
        float strength; // [0, 1], faster ships leave brighter foam
    };

    void draw_waves(const Camera2D &camera) const;
    void draw_wakes() const;

    std::vector<std::deque<WakePoint>> wakes_; // one per ship
    Vec2 wind_;
    Vec2 drift_; // how far the surface has been carried downwind
    double time_ = 0.0;
};
