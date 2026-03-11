#include <cassert>
#include <cmath>
#include <cstdio>

#include "../src/vec3.h"

static int failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures; \
        } \
    } while (false)

static bool approx(float a, float b, float eps = 1e-5f) {
    return std::fabs(a - b) < eps;
}
static bool approx_vec(Vec3 a, Vec3 b, float eps = 1e-5f) {
    return approx(a.x, b.x, eps) && approx(a.y, b.y, eps) && approx(a.z, b.z, eps);
}

static void test_add() {
    Vec3 a{1, 2, 3}, b{4, 5, 6};
    Vec3 r = a + b;
    CHECK(approx_vec(r, {5, 7, 9}));
}

static void test_sub() {
    Vec3 a{5, 7, 9}, b{1, 2, 3};
    CHECK(approx_vec(a - b, {4, 5, 6}));
}

static void test_scalar_mul() {
    Vec3 v{1, 2, 3};
    CHECK(approx_vec(v * 2.0f, {2, 4, 6}));
    CHECK(approx_vec(2.0f * v, {2, 4, 6}));
}

static void test_scalar_div() {
    Vec3 v{4, 6, 8};
    CHECK(approx_vec(v / 2.0f, {2, 3, 4}));
}

static void test_negate() {
    Vec3 v{1, -2, 3};
    CHECK(approx_vec(-v, {-1, 2, -3}));
}

static void test_component_mul() {
    Vec3 a{1, 2, 3}, b{4, 5, 6};
    CHECK(approx_vec(a * b, {4, 10, 18}));
}

static void test_dot() {
    Vec3 a{1, 0, 0}, b{0, 1, 0};
    CHECK(approx(a.dot(b), 0.0f));           // perpendicular

    Vec3 c{1, 2, 3}, d{4, 5, 6};
    CHECK(approx(c.dot(d), 32.0f));          // 4+10+18
}

static void test_cross() {
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    CHECK(approx_vec(x.cross(y), z));        // right-hand rule
    CHECK(approx_vec(y.cross(x), -z));
    CHECK(approx_vec(x.cross(x), {0,0,0})); // parallel → zero
}

static void test_length() {
    Vec3 v{3, 4, 0};
    CHECK(approx(v.length(), 5.0f));
    CHECK(approx(v.length_sq(), 25.0f));
}

static void test_normalize() {
    Vec3 v{3, 4, 0};
    Vec3 n = v.normalize();
    CHECK(approx(n.length(), 1.0f));
    CHECK(approx(n.x, 0.6f));
    CHECK(approx(n.y, 0.8f));
}

static void test_normalize_axis() {
    CHECK(approx_vec(Vec3{1,0,0}.normalize(), {1,0,0}));
    CHECK(approx_vec(Vec3{0,1,0}.normalize(), {0,1,0}));
    CHECK(approx_vec(Vec3{0,0,1}.normalize(), {0,0,1}));
}

static void test_add_assign() {
    Vec3 v{1, 2, 3};
    v += Vec3{4, 5, 6};
    CHECK(approx_vec(v, {5, 7, 9}));
}

int main() {
    test_add();
    test_sub();
    test_scalar_mul();
    test_scalar_div();
    test_negate();
    test_component_mul();
    test_dot();
    test_cross();
    test_length();
    test_normalize();
    test_normalize_axis();
    test_add_assign();

    if (failures == 0) {
        std::printf("All vec3 tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) failed.\n", failures);
    return 1;
}
