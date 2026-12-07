// src/fleet.cpp

#include "fleet.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace {

constexpr double kTrailStep = 4.0; // distance between breadcrumbs
constexpr std::size_t kMaxTrailPoints = 400;

// Leaders sail slightly under full trim so followers have headroom to catch up.
constexpr double kCruiseTrim = 0.85;
// How strongly sail trim reacts to spacing error (error is relative to desired spacing).
constexpr double kSpacingGain = 1.0;

double heading_to(Vec2 from, Vec2 to) {
    const Vec2 d = to - from;
    return std::atan2(d.y, d.x);
}

} // namespace

void Fleet::add_ship(Ship ship) {
    std::deque<Vec2> trail;
    trail.push_back(ship.position());
    trails_.push_back(std::move(trail));
    ships_.push_back(std::move(ship));
}

void Fleet::update(double delta_time, Vec2 wind, double desired_heading) {
    for (std::size_t i = 0; i < ships_.size(); ++i) {
        Ship &ship = ships_[i];

        if (i == 0) {
            ship.steer_toward(desired_heading);
            ship.set_sail_trim(kCruiseTrim);
        } else {
            const Ship &leader = ships_[i - 1];

            // Steer along the path the leader actually sailed, not straight at the leader.
            // This keeps followers out of the wind's "in irons" zone and stops corner cutting.
            const Vec2 target = trail_point(i - 1, spacing_);
            ship.steer_toward(heading_to(ship.position(), target));

            // Too far back: let out more sail. Too close: ease off.
            const double gap = (leader.position() - ship.position()).length();
            const double trim = kCruiseTrim + (kSpacingGain * (gap - spacing_) / spacing_);
            ship.set_sail_trim(std::clamp(trim, 0.0, 1.0));
        }

        ship.apply_wind(wind);
        ship.update(delta_time);
        record_trail(i);
    }
}

void Fleet::draw() const {
    for (const Ship &ship : ships_) { ship.draw(); }
}

Vec2 Fleet::trail_point(std::size_t leader_index, double distance) const {
    const std::deque<Vec2> &trail = trails_[leader_index];

    // Walk backward along the path from the leader's current position.
    Vec2 prev = ships_[leader_index].position();
    double remaining = distance;
    for (auto it : std::views::reverse(trail)) {
        const double seg = (prev - it).length();
        if (seg >= remaining && seg > 0.0) {
            const double t = remaining / seg;
            return prev + ((it - prev) * t);
        }
        remaining -= seg;
        prev = it;
    }
    return trail.front(); // trail shorter than requested distance
}

void Fleet::record_trail(std::size_t index) {
    std::deque<Vec2> &trail = trails_[index];
    const Vec2 pos = ships_[index].position();
    if ((pos - trail.back()).length() >= kTrailStep) {
        trail.push_back(pos);
        if (trail.size() > kMaxTrailPoints) { trail.pop_front(); }
    }
}
