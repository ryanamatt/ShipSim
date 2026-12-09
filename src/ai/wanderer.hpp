// src/ai/wanderer.hpp

#pragma once

#include <cstdint>
#include <random>

#include "sim/ship.hpp"
#include "core/vec.hpp"

// Autopilot for a flagship: sails between random waypoints inside a rectangle of sea,
// keeping clear of the edges and never pointing too close to the wind.
class Wanderer {
public:
    // The sea spans (0, 0) to (width, height). The same seed gives the same choices.
    Wanderer(double width, double height, std::uint32_t seed) : width_(width), height_(height), rng_(seed) {}

    // Returns the heading (radians) the flagship should try to hold this step.
    [[nodiscard]] double update(double delta_time, const Ship &flagship, Vec2 wind);

    [[nodiscard]] Vec2 waypoint() const { return waypoint_; }

private:
    void pick_waypoint(const Ship &ship, Vec2 wind);

    double width_;
    double height_;
    std::mt19937 rng_;

    Vec2 waypoint_;
    bool has_waypoint_ = false;
    double time_on_leg_ = 0.0;
    int tack_ = 1; // which side of the wind we beat on: +1 or -1
};

