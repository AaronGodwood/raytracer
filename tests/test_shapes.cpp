#include <cassert>
#include <cmath>
#include <cstdio>

#include "../src/shapes.h"
#include "../src/ray.h"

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

static Material white_mat() {
    return Material{{1,1,1}, 0.1f, 0.9f, 0.5f, 32.0f};
}

// ── Ray-at-parameter ──────────────────────────────────────────────────────────

static void test_ray_at() {
    Ray r{Vec3{0,0,0}, Vec3{1,0,0}};
    CHECK(approx_vec(r.at(0.0f), {0,0,0}));
    CHECK(approx_vec(r.at(1.0f), {1,0,0}));
    CHECK(approx_vec(r.at(2.5f), {2.5f,0,0}));
    CHECK(approx_vec(r.at(-1.0f), {-1,0,0}));
}

// ── Sphere hit ────────────────────────────────────────────────────────────────

static void test_sphere_hit_front() {
    // Ray along +Z, sphere at z=5 radius 1 → should hit
    Sphere s{Vec3{0,0,5}, 1.0f, white_mat()};
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    auto   h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(approx(h->t, 4.0f));
    CHECK(approx_vec(h->point, {0,0,4}));
    CHECK(approx_vec(h->normal, {0,0,-1})); // outward, pointing toward camera
}

static void test_sphere_hit_back_face() {
    // Ray originates inside the sphere — nearer (negative) root is behind us,
    // farther root should be returned.
    Sphere s{Vec3{0,0,0}, 1.0f, white_mat()};
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    auto   h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(approx(h->t, 1.0f));
}

static void test_sphere_miss() {
    // Ray passes to the side of the sphere
    Sphere s{Vec3{0,0,5}, 1.0f, white_mat()};
    Ray    r{Vec3{5,0,0}, Vec3{0,0,1}};
    CHECK(!s.hit(r, 0.001f, 1e9f).has_value());
}

static void test_sphere_behind_ray() {
    // Sphere is behind the ray origin
    Sphere s{Vec3{0,0,-5}, 1.0f, white_mat()};
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    CHECK(!s.hit(r, 0.001f, 1e9f).has_value());
}

static void test_sphere_t_max_clip() {
    // Sphere at z=5 but t_max=3 — should not be hit
    Sphere s{Vec3{0,0,5}, 1.0f, white_mat()};
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    CHECK(!s.hit(r, 0.001f, 3.0f).has_value());
}

static void test_sphere_normal_unit_length() {
    Sphere s{Vec3{0,0,5}, 2.0f, white_mat()};
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    auto   h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(approx(h->normal.length(), 1.0f));
}

static void test_sphere_tangent() {
    // Ray tangent to sphere (discriminant ≈ 0) — should still hit
    Sphere s{Vec3{1,0,5}, 1.0f, white_mat()};     // sphere offset in x by radius
    Ray    r{Vec3{0,0,0}, Vec3{0,0,1}};
    // The ray grazes the sphere at x=0, z=5 — t=5 is the tangent point
    auto   h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
}

// ── Plane hit ─────────────────────────────────────────────────────────────────

static void test_plane_hit() {
    // Horizontal plane at y=0, ray coming straight down from above
    Plane p{Vec3{0,0,0}, Vec3{0,1,0}, white_mat()};
    Ray   r{Vec3{0,5,0}, Vec3{0,-1,0}};
    auto  h = p.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(approx(h->t, 5.0f));
    CHECK(approx_vec(h->point, {0,0,0}));
}

static void test_plane_normal_faces_ray() {
    // Normal should flip to face the incoming ray
    Plane p{Vec3{0,0,0}, Vec3{0,1,0}, white_mat()};

    // Ray from above: normal should point up (+Y)
    Ray above{Vec3{0,5,0}, Vec3{0,-1,0}};
    auto h_above = p.hit(above, 0.001f, 1e9f);
    CHECK(h_above.has_value());
    CHECK(h_above->normal.y > 0.0f);

    // Ray from below: normal should point down (-Y)
    Ray below{Vec3{0,-5,0}, Vec3{0,1,0}};
    auto h_below = p.hit(below, 0.001f, 1e9f);
    CHECK(h_below.has_value());
    CHECK(h_below->normal.y < 0.0f);
}

static void test_plane_parallel_miss() {
    // Ray parallel to plane — no hit
    Plane p{Vec3{0,0,0}, Vec3{0,1,0}, white_mat()};
    Ray   r{Vec3{0,1,0}, Vec3{1,0,0}};
    CHECK(!p.hit(r, 0.001f, 1e9f).has_value());
}

static void test_plane_behind_ray() {
    // Plane is behind the ray origin
    Plane p{Vec3{0,-5,0}, Vec3{0,1,0}, white_mat()};
    Ray   r{Vec3{0,0,0}, Vec3{0,1,0}}; // ray going up, plane is below
    CHECK(!p.hit(r, 0.001f, 1e9f).has_value());
}

static void test_plane_t_max_clip() {
    Plane p{Vec3{0,0,0}, Vec3{0,1,0}, white_mat()};
    Ray   r{Vec3{0,5,0}, Vec3{0,-1,0}};
    CHECK(!p.hit(r, 0.001f, 3.0f).has_value()); // t=5 > t_max=3
}

static void test_plane_non_unit_normal_normalised() {
    // Constructor must normalise: passing (0,3,0) should behave the same as (0,1,0)
    Plane p_scaled{Vec3{0,0,0}, Vec3{0,3,0}, white_mat()};
    Plane p_unit  {Vec3{0,0,0}, Vec3{0,1,0}, white_mat()};

    CHECK(approx(p_scaled.normal.length(), 1.0f));

    // Both should produce the same hit point and t
    Ray r{Vec3{0,5,0}, Vec3{0,-1,0}};
    auto h_s = p_scaled.hit(r, 0.001f, 1e9f);
    auto h_u = p_unit.hit(r, 0.001f, 1e9f);
    CHECK(h_s.has_value() && h_u.has_value());
    CHECK(approx(h_s->t, h_u->t));
    CHECK(approx_vec(h_s->point, h_u->point));
}

int main() {
    test_ray_at();
    test_sphere_hit_front();
    test_sphere_hit_back_face();
    test_sphere_miss();
    test_sphere_behind_ray();
    test_sphere_t_max_clip();
    test_sphere_normal_unit_length();
    test_sphere_tangent();
    test_plane_hit();
    test_plane_normal_faces_ray();
    test_plane_parallel_miss();
    test_plane_behind_ray();
    test_plane_t_max_clip();
    test_plane_non_unit_normal_normalised();

    if (failures == 0) {
        std::printf("All shape tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) failed.\n", failures);
    return 1;
}
