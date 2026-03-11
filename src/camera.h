#pragma once

#include <cmath>

#include "ray.h"

// Simple pinhole camera. Looks from `origin` toward `target` with world-up `up`.
// The focal length is derived from the vertical FOV, so the image plane always
// sits one unit in front of the camera regardless of position.
struct Camera {
    Vec3  origin;
    Vec3  lower_left;
    Vec3  horizontal;
    Vec3  vertical;

    // fov_deg: vertical field of view in degrees
    // aspect:  width / height
    Camera(Vec3 origin, Vec3 target, Vec3 up, float fov_deg, float aspect)
        : origin(origin)
    {
        float half_h = std::tan(fov_deg * 3.14159265f / 360.0f);
        float half_w = aspect * half_h;

        Vec3 forward = (target - origin).normalize();
        Vec3 right   = forward.cross(up).normalize();
        Vec3 up_     = right.cross(forward); // re-orthogonalised up

        horizontal = right   * (2.0f * half_w);
        vertical   = up_     * (2.0f * half_h);
        lower_left = origin + forward - right * half_w - up_ * half_h;
    }

    // u, v in [0,1] — (0,0) is bottom-left, (1,1) is top-right
    Ray ray_at(float u, float v) const {
        Vec3 target = lower_left + horizontal * u + vertical * v;
        return Ray{origin, target - origin};
    }
};
