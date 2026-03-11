#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "rgb.h"
#include "camera.h"
#include "scene.h"

// ── window / buffer dimensions ────────────────────────────────────────────────
static constexpr int WIDTH  = 800;
static constexpr int HEIGHT = 600;

// ── fullscreen-quad shaders ───────────────────────────────────────────────────
// The quad fills NDC [-1,1]² and maps UV (0,0)→bottom-left.
// We flip V so pixel (0,0) is the top-left of our CPU buffer.
static const char* kVertSrc = R"glsl(
#version 330 core
out vec2 uv;
void main() {
    vec2 pos = vec2((gl_VertexID & 1) * 2 - 1,
                    (gl_VertexID >> 1) * 2 - 1);
    uv  = pos * 0.5 + 0.5;
    uv.y = 1.0 - uv.y;   // flip so row 0 = top
    gl_Position = vec4(pos, 0.0, 1.0);
}
)glsl";

static const char* kFragSrc = R"glsl(
#version 330 core
in  vec2 uv;
out vec4 colour;
uniform sampler2D framebuffer;
void main() {
    colour = texture(framebuffer, uv);
}
)glsl";

// ── GL helpers ────────────────────────────────────────────────────────────────
static GLuint compile_shader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile error: %s\n", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

static GLuint build_program() {
    GLuint vs = compile_shader(GL_VERTEX_SHADER,   kVertSrc);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, kFragSrc);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader link error: %s\n", log);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

// ── scene ─────────────────────────────────────────────────────────────────────
static Scene build_scene() {
    Scene s;

    // Sphere — red/orange, shiny
    s.spheres.push_back(Sphere{
        Vec3{0.0f, 0.0f, -1.0f}, 0.5f,
        Material{Vec3{0.9f, 0.3f, 0.1f}, 0.05f, 0.8f, 0.6f, 64.0f}
    });

    // Ground plane — grey, matte
    s.planes.push_back(Plane{
        Vec3{0.0f, -0.5f, 0.0f},   // point on plane (sphere sits at y=0, radius=0.5)
        Vec3{0.0f,  1.0f, 0.0f},   // upward normal
        Material{Vec3{0.5f, 0.5f, 0.5f}, 0.1f, 0.8f, 0.1f, 4.0f}
    });

    // Key light — warm white, upper right
    s.lights.push_back(PointLight{Vec3{2.0f, 3.0f, 0.0f}, Vec3{1.0f, 0.95f, 0.8f}, 1.0f});

    return s;
}

static const Scene kScene = build_scene();

static uint8_t to_byte(float f) {
    return static_cast<uint8_t>(std::min(255.0f, f * 255.0f + 0.5f));
}

static RGB trace(const Ray& ray) {
    auto hit = kScene.hit(ray, 0.001f, 1e9f);
    if (hit) {
        Vec3 view_dir = (-ray.direction).normalize();
        Vec3 colour   = shade(*hit, kScene, view_dir);
        return {to_byte(colour.x), to_byte(colour.y), to_byte(colour.z)};
    }
    // Sky gradient: dark blue at horizon, slightly lighter at top
    float t = 0.5f * (ray.direction.normalize().y + 1.0f);
    Vec3 sky = Vec3{0.05f, 0.07f, 0.12f} * (1.0f - t) + Vec3{0.15f, 0.2f, 0.35f} * t;
    return {to_byte(sky.x), to_byte(sky.y), to_byte(sky.z)};
}

static void render(std::vector<RGB>& buf, const Camera& cam) {
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            // (0,0) is top-left in our buffer; camera uses (0,0) = bottom-left
            float u = (x + 0.5f) / WIDTH;
            float v = 1.0f - (y + 0.5f) / HEIGHT;
            buf[y * WIDTH + x] = trace(cam.ray_at(u, v));
        }
    }
}

// ── main ──────────────────────────────────────────────────────────────────────
int main() {
    if (!glfwInit()) {
        std::fprintf(stderr, "glfwInit failed\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Raytracer", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "glfwCreateWindow failed\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "GLAD init failed\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    GLuint program = build_program();
    if (!program) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    GLuint vao;
    glGenVertexArrays(1, &vao);

    Camera cam{
        Vec3{0, 0, 0},               // origin
        Vec3{0, 0, -1},              // target
        Vec3{0, 1, 0},               // up
        60.0f,
        static_cast<float>(WIDTH) / HEIGHT
    };

    std::vector<RGB> pixels(WIDTH * HEIGHT);
    render(pixels, cam);

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, WIDTH, HEIGHT, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "framebuffer"), 0);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glfwSwapBuffers(window);
    }

    glDeleteTextures(1, &tex);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
