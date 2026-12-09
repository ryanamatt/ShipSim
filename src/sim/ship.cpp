// src/sim/ship.cpp

#include "sim/ship.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "raylib.h"

namespace {

constexpr double kPi = std::numbers::pi;

// Rudder authority left when dead in the water (stands in for backing the sails),
// so a ship caught "in irons" can still work its bow off the wind.
constexpr double kMinSteerage = 0.2;

// Sailing efficiency by angle of the TRUE wind relative to the bow.
// 0 deg = wind from dead ahead, 180 deg = wind from dead astern.
struct CurvePoint {
    double angle_deg;
    double efficiency;
};

constexpr std::array<CurvePoint, 7> kSailCurve{
    {
        {.angle_deg = 0.0, .efficiency = 0.0},
        {.angle_deg = 45.0, .efficiency = 0.0}, // "in irons"
        {.angle_deg = 60.0, .efficiency = 0.3},
        {.angle_deg = 90.0, .efficiency = 0.9},  // beam reach
        {.angle_deg = 120.0, .efficiency = 1.0}, // broad reach (best)
        {.angle_deg = 150.0, .efficiency = 0.85},
        {.angle_deg = 180.0, .efficiency = 0.7}, // dead downwind
    },
};

double sail_efficiency(double angle_deg) {
    for (std::size_t i = 1; i < kSailCurve.size(); ++i) {
        const CurvePoint &a = kSailCurve[i - 1];
        const CurvePoint &b = kSailCurve[i];
        if (angle_deg <= b.angle_deg) {
            const double t = (angle_deg - a.angle_deg) / (b.angle_deg - a.angle_deg);
            return a.efficiency + (t * (b.efficiency - a.efficiency));
        }
    }
    return kSailCurve.back().efficiency;
}

// Wrap an angle into [-pi, pi] so errors always take the short way around.
double wrap_angle(double angle) { return std::remainder(angle, 2.0 * kPi); }

} // namespace

void Ship::update(double delta_time) {
    update_turning(delta_time);
    apply_hull_drag();

    velocity_ += acceleration_ * delta_time;
    position_ += velocity_ * delta_time;

    acceleration_ = {.x = 0, .y = 0};

    if (hull_strength_ <= 0) { is_alive_ = false; }
}

void Ship::apply_force(Vec2 force) { acceleration_ += (force / mass_); }

void Ship::steer_toward(double desired_heading) {
    const double error = wrap_angle(desired_heading - heading_);
    set_rudder((steer_kp_ * error) - (steer_kd_ * turn_rate_));
}

void Ship::update_turning(double delta_time) {
    // A rudder needs water flowing past it, so steering authority scales with forward speed.
    const double forward_speed = velocity_.dot(forward());
    const double steerage = std::clamp(forward_speed / steerage_speed_, kMinSteerage, 1.0);

    // Turn rate eases toward its target, limited by angular acceleration.
    // With the rudder centered the target is zero, which also acts as angular damping.
    const double target_turn_rate = rudder_ * max_turn_rate_ * steerage;
    const double max_step = turn_accel_ * delta_time;
    turn_rate_ += std::clamp(target_turn_rate - turn_rate_, -max_step, max_step);

    heading_ = wrap_angle(heading_ + (turn_rate_ * delta_time));
}

void Ship::apply_hull_drag() {
    const Vec2 f = forward();
    const Vec2 r = {.x = -f.y, .y = f.x}; // right-hand side of the hull

    const double v_fwd = velocity_.dot(f);
    const double v_side = velocity_.dot(r);

    // Turning bleeds speed: forward drag grows with how hard the ship is turning.
    const double turn_load = std::abs(turn_rate_) / max_turn_rate_;
    const double fwd_drag = fwd_drag_ * (1.0 + (turn_penalty_ * turn_load));

    apply_force(f * (-fwd_drag * v_fwd * std::abs(v_fwd)));
    apply_force(r * (-side_drag_ * v_side * std::abs(v_side)));
}

void Ship::apply_wind(Vec2 wind) {
    const double true_speed = wind.length();
    const Vec2 apparent = wind - velocity_; // wind as felt by the moving ship
    const double apparent_speed = apparent.length();
    if (true_speed == 0.0 || apparent_speed == 0.0) { return; }

    // Angle between the bow and the direction the wind comes FROM.
    const Vec2 f = forward();
    const double cos_angle = std::clamp(-wind.dot(f) / true_speed, -1.0, 1.0);
    const double angle_deg = std::acos(cos_angle) * 180.0 / kPi;

    // Efficiency comes from the true wind angle, force from apparent wind speed squared.
    const double thrust = sail_coef_ * sail_trim_ * apparent_speed * apparent_speed * sail_efficiency(angle_deg);
    apply_force(f * thrust);
}

void Ship::draw() const {
    if (!is_alive_) return;

    auto to_screen = [this](Vec2 local) {
        local.rotate(heading_);
        local += position_;
        return Vector2{.x = static_cast<float>(local.x), .y = static_cast<float>(local.y)};
    };

    DrawTriangle(to_screen({.x = 20, .y = 0}), to_screen({.x = -15, .y = -12}), 
            to_screen({.x = -15, .y = 12}), to_raylib_color(color_));
}
