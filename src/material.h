#pragma once

#include "vec3.h"

struct Material {
    Vec3  colour;       // base diffuse colour (RGB 0–1)
    float ambient;      // ka
    float diffuse;      // kd
    float specular;     // ks
    float shininess;    // Phong exponent
};
