#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdint>
#include <cstdio>
#include <vector>

#include "pixel_buffer.h"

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
    // Two triangles covering the screen, generated from vertex ID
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

// ── helpers ───────────────────────────────────────────────────────────────────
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
    glfwSwapInterval(1); // vsync

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "GLAD init failed\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Build shader program and create a dummy VAO (required for core profile)
    GLuint program = build_program();
    if (!program) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    GLuint vao;
    glGenVertexArrays(1, &vao);

    // Allocate pixel buffer and fill with gradient
    std::vector<RGB> pixels(WIDTH * HEIGHT);
    fill_gradient(pixels, WIDTH, HEIGHT);

    // Create texture for the framebuffer
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, WIDTH, HEIGHT, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "framebuffer"), 0);

    // ── render loop ───────────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);

        // Upload pixel buffer to texture (will be a real render call later)
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, WIDTH, HEIGHT,
                        GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

        // Draw fullscreen quad (6 vertices, no VBO needed — positions from vertex ID)
        glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glfwSwapBuffers(window);
    }

    // Cleanup
    glDeleteTextures(1, &tex);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
