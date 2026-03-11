#pragma once

#include "vec3.h"

struct Ray {
    Vec3 origin;
    Vec3 direction; // not required to be unit length

    Vec3 at(float t) const { return origin + direction * t; }
};
