// src/fleet.hpp

#pragma once

#include <cstddef>
#include <deque>
#include <vector>

#include "ship.hpp"
#include "vec.hpp"

// A fleet in "line ahead" formation: ship 0 is the flagship (player controlled),
// and every other ship follows the ship directly in front of it.
class Fleet {
public:
    explicit Fleet(double spacing = 60.0) : spacing_(spacing) {}

    void add_ship(Ship ship);

    // desired_heading only applies to the flagship. Followers steer themselves.
    void update(double delta_time, Vec2 wind, double desired_heading);
    void draw() const;

    [[nodiscard]] bool empty() const { return ships_.empty(); }
    [[nodiscard]] const Ship &flagship() const { return ships_.front(); }
    [[nodiscard]] const std::vector<Ship> &ships() const { return ships_; }

private:
    // Point on the leader's path that is `distance` behind the leader.
    [[nodiscard]] Vec2 trail_point(std::size_t leader_index, double distance) const;
    void record_trail(std::size_t index);

    std::vector<Ship> ships_;
    // Breadcrumbs each ship has left behind. Newest point is at the back.
    std::vector<std::deque<Vec2>> trails_;

    double spacing_; // desired gap between ships, in pixels
};
