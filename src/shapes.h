#pragma once

#include <cmath>
#include <optional>

#include "ray.h"
#include "material.h"

struct HitRecord {
    float    t;
    Vec3     point;
    Vec3     normal;  // always points outward from the surface
    Material material;
};

struct Plane {
    Vec3     point;
    Vec3     normal;  // unit outward normal, normalised on construction
    Material material;

    Plane(Vec3 point, Vec3 normal, Material material)
        : point(point), normal(normal.normalize()), material(material) {}

    std::optional<HitRecord> hit(const Ray& ray, float t_min, float t_max) const {
        float denom = ray.direction.dot(normal);
        if (std::abs(denom) < 1e-6f) return std::nullopt; // ray parallel to plane

        float t = (point - ray.origin).dot(normal) / denom;
        if (t < t_min || t > t_max) return std::nullopt;

        // Always return the normal facing the incoming ray
        Vec3 n = (denom < 0.0f) ? normal : -normal;
        return HitRecord{t, ray.at(t), n, material};
    }
};

struct Sphere {
    Vec3     centre;
    float    radius;
    Material material;

    // Returns the closest hit in [t_min, t_max], or nullopt if none.
    std::optional<HitRecord> hit(const Ray& ray, float t_min, float t_max) const {
        Vec3  oc = ray.origin - centre;
        float a  = ray.direction.dot(ray.direction);
        float b  = oc.dot(ray.direction);
        float c  = oc.dot(oc) - radius * radius;
        float discriminant = b*b - a*c;

        if (discriminant < 0.0f) return std::nullopt;

        float sqrt_d = std::sqrt(discriminant);

        // Try the nearer root first
        float t = (-b - sqrt_d) / a;
        if (t < t_min || t > t_max) {
            t = (-b + sqrt_d) / a;
            if (t < t_min || t > t_max)
                return std::nullopt;
        }

        Vec3 point  = ray.at(t);
        Vec3 normal = (point - centre) / std::abs(radius); // unit outward normal
        return HitRecord{t, point, normal, material};
    }
};
