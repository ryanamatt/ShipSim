// src/render/camera.hpp

#pragma once

#include "raylib.h"

#include "core/vec.hpp"

// Input and follow behaviour around raylib's Camera2D.
// WASD or right/middle drag pans, the mouse wheel zooms, F returns to the follow target.
class CameraController {
public:
    explicit CameraController(Vec2 start);

    // follow_target is the world position to track while following.
    void update(double delta_time, Vec2 follow_target);

    // Pass to BeginMode2D, GetScreenToWorld2D, etc.
    [[nodiscard]] const Camera2D &get() const { return camera_; }
    [[nodiscard]] bool following() const { return following_; }

private:
    void handle_zoom();
    void handle_pan(double delta_time);

    Camera2D camera_{};
    bool following_ = true;
};

