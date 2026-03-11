#pragma once

#include <cmath>

#include "material.h"
#include "vec3.h"

struct PointLight {
    Vec3  position;
    Vec3  colour;     // RGB 0–1
    float intensity;
};

// Phong shading for a single light contribution (no occlusion check here).
// view_dir: unit vector from hit point toward the camera
// light_dir: unit vector from hit point toward the light
// normal: unit outward surface normal at the hit point
inline Vec3 phong(const PointLight& light, const Material& mat,
                  const Vec3& normal, const Vec3& light_dir, const Vec3& view_dir)
{
    Vec3 light_colour = light.colour * light.intensity;

    // Diffuse
    float diff = std::max(0.0f, normal.dot(light_dir));
    Vec3  diffuse = mat.colour * mat.diffuse * diff * light_colour;

    // Specular (Blinn-Phong half-vector)
    Vec3  hv_sum   = light_dir + view_dir;
    float hv_len   = hv_sum.length();
    float spec     = 0.0f;
    if (hv_len > 1e-6f) {
        Vec3 half_v = hv_sum / hv_len;
        spec = std::pow(std::max(0.0f, normal.dot(half_v)), mat.shininess);
    }
    Vec3  specular = mat.specular * spec * light_colour;

    return diffuse + specular;
}
