#pragma once

#include <cmath>

struct Vec3 {
    float x, y, z;

    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(const Vec3& b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float t)       const { return {x*t,   y*t,   z*t  }; }
    Vec3 operator/(float t)       const { return {x/t,   y/t,   z/t  }; }
    Vec3 operator*(const Vec3& b) const { return {x*b.x, y*b.y, z*b.z}; } // component-wise
    Vec3 operator-()              const { return {-x,    -y,    -z   }; }

    Vec3& operator+=(const Vec3& b) { x+=b.x; y+=b.y; z+=b.z; return *this; }
    Vec3& operator-=(const Vec3& b) { x-=b.x; y-=b.y; z-=b.z; return *this; }

    float dot(const Vec3& b)  const { return x*b.x + y*b.y + z*b.z; }
    Vec3  cross(const Vec3& b) const {
        return { y*b.z - z*b.y,
                 z*b.x - x*b.z,
                 x*b.y - y*b.x };
    }

    float length_sq() const { return dot(*this); }
    float length()    const { return std::sqrt(length_sq()); }

    Vec3 normalize() const { return *this / length(); }
};

inline Vec3 operator*(float t, const Vec3& v) { return v * t; }
