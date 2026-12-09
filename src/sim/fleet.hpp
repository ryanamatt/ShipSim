// src/sim/fleet.hpp

#pragma once

#include <cstddef>
#include <deque>
#include <vector>

#include "sim/ship.hpp"
#include "core/vec.hpp"

// A fleet in "line ahead": ship 0 is the flagship (player controlled). It lays down
// a single track, and follower i keeps station i * spacing behind it ALONG that track.
class Fleet {
public:
    explicit Fleet(double spacing = 60.0) : spacing_(spacing) {}

    // Add the flagship first, then each follower astern of the previous one.
    void add_ship(Ship ship);

    // desired_heading only applies to the flagship. Followers steer themselves.
    void update(double delta_time, Vec2 wind, double desired_heading);
    void draw() const;

    [[nodiscard]] bool empty() const { return ships_.empty(); }
    [[nodiscard]] const Ship &flagship() const { return ships_.front(); }
    [[nodiscard]] const std::vector<Ship> &ships() const { return ships_; }

private:
    struct TrackPoint {
        Vec2 pos;
        double s; // distance along the track
    };

    // Distance along the track of the flagship's current position.
    [[nodiscard]] double head_s() const;
    // Position at distance s. Past the flagship, extends along its heading.
    [[nodiscard]] Vec2 point_at(double s) const;
    // Moves a follower's progress forward to the nearest point of the track.
    [[nodiscard]] double advance(double s, Vec2 pos) const;

    void extend_track();
    void prune_track();

    std::vector<Ship> ships_;
    std::vector<double> progress_; // each ship's distance along the track
    std::deque<TrackPoint> track_; // oldest at the front

    double spacing_; // desired gap between ships, in pixels
};
