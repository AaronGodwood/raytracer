#include <cmath>
#include <cstdio>

#include "../src/cam_state.h"

static int failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures; \
        } \
    } while (false)

static bool approx(float a, float b, float eps = 1e-4f) {
    return std::fabs(a - b) < eps;
}
static bool approx_vec(Vec3 a, Vec3 b, float eps = 1e-4f) {
    return approx(a.x, b.x, eps) && approx(a.y, b.y, eps) && approx(a.z, b.z, eps);
}

// ── forward() ─────────────────────────────────────────────────────────────────

static void test_forward_default_points_neg_z() {
    // yaw=0, pitch=0 → forward should be (0, 0, -1)
    CamState c; c.yaw = 0.0f; c.pitch = 0.0f;
    CHECK(approx_vec(c.forward(), {0.0f, 0.0f, -1.0f}));
}

static void test_forward_is_unit_length() {
    CamState c;
    c.yaw = 0.7f; c.pitch = 0.3f;
    CHECK(approx(c.forward().length(), 1.0f));

    c.yaw = -1.2f; c.pitch = -0.8f;
    CHECK(approx(c.forward().length(), 1.0f));
}

static void test_forward_yaw_90_points_pos_x() {
    // yaw = π/2 → forward should be (+1, 0, 0)
    CamState c; c.yaw = 3.14159265f / 2.0f; c.pitch = 0.0f;
    CHECK(approx_vec(c.forward(), {1.0f, 0.0f, 0.0f}));
}

static void test_forward_pitch_90_points_up() {
    // pitch = π/2 → forward should be (0, 1, 0)
    CamState c; c.yaw = 0.0f; c.pitch = 3.14159265f / 2.0f;
    CHECK(approx_vec(c.forward(), {0.0f, 1.0f, 0.0f}));
}

static void test_forward_pitch_neg90_points_down() {
    CamState c; c.yaw = 0.0f; c.pitch = -3.14159265f / 2.0f;
    CHECK(approx_vec(c.forward(), {0.0f, -1.0f, 0.0f}));
}

// ── forward_h() ───────────────────────────────────────────────────────────────

static void test_forward_h_has_zero_y() {
    CamState c;
    c.yaw = 0.5f; c.pitch = 0.8f; // pitch should not affect forward_h
    CHECK(approx(c.forward_h().y, 0.0f));
}

static void test_forward_h_is_unit_length() {
    CamState c; c.yaw = 1.2f; c.pitch = 0.9f;
    CHECK(approx(c.forward_h().length(), 1.0f));
}

static void test_forward_h_matches_forward_at_zero_pitch() {
    CamState c; c.yaw = 0.7f; c.pitch = 0.0f;
    Vec3 fwd   = c.forward();
    Vec3 fwd_h = c.forward_h();
    // At zero pitch, forward() already has y=0, so they should match
    CHECK(approx_vec(fwd, fwd_h));
}

static void test_forward_h_ignores_pitch() {
    // Same yaw, different pitch → forward_h should be the same
    CamState a; a.yaw = 1.0f; a.pitch =  0.5f;
    CamState b; b.yaw = 1.0f; b.pitch = -0.5f;
    CHECK(approx_vec(a.forward_h(), b.forward_h()));
}

// ── right() ───────────────────────────────────────────────────────────────────

static void test_right_has_zero_y() {
    CamState c; c.yaw = 0.4f; c.pitch = 0.6f;
    CHECK(approx(c.right().y, 0.0f));
}

static void test_right_is_unit_length() {
    CamState c; c.yaw = 2.1f;
    CHECK(approx(c.right().length(), 1.0f));
}

static void test_right_perpendicular_to_forward_h() {
    // right and forward_h should always be perpendicular (dot = 0)
    CamState c; c.yaw = 0.9f; c.pitch = 0.4f;
    CHECK(approx(c.right().dot(c.forward_h()), 0.0f));
}

static void test_right_default_yaw_points_pos_x() {
    // yaw=0 → right should be (+1, 0, 0)
    CamState c; c.yaw = 0.0f;
    CHECK(approx_vec(c.right(), {1.0f, 0.0f, 0.0f}));
}

// ── origin() ──────────────────────────────────────────────────────────────────

static void test_origin_at_correct_distance() {
    CamState c;
    c.target = Vec3{0, 0, 0};
    c.yaw    = 0.0f;
    c.pitch  = 0.0f;
    c.dist   = 5.0f;
    // forward = (0,0,-1), so origin = (0,0,0) - (0,0,-1)*5 = (0,0,5)
    CHECK(approx_vec(c.origin(), {0.0f, 0.0f, 5.0f}));
}

static void test_origin_distance_from_target() {
    CamState c;
    c.target = Vec3{1, 2, 3};
    c.yaw    = 0.7f;
    c.pitch  = 0.2f;
    c.dist   = 4.0f;
    float d = (c.origin() - c.target).length();
    CHECK(approx(d, 4.0f));
}

static void test_origin_forward_from_origin_to_target() {
    // The direction from origin to target should equal forward()
    CamState c;
    c.target = Vec3{0, 0, 0};
    c.yaw    = 1.1f;
    c.pitch  = 0.3f;
    c.dist   = 3.0f;
    Vec3 dir = (c.target - c.origin()).normalize();
    CHECK(approx_vec(dir, c.forward()));
}

int main() {
    test_forward_default_points_neg_z();
    test_forward_is_unit_length();
    test_forward_yaw_90_points_pos_x();
    test_forward_pitch_90_points_up();
    test_forward_pitch_neg90_points_down();
    test_forward_h_has_zero_y();
    test_forward_h_is_unit_length();
    test_forward_h_matches_forward_at_zero_pitch();
    test_forward_h_ignores_pitch();
    test_right_has_zero_y();
    test_right_is_unit_length();
    test_right_perpendicular_to_forward_h();
    test_right_default_yaw_points_pos_x();
    test_origin_at_correct_distance();
    test_origin_distance_from_target();
    test_origin_forward_from_origin_to_target();

    if (failures == 0) {
        std::printf("All cam_state tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) failed.\n", failures);
    return 1;
}
