// src/ai/wanderer.cpp

#include "ai/wanderer.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {

constexpr double kPi = std::numbers::pi;

constexpr double kMargin = 200.0;        // waypoints stay this far from the edges
constexpr double kArriveRadius = 60.0;   // close enough, pick the next one
constexpr double kMaxLegTime = 30.0;     // give up on a waypoint after this long
constexpr double kMinLeg = 200.0;        // avoid tiny, twitchy legs
constexpr double kClosestToWind = 55.0 * kPi / 180.0;
constexpr double kTackHysteresis = 10.0 * kPi / 180.0;
constexpr int kCandidates = 40;

double wrap_angle(double angle) { return std::remainder(angle, 2.0 * kPi); }

double bearing(Vec2 v) { return std::atan2(v.y, v.x); }

} // namespace

double Wanderer::update(double delta_time, const Ship &flagship, Vec2 wind) {
    time_on_leg_ += delta_time;

    const bool arrived = flagship.position().distance_to(waypoint_) < kArriveRadius;
    if (!has_waypoint_ || arrived || time_on_leg_ > kMaxLegTime) { pick_waypoint(flagship, wind); }

    const double wanted = bearing(waypoint_ - flagship.position());
    if (wind.length() == 0.0) { return wanted; }

    // If the waypoint is too close to the wind, sail close-hauled instead (beating).
    const double upwind = bearing(-wind);
    const double off_wind = wrap_angle(wanted - upwind);
    if (std::abs(off_wind) >= kClosestToWind) { return wanted; }

    // Only change tack once the waypoint is clearly on the other side so we don't dither.
    if (off_wind * tack_ < -kTackHysteresis) { tack_ = -tack_; }
    return wrap_angle(upwind + (tack_ * kClosestToWind));
}

void Wanderer::pick_waypoint(const Ship &ship, Vec2 wind) {
    std::uniform_real_distribution<double> x_dist(kMargin, width_ - kMargin);
    std::uniform_real_distribution<double> y_dist(kMargin, height_ - kMargin);
    std::uniform_real_distribution<double> noise(0.0, 1.0);

    const double upwind = bearing(-wind);
    double best_score = -1e9;

    // Try several random points and keep the most sensisble one
    for (int i = 0; i < kCandidates; ++i) {
        const Vec2 point = {.x = x_dist(rng_), .y = y_dist(rng_)};
        const Vec2 leg = point - ship.position();
        const double course = bearing(leg);

        const double turn = std::abs(wrap_angle(course - ship.heading()));
        double score = noise(rng_);
        score -= turn / kPi;                                   // prefer gentle turns
        if (leg.length() < kMinLeg) { score -= 1.0; }          // prefer long legs
        if (std::abs(wrap_angle(course - upwind)) < kClosestToWind) { score -= 2.0; } // avoid beating

        if (score > best_score) {
            best_score = score;
            waypoint_ = point;
        }
    }

    has_waypoint_ = true;
    time_on_leg_ = 0.0;
    tack_ = wrap_angle(ship.heading() - upwind) >= 0.0 ? 1 : -1;
}


