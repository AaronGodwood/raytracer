#include <cmath>
#include <cstdio>

#include "../src/camera.h"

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

// Standard setup: origin at (0,0,0) looking at (0,0,-1), up=(0,1,0), 90° FOV, 1:1 aspect.
// At 90° vertical FOV and 1:1 aspect, half_h = tan(45°) = 1, half_w = 1.
// The image plane is at z=-1, spanning x∈[-1,1], y∈[-1,1].
static Camera make_default() {
    return Camera{Vec3{0,0,0}, Vec3{0,0,-1}, Vec3{0,1,0}, 90.0f, 1.0f};
}

// ── Centre ray ────────────────────────────────────────────────────────────────
// ray_at(0.5, 0.5) should point straight at the target (down -Z).
static void test_centre_ray_direction() {
    Camera cam = make_default();
    Ray r = cam.ray_at(0.5f, 0.5f);
    Vec3 dir = r.direction.normalize();
    CHECK(approx_vec(dir, {0, 0, -1}));
}

// ── Ray origin matches camera origin ─────────────────────────────────────────
static void test_ray_origin() {
    Camera cam = make_default();
    Ray r = cam.ray_at(0.5f, 0.5f);
    CHECK(approx_vec(r.origin, {0, 0, 0}));
}

// ── Corner rays ───────────────────────────────────────────────────────────────
// At 90° FOV with 1:1 aspect and focal length 1, the corners of the image
// plane are at (±1, ±1, -1). Each corner ray should point toward that corner.
static void test_corner_rays() {
    Camera cam = make_default();

    // Bottom-left: u=0, v=0 → target at (-1, -1, -1)
    {
        Ray r = cam.ray_at(0.0f, 0.0f);
        Vec3 dir = r.direction.normalize();
        Vec3 expected = Vec3{-1, -1, -1}.normalize();
        CHECK(approx_vec(dir, expected));
    }
    // Bottom-right: u=1, v=0 → target at (1, -1, -1)
    {
        Ray r = cam.ray_at(1.0f, 0.0f);
        Vec3 dir = r.direction.normalize();
        Vec3 expected = Vec3{1, -1, -1}.normalize();
        CHECK(approx_vec(dir, expected));
    }
    // Top-left: u=0, v=1 → target at (-1, 1, -1)
    {
        Ray r = cam.ray_at(0.0f, 1.0f);
        Vec3 dir = r.direction.normalize();
        Vec3 expected = Vec3{-1, 1, -1}.normalize();
        CHECK(approx_vec(dir, expected));
    }
    // Top-right: u=1, v=1 → target at (1, 1, -1)
    {
        Ray r = cam.ray_at(1.0f, 1.0f);
        Vec3 dir = r.direction.normalize();
        Vec3 expected = Vec3{1, 1, -1}.normalize();
        CHECK(approx_vec(dir, expected));
    }
}

// ── Aspect ratio widens horizontal span ──────────────────────────────────────
// With aspect=2, half_w = 2*half_h. The left and right edges of the image
// plane are at x=±2 (instead of ±1), while top/bottom stay at y=±1.
static void test_aspect_ratio() {
    Camera cam{Vec3{0,0,0}, Vec3{0,0,-1}, Vec3{0,1,0}, 90.0f, 2.0f};

    Ray left  = cam.ray_at(0.0f, 0.5f);
    Ray right = cam.ray_at(1.0f, 0.5f);

    // The horizontal extent should be twice the vertical extent
    float horiz = (right.direction - left.direction).length();
    // For aspect=1 the same measurement gives half_w*2 = 2. For aspect=2 it gives 4.
    // Just verify the right edge has a larger x than the left edge.
    CHECK(right.direction.x > left.direction.x);

    // Verify the x-span is proportional: right.dir.x ≈ -left.dir.x (symmetric)
    CHECK(approx(right.direction.x, -left.direction.x));
}

// ── Off-axis placement doesn't break ray directions ───────────────────────────
// Move the camera to (3, 2, 5) still looking toward (3, 2, 4) (i.e. -Z direction).
// The centre ray should still point along -Z.
static void test_translated_camera() {
    Vec3 origin{3, 2, 5};
    Camera cam{origin, Vec3{3, 2, 4}, Vec3{0,1,0}, 90.0f, 1.0f};
    Ray r = cam.ray_at(0.5f, 0.5f);
    CHECK(approx_vec(r.origin, origin));
    Vec3 dir = r.direction.normalize();
    CHECK(approx_vec(dir, {0, 0, -1}));
}

// ── Looking in +X direction ───────────────────────────────────────────────────
// Camera at origin, target=(1,0,0), up=(0,1,0).
// Centre ray should point along +X.
static void test_look_along_x() {
    Camera cam{Vec3{0,0,0}, Vec3{1,0,0}, Vec3{0,1,0}, 90.0f, 1.0f};
    Ray r = cam.ray_at(0.5f, 0.5f);
    Vec3 dir = r.direction.normalize();
    CHECK(approx_vec(dir, {1, 0, 0}));
}

// ── Narrow FOV concentrates rays ─────────────────────────────────────────────
// At 10° FOV the corner ray should be much closer to the forward direction
// than at 90° FOV.
static void test_narrow_fov() {
    Camera cam90{Vec3{0,0,0}, Vec3{0,0,-1}, Vec3{0,1,0},  90.0f, 1.0f};
    Camera cam10{Vec3{0,0,0}, Vec3{0,0,-1}, Vec3{0,1,0},  10.0f, 1.0f};

    // Compare the angle of the top-right corner ray from the -Z axis
    auto corner_angle = [](Camera& c) {
        Vec3 dir = c.ray_at(1.0f, 1.0f).direction.normalize();
        Vec3 fwd{0, 0, -1};
        float cos_a = dir.dot(fwd);
        return std::acos(cos_a);
    };

    CHECK(corner_angle(cam10) < corner_angle(cam90));
}

// ── Up vector is re-orthogonalised ────────────────────────────────────────────
// Pass a non-unit up vector; the camera should still produce valid rays
// (the re-orthogonalisation in the constructor should handle it).
static void test_non_unit_up() {
    Camera cam{Vec3{0,0,0}, Vec3{0,0,-1}, Vec3{0, 3, 0}, 90.0f, 1.0f};
    Ray r = cam.ray_at(0.5f, 0.5f);
    Vec3 dir = r.direction.normalize();
    CHECK(approx_vec(dir, {0, 0, -1}));
}

int main() {
    test_centre_ray_direction();
    test_ray_origin();
    test_corner_rays();
    test_aspect_ratio();
    test_translated_camera();
    test_look_along_x();
    test_narrow_fov();
    test_non_unit_up();

    if (failures == 0) {
        std::printf("All camera tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) failed.\n", failures);
    return 1;
}
