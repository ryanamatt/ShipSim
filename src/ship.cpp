// src/ship.cpp

#include "ship.hpp"

#include "raylib.h"

void Ship::update(double delta_time) {
    velocity_ += acceleration_ * delta_time;
    position_ += velocity_ * delta_time;

    acceleration_ = {.x = 0, .y = 0};

    if (hull_strength_ < 0) { is_alive_ = false; }
}

void Ship::apply_force(Vec2 force) { acceleration_ += force; }

void Ship::draw() const {
    if (!is_alive_) return;

    const auto x = static_cast<float>(position_.x);
    const auto y = static_cast<float>(position_.y);

    Vector2 nose = {.x = x + 20.0F, .y = y};
    Vector2 top_left = {.x = x - 15.0F, .y = y - 12.0F};
    Vector2 bottom_left = {.x = x - 15.0F, .y = y + 12.0F};

    DrawTriangle(nose, top_left, bottom_left, RED);
}
