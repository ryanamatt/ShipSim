// src/render/camera.cpp

#include "render/camera.hpp"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kPanSpeed = 600.0F; // screen pixels per second, at any zoom
constexpr float kZoomStep = 1.15F;  // zoom factor per wheel notch
constexpr float kMinZoom = 0.25F;
constexpr float kMaxZoom = 4.0F;
constexpr double kFollowRate = 6.0; // higher catches up faster

Vector2 screen_center() {
    return {.x = static_cast<float>(GetScreenWidth()) / 2.0F, .y = static_cast<float>(GetScreenHeight()) / 2.0F};
}

} // namespace

CameraController::CameraController(Vec2 start) {
    camera_.target = {.x = static_cast<float>(start.x), .y = static_cast<float>(start.y)};
    camera_.offset = screen_center();
    camera_.zoom = 1.0F;
}

void CameraController::update(double delta_time, Vec2 follow_target) {
    camera_.offset = screen_center(); // stays centred if the window is resized

    if (IsKeyPressed(KEY_F)) { following_ = true; }
    handle_pan(delta_time);
    handle_zoom();

    if (following_) {
        // Frame rate independent easing, so F glides back instead of jumping.
        const auto t = static_cast<float>(1.0 - std::exp(-kFollowRate * delta_time));
        camera_.target.x += (static_cast<float>(follow_target.x) - camera_.target.x) * t;
        camera_.target.y += (static_cast<float>(follow_target.y) - camera_.target.y) * t;
    }
}

void CameraController::handle_pan(double delta_time) {
    Vector2 move{.x = 0.0F, .y = 0.0F}; // in screen pixels
    const float step = kPanSpeed * static_cast<float>(delta_time);

    if (IsKeyDown(KEY_A)) { move.x -= step; }
    if (IsKeyDown(KEY_D)) { move.x += step; }
    if (IsKeyDown(KEY_W)) { move.y -= step; }
    if (IsKeyDown(KEY_S)) { move.y += step; }

    // Dragging pulls the sea along with the mouse.
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        const Vector2 drag = GetMouseDelta();
        move.x -= drag.x;
        move.y -= drag.y;
    }

    if (move.x == 0.0F && move.y == 0.0F) { return; }

    following_ = false;
    camera_.target.x += move.x / camera_.zoom;
    camera_.target.y += move.y / camera_.zoom;
}

void CameraController::handle_zoom() {
    const float wheel = GetMouseWheelMove();
    if (wheel == 0.0F) { return; }

    // When free, keep the world point under the cursor fixed.
    // When following, zoom about the centre so the ship stays put.
    const Vector2 mouse = GetMousePosition();
    const Vector2 before = GetScreenToWorld2D(mouse, camera_);
    camera_.zoom = std::clamp(camera_.zoom * std::pow(kZoomStep, wheel), kMinZoom, kMaxZoom);

    if (!following_) {
        const Vector2 after = GetScreenToWorld2D(mouse, camera_);
        camera_.target.x += before.x - after.x;
        camera_.target.y += before.y - after.y;
    }
}

