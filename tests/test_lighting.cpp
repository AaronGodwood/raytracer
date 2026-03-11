#include <cmath>
#include <cstdio>

#include "../src/scene.h"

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

static Material white_mat() {
    return Material{Vec3{1,1,1}, 0.1f, 1.0f, 1.0f, 32.0f};
}

static PointLight white_light() {
    return PointLight{Vec3{0, 10, 0}, Vec3{1,1,1}, 1.0f};
}

// ── Phong ─────────────────────────────────────────────────────────────────────

static void test_phong_facing_light_is_bright() {
    // Normal and light_dir aligned → max diffuse
    Vec3 normal{0,1,0}, light_dir{0,1,0}, view_dir{0,1,0};
    Vec3 c = phong(white_light(), white_mat(), normal, light_dir, view_dir);
    // diffuse = 1.0 * 1.0 * dot(n,l)=1 → 1.0; specular also bright
    CHECK(c.x > 0.9f);
}

static void test_phong_back_face_zero_diffuse() {
    // Light is behind the surface (dot < 0) → diffuse contribution = 0
    Vec3 normal{0,1,0}, light_dir{0,-1,0}, view_dir{0,1,0};
    Vec3 c = phong(white_light(), white_mat(), normal, light_dir, view_dir);
    // diffuse = max(0, dot(n, l)) = max(0, -1) = 0
    // specular half-vector: (0,-1,0)+(0,1,0) = (0,0,0) → degenerate, spec = 0
    CHECK(c.x < 0.01f);
    CHECK(c.y < 0.01f);
    CHECK(c.z < 0.01f);
}

static void test_phong_perpendicular_no_diffuse() {
    // Light at 90° to surface normal → zero diffuse
    Vec3 normal{0,1,0}, light_dir{1,0,0}, view_dir{0,1,0};
    Vec3 c = phong(white_light(), white_mat(), normal, light_dir, view_dir);
    CHECK(c.x < 0.01f);
}

static void test_phong_light_colour_applied() {
    // Red light → only red channel lit
    PointLight red{Vec3{0,10,0}, Vec3{1,0,0}, 1.0f};
    Vec3 normal{0,1,0}, light_dir{0,1,0}, view_dir{0,1,0};
    Vec3 c = phong(red, white_mat(), normal, light_dir, view_dir);
    CHECK(c.x > 0.5f);
    CHECK(c.y < 0.01f);
    CHECK(c.z < 0.01f);
}

static void test_phong_intensity_scales_output() {
    PointLight dim  = white_light(); dim.intensity  = 0.5f;
    PointLight full = white_light(); full.intensity = 1.0f;
    Vec3 normal{0,1,0}, light_dir{0,1,0}, view_dir{0,1,0};
    Vec3 c_dim  = phong(dim,  white_mat(), normal, light_dir, view_dir);
    Vec3 c_full = phong(full, white_mat(), normal, light_dir, view_dir);
    CHECK(c_dim.x < c_full.x);
}

// ── Scene hit ─────────────────────────────────────────────────────────────────

static void test_scene_hit_closest() {
    // Two spheres on the same ray; closer one should be returned
    Scene s;
    s.spheres.push_back(Sphere{Vec3{0,0,5},  1.0f, white_mat()});
    s.spheres.push_back(Sphere{Vec3{0,0,10}, 1.0f, white_mat()});
    Ray r{Vec3{0,0,0}, Vec3{0,0,1}};
    auto h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(approx(h->t, 4.0f)); // front of nearer sphere
}

static void test_scene_sphere_and_plane() {
    // Plane below sphere; ray pointing between them should hit sphere first
    Scene s;
    s.spheres.push_back(Sphere{Vec3{0,0,-1}, 0.5f, white_mat()});
    s.planes.push_back(Plane{Vec3{0,-2,0}, Vec3{0,1,0}, white_mat()});
    Ray r{Vec3{0,0,0}, Vec3{0,0,-1}};
    auto h = s.hit(r, 0.001f, 1e9f);
    CHECK(h.has_value());
    CHECK(h->t < 2.0f); // sphere is closer than plane
}

// ── Shadows ───────────────────────────────────────────────────────────────────

static void test_in_shadow_blocked() {
    // A sphere sits between the point and the light
    Scene s;
    s.spheres.push_back(Sphere{Vec3{0,5,0}, 1.0f, white_mat()});
    // Point is at origin, light is at y=15; sphere at y=5 blocks it
    CHECK(s.in_shadow(Vec3{0,0,0}, Vec3{0,15,0}));
}

static void test_in_shadow_unblocked() {
    // Nothing between the point and the light
    Scene s;
    s.spheres.push_back(Sphere{Vec3{10,0,0}, 1.0f, white_mat()}); // off to the side
    CHECK(!s.in_shadow(Vec3{0,0,0}, Vec3{0,15,0}));
}

static void test_shade_ambient_only_in_shadow() {
    // Point in shadow → only ambient term
    Scene s;
    s.spheres.push_back(Sphere{Vec3{0,5,0}, 1.0f, white_mat()});
    s.lights.push_back(PointLight{Vec3{0,15,0}, Vec3{1,1,1}, 1.0f});

    Material mat{Vec3{1,0,0}, 0.1f, 1.0f, 0.0f, 1.0f}; // red, ka=0.1
    HitRecord hit{1.0f, Vec3{0,0,0}, Vec3{0,1,0}, mat};
    Vec3 view{0,1,0};
    Vec3 c = shade(hit, s, view);
    // Only ambient: 1.0 * 0.1 = 0.1 red, rest 0
    CHECK(approx(c.x, 0.1f, 0.01f));
    CHECK(c.y < 0.01f);
}

int main() {
    test_phong_facing_light_is_bright();
    test_phong_back_face_zero_diffuse();
    test_phong_perpendicular_no_diffuse();
    test_phong_light_colour_applied();
    test_phong_intensity_scales_output();
    test_scene_hit_closest();
    test_scene_sphere_and_plane();
    test_in_shadow_blocked();
    test_in_shadow_unblocked();
    test_shade_ambient_only_in_shadow();

    if (failures == 0) {
        std::printf("All lighting tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) failed.\n", failures);
    return 1;
}
