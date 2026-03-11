#pragma once

#include <cmath>

#include "camera.h"

// Orbit camera state: position defined by yaw (horizontal), pitch (vertical),
// and distance from the target point.
// WASD translates the target horizontally; arrow keys orbit.
struct CamState {
    Vec3  target{0.0f, 0.0f, -1.0f}; // point we orbit around
    float yaw   =  0.0f;             // radians, 0 = looking toward -Z
    float pitch = -0.15f;            // radians, slight downward tilt
    float dist  =  3.0f;             // distance from target

    static constexpr float kMoveSpeed   = 0.15f;
    static constexpr float kOrbitSpeed  = 0.04f;
    static constexpr float kPitchLimit  = 1.4f;  // ~80°

    // Full 3D forward direction (used for orbit origin).
    Vec3 forward() const {
        return Vec3{std::sin(yaw) * std::cos(pitch),
                    std::sin(pitch),
                   -std::cos(yaw) * std::cos(pitch)};
    }
    // Horizontal-only forward (used for WASD so movement stays in the ground plane).
    Vec3 forward_h() const {
        return Vec3{std::sin(yaw), 0.0f, -std::cos(yaw)};
    }
    Vec3 right() const {
        return Vec3{std::cos(yaw), 0.0f, std::sin(yaw)};
    }
    Vec3 origin() const { return target - forward() * dist; }

    Camera make_camera(float aspect) const {
        return Camera{origin(), target, Vec3{0,1,0}, 60.0f, aspect};
    }
};
