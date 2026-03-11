#pragma once

#include <cstdint>
#include <vector>

struct RGB { uint8_t r, g, b; };

// Fill buf with a UV gradient: red increases left→right, green increases top→down,
// blue is constant 128. buf must have width*height elements.
inline void fill_gradient(std::vector<RGB>& buf, int width, int height) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            buf[y * width + x] = {
                static_cast<uint8_t>(255 * x / (width  - 1)),
                static_cast<uint8_t>(255 * y / (height - 1)),
                128,
            };
        }
    }
}
