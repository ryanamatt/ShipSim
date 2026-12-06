// src/ship.cpp

#include "ship.hpp"

void Ship::update(double delta_time) {
    velocity_ += acceleration_ * delta_time;
    position_ += velocity_ * delta_time;

    if (hull_strength_ < 0) { is_alive_ = false; }
}

void Ship::apply_force(double force) { acceleration_ += force; }
