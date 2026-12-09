// src/sim/fleet.cpp

#include "sim/fleet.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace {

constexpr double kTrackStep = 4.0;   // distance between track points
constexpr double kLookahead = 35.0;  // how far up the track a follower aims
constexpr double kSearchAhead = 40.0;
constexpr std::size_t kMaxTrackPoints = 2000;

// The flagship sails well under full trim so followers have speed in hand.
constexpr double kCruiseTrim = 0.65;
constexpr double kStationGain = 0.8; // trim per spacing of station error
constexpr double kSpeedGain = 0.03;  // trim per px/s slower than the flagship

} // namespace

void Fleet::add_ship(Ship ship) {
    const Vec2 pos = ship.position();
    double s = 0.0;
    if (!track_.empty()) {
        // Extend the initial track backward to the new ship.
        s = track_.front().s - (track_.front().pos - pos).length();
    }
    track_.push_front({.pos = pos, .s = s});
    progress_.push_back(s);
    ships_.push_back(std::move(ship));
}

void Fleet::update(double delta_time, Vec2 wind, double desired_heading) {
    if (ships_.empty()) { return; }

    // Flagship: shorten sail if anyone has fallen well astern.
    double worst_lag = 0.0;
    for (std::size_t i = 1; i < ships_.size(); ++i) {
        const double station = head_s() - (static_cast<double>(i) * spacing_);
        worst_lag = std::max(worst_lag, station - progress_[i]);
    }
    const double wait = std::clamp(1.0 - ((worst_lag - (0.5 * spacing_)) / (3.0 * spacing_)), 0.4, 1.0);

    Ship &flag = ships_.front();
    flag.steer_toward(desired_heading);
    flag.set_sail_trim(kCruiseTrim * wait);
    flag.apply_wind(wind);
    flag.update(delta_time);
    extend_track();
    progress_[0] = head_s();

    for (std::size_t i = 1; i < ships_.size(); ++i) {
        Ship &ship = ships_[i];
        progress_[i] = advance(progress_[i], ship.position());

        // Steering: chase a point a little way UP the track from where we are.
        const Vec2 aim = point_at(progress_[i] + kLookahead) - ship.position();
        ship.steer_toward(std::atan2(aim.y, aim.x));

        // Sail trim: hold station relative to the flagship, so errors don't pile up down the line.
        const double error = (head_s() - (static_cast<double>(i) * spacing_)) - progress_[i];
        double trim = (kCruiseTrim * wait) + (kStationGain * error / spacing_) +
                      (kSpeedGain * (flag.speed() - ship.speed()));

        // Never run up the stern of the ship ahead.
        if (progress_[i - 1] - progress_[i] < 0.7 * spacing_) { trim = 0.0; }

        ship.set_sail_trim(trim); // clamps to [0, 1]
        ship.apply_wind(wind);
        ship.update(delta_time);
    }

    prune_track();
}

void Fleet::draw() const {
    for (const Ship &ship : ships_) { ship.draw(); }
}

double Fleet::head_s() const {
    return track_.back().s + (ships_.front().position() - track_.back().pos).length();
}

Vec2 Fleet::point_at(double s) const {
    const Ship &flag = ships_.front();
    const double head = head_s();
    if (s >= head) { return flag.position() + (Vec2::from_angle(flag.heading()) * (s - head)); }
    if (s <= track_.front().s) { return track_.front().pos; }

    TrackPoint next{.pos = flag.position(), .s = head};
    for (const auto &it : std::views::reverse(track_)) {
        if (it.s <= s) {
            const double t = (s - it.s) / (next.s - it.s);
            return it.pos + ((next.pos - it.pos) * t);
        }
        next = it;
    }
    return track_.front().pos;
}

double Fleet::advance(double s, Vec2 pos) const {
    // Only search a short window ahead: progress never goes backward, and a
    // track that crosses itself can't make a ship jump to the wrong leg.
    double best_s = s;
    double best_dist = point_at(s).distance_to(pos);
    const double limit = std::min(s + kSearchAhead, head_s());
    const int steps = static_cast<int>(limit - s);
    for (int i = 1; i < steps; ++i) {
        const double probe = s + static_cast<double>(i);
        const double dist = point_at(probe).distance_to(pos);
        if (dist < best_dist) {
            best_dist = dist;
            best_s = probe;
        }
    }
    return best_s;
}

void Fleet::extend_track() {
    const Vec2 pos = ships_.front().position();
    const double step = (pos - track_.back().pos).length();
    if (step >= kTrackStep) { track_.push_back({.pos = pos, .s = track_.back().s + step}); }
}

void Fleet::prune_track() {
    const double oldest_needed = *std::ranges::min_element(progress_);
    while (track_.size() > 1 && (track_[1].s < oldest_needed || track_.size() > kMaxTrackPoints)) {
        track_.pop_front();
    }
}
