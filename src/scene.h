#pragma once

#include <optional>
#include <vector>

#include "shapes.h"
#include "lighting.h"

// Holds all scene geometry and lights. Provides a unified hit query.
struct Scene {
    std::vector<Sphere>     spheres;
    std::vector<Plane>      planes;
    std::vector<PointLight> lights;

    // Returns the closest hit in [t_min, t_max] across all objects.
    std::optional<HitRecord> hit(const Ray& ray, float t_min, float t_max) const {
        std::optional<HitRecord> closest;
        float t_closest = t_max;

        for (const auto& s : spheres) {
            auto h = s.hit(ray, t_min, t_closest);
            if (h) { closest = h; t_closest = h->t; }
        }
        for (const auto& p : planes) {
            auto h = p.hit(ray, t_min, t_closest);
            if (h) { closest = h; t_closest = h->t; }
        }
        return closest;
    }

    // Returns true if any object blocks the segment from origin to the light.
    bool in_shadow(const Vec3& origin, const Vec3& light_pos) const {
        Vec3  to_light = light_pos - origin;
        float dist     = to_light.length();
        Ray   shadow{origin, to_light / dist};
        return hit(shadow, 1e-4f, dist - 1e-4f).has_value();
    }
};

// Clamp a float colour component to [0, 1].
inline float clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

// Full Phong shading at a hit point: ambient + lit contributions with shadows.
inline Vec3 shade(const HitRecord& hit, const Scene& scene, const Vec3& view_dir) {
    const Material& mat = hit.material;

    // Ambient
    Vec3 colour = mat.colour * mat.ambient;

    for (const auto& light : scene.lights) {
        if (scene.in_shadow(hit.point, light.position))
            continue;

        Vec3 light_dir = (light.position - hit.point).normalize();
        colour += phong(light, mat, hit.normal, light_dir, view_dir);
    }

    return {clamp01(colour.x), clamp01(colour.y), clamp01(colour.z)};
}
