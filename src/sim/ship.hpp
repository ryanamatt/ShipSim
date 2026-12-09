// src/sim/ship.hpp

#pragma once

#include <algorithm>
#include <cmath>
#include <ostream>
#include <string>
#include <utility>

#include "core/color.hpp"
#include "core/vec.hpp"

class Ship {
public:
    ~Ship() = default;

    Ship(std::string name, double mass, int num_cannons, int max_hull_strength, Vec2 start_position, Colors color)
        : name_(std::move(name)), mass_(mass), num_cannons_(num_cannons), max_hull_strength_(max_hull_strength),
          position_(start_position), color_(color) {}

    void update(double delta_time);
    void apply_force(Vec2 force);
    // Wind is a velocity vector pointing in the direction the wind blows TOWARD.
    void apply_wind(Vec2 wind);
    void draw() const;

    // --- Controls ---

    // Rudder in [-1, 1]. Positive turns clockwise on screen.
    void set_rudder(double rudder) { rudder_ = std::clamp(rudder, -1.0, 1.0); }

    // PD Controller that picks a rudder value to steer toward a heading (radians)
    void steer_toward(double desired_heading);

    void set_sail_trim(double trim) { sail_trim_ = std::clamp(trim, 0.0, 1.0); }

    // --- Read-only state ---

    [[nodiscard]] Vec2 position() const { return position_; }
    [[nodiscard]] double heading() const { return heading_; }
    [[nodiscard]] double turn_rate() const { return turn_rate_; }
    [[nodiscard]] double speed() const { return velocity_.length(); }

    // --- Debug Print ---

    friend std::ostream &operator<<(std::ostream &os, const Ship &ship) {
        os << "Ship{"
           << "name=\"" << ship.name_ << "\""
           << ", alive=" << std::boolalpha << ship.is_alive_ << ", hull=" << ship.hull_strength_ << "/"
           << ship.max_hull_strength_ << ", cannons=" << ship.num_cannons_ << ", pos=" << ship.position_
           << ", vel=" << ship.velocity_ << ", acc=" << ship.acceleration_ << "}";
        return os;
    }

private:
    [[nodiscard]] Vec2 forward() const { return {.x = std::cos(heading_), .y = std::sin(heading_)}; }

    void update_turning(double delta_time);
    void apply_hull_drag();

    std::string name_;
    double mass_;
    int num_cannons_;
    int max_hull_strength_;
    double hull_strength_ = static_cast<double>(max_hull_strength_);
    Colors color_;
    bool is_alive_ = true;
    
    Vec2 position_;
    Vec2 velocity_;
    Vec2 acceleration_;

    // radians, 0 = facing +x (right). Positive turns clockwise on screen (y is down).
    double heading_ = 0.0;
    double turn_rate_ = 0.0; // radians per second
    double rudder_ = 0.0;    // [-1, 1]

    // --- Tuning constants ---

    // Turning
    double max_turn_rate_ = 0.5;   // rad/s at full rudder and full steerage speed
    double turn_accel_ = 0.4;      // rad/s^2, how quickly turn rate can change (ship "inertia")
    double steerage_speed_ = 40.0; // forward speed at which the rudder is fully effective
    double turn_penalty_ = 1.5;    // extra forward drag multiplier at max turn rate

    // Hull drag (quadratic). Sideways drag is much higher because of the keel.
    double fwd_drag_ = 1.0;
    double side_drag_ = 15.0;

    // Sails. Keep sail_coef_ * (max efficiency) below fwd_drag_, otherwise the
    // apparent wind term lets speed grow without bound.
    double sail_coef_ = 0.5;
    double sail_trim_ = 1.0;

    // PD gains for steer_toward
    double steer_kp_ = 1.5;
    double steer_kd_ = 1.5;
};
