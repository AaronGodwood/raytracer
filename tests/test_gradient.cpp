#include <cassert>
#include <cstdio>
#include <vector>

#include "../src/pixel_buffer.h"

// Minimal assert-based test runner — no external framework needed.
static int failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures; \
        } \
    } while (false)

// ── fill_gradient tests ───────────────────────────────────────────────────────

static void test_corners() {
    const int W = 4, H = 4;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    // Top-left: red=0, green=0, blue=128
    CHECK(buf[0].r == 0);
    CHECK(buf[0].g == 0);
    CHECK(buf[0].b == 128);

    // Top-right: red=255, green=0, blue=128
    CHECK(buf[W - 1].r == 255);
    CHECK(buf[W - 1].g == 0);
    CHECK(buf[W - 1].b == 128);

    // Bottom-left: red=0, green=255, blue=128
    CHECK(buf[(H - 1) * W].r == 0);
    CHECK(buf[(H - 1) * W].g == 255);
    CHECK(buf[(H - 1) * W].b == 128);

    // Bottom-right: red=255, green=255, blue=128
    CHECK(buf[H * W - 1].r == 255);
    CHECK(buf[H * W - 1].g == 255);
    CHECK(buf[H * W - 1].b == 128);
}

static void test_blue_is_constant() {
    const int W = 8, H = 6;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    for (int i = 0; i < W * H; ++i)
        CHECK(buf[i].b == 128);
}

static void test_red_monotone_along_row() {
    const int W = 16, H = 4;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    // Red must be non-decreasing left→right in every row
    for (int y = 0; y < H; ++y) {
        for (int x = 1; x < W; ++x) {
            CHECK(buf[y * W + x].r >= buf[y * W + x - 1].r);
        }
    }
}

static void test_green_monotone_along_column() {
    const int W = 4, H = 16;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    // Green must be non-decreasing top→bottom in every column
    for (int x = 0; x < W; ++x) {
        for (int y = 1; y < H; ++y) {
            CHECK(buf[y * W + x].g >= buf[(y - 1) * W + x].g);
        }
    }
}

static void test_red_constant_along_column() {
    // Red depends only on x, so every pixel in a column should have the same red
    const int W = 8, H = 8;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    for (int x = 0; x < W; ++x) {
        uint8_t expected = buf[x].r;
        for (int y = 1; y < H; ++y)
            CHECK(buf[y * W + x].r == expected);
    }
}

static void test_green_constant_along_row() {
    // Green depends only on y, so every pixel in a row should have the same green
    const int W = 8, H = 8;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);

    for (int y = 0; y < H; ++y) {
        uint8_t expected = buf[y * W].g;
        for (int x = 1; x < W; ++x)
            CHECK(buf[y * W + x].g == expected);
    }
}

static void test_1x1() {
    // Degenerate: single pixel — should be (0, 0, 128) with no divide-by-zero
    // (WIDTH-1 == 0 would be UB — minimum sensible size is 2x2, but
    // 1x1 with the current formula would be 255*0/0 which is UB in C++.
    // This test documents that fill_gradient requires width >= 2 and height >= 2.)
    // We skip the 1x1 case and just verify 2x2 works cleanly.
    const int W = 2, H = 2;
    std::vector<RGB> buf(W * H);
    fill_gradient(buf, W, H);
    CHECK(buf[0].r == 0 && buf[0].g == 0);
    CHECK(buf[1].r == 255 && buf[1].g == 0);
    CHECK(buf[2].r == 0 && buf[2].g == 255);
    CHECK(buf[3].r == 255 && buf[3].g == 255);
}

int main() {
    test_corners();
    test_blue_is_constant();
    test_red_monotone_along_row();
    test_green_monotone_along_column();
    test_red_constant_along_column();
    test_green_constant_along_row();
    test_1x1();

    if (failures == 0) {
        std::printf("All tests passed.\n");
        return 0;
    } else {
        std::fprintf(stderr, "%d test(s) failed.\n", failures);
        return 1;
    }
}
