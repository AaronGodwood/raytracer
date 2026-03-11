# Raytracer

A CPU raytracer written in C++20, rendered in real-time to a GLFW window via an OpenGL texture upload. Built phase by phase as both a graphics learning exercise and an experiment in AI-assisted development with Claude Code.

## Features

- **Shapes**: spheres and infinite planes with ray-intersection tests
- **Lighting**: Blinn-Phong shading with ambient, diffuse, and specular terms
- **Shadows**: shadow rays with epsilon offset to prevent self-intersection
- **Scene**: 4 spheres, a ground plane, and a two-light setup (warm key + cool fill)
- **Camera**: orbit camera with yaw/pitch control and horizontal WASD movement
- **Display**: CPU pixel buffer uploaded to an OpenGL texture each frame; only re-renders when the camera moves

## Controls

| Key | Action |
|---|---|
| Arrow keys | Orbit camera around scene |
| W / S | Move forward / back (horizontal) |
| A / D | Strafe left / right |
| Escape | Quit |

## Architecture

```
src/
  vec3.h          — Vec3 (points, directions, colours)
  ray.h           — Ray (origin + direction, at(t))
  material.h      — Material (colour, ambient/diffuse/specular/shininess)
  shapes.h        — Sphere, Plane, HitRecord
  lighting.h      — PointLight, phong()
  scene.h         — Scene (hit query, shadow test, shade())
  camera.h        — Pinhole camera with look-at construction
  cam_state.h     — Orbit camera state (yaw, pitch, distance)
  rgb.h           — RGB pixel struct
  pixel_buffer.h  — fill_gradient() (Phase 1 test helper)
  main.cpp        — GLFW window, GL texture, render loop
tests/
  test_vec3.cpp
  test_shapes.cpp
  test_camera.cpp
  test_lighting.cpp
  test_cam_state.cpp
  test_gradient.cpp
```

All raytracing logic is pure CPU C++. OpenGL is used only to blit the finished pixel buffer to the screen — no shaders do any rendering work.

## Dependencies

- **GLFW 3** — windowing
- **GLAD** — OpenGL loader
- Both sourced via [vcpkg](https://github.com/microsoft/vcpkg)
- **CMake 3.20+** (bundled with Visual Studio 2022)
- **MSVC** (VS2022 Community)

## Building

```powershell
.\build.ps1   # configure + build (Debug)
.\test.ps1    # run all tests via ctest
```

The executable and `glfw3.dll` are placed in `build\Debug\`.

---

## This project as a Claude Code experiment

This codebase was built almost entirely through Claude Code — Anthropic's CLI for Claude — and served as a deliberate test of how far a well-configured AI coding workflow can take a project from nothing to a working application.

### The setup

Two things made the biggest difference: a good `CLAUDE.md` and a set of custom skills.

**`CLAUDE.md`** (the per-user config file Claude Code reads on every session) established preferences upfront: functional style over classes where sensible, no unnecessary comments, conventional commits, always run tests before considering a task done. This meant Claude didn't have to be corrected on style repeatedly — it just followed the conventions from the start.

**Skills** are user-defined slash commands that expand to full prompts. Four were used throughout:

- `/commit` — generated conventional commit messages from staged changes, splitting feat/test/refactor automatically
- `/review` — read-only diff review grouped into must-fix / should-fix / nit, run after each phase
- `/test` — detected the assert-based test runner from existing files and generated tests matching the project's conventions
- `/plan` — produced `plan.md` before any code was written, establishing phases, file layout, and key decisions upfront

### What worked well

**The review → fix loop was fast.** Running `/review` after each phase caught real issues: missing `#include`s, shader error handling that continued after failure, a hardcoded focal-length offset in the camera that would have broken Phase 7 camera movement. Fixing these before moving on kept the codebase clean rather than accumulating technical debt.

**Skills made repetitive tasks disappear.** Writing a commit message, reviewing a diff, generating tests for a new module — all of these are things that normally take disproportionate time relative to their value. With skills, they became single commands.

**Phase-gating kept scope tight.** The plan defined clear checkpoints (gradient in window → white sphere → shaded sphere → shadow → full scene). Claude worked within one phase at a time rather than trying to build everything at once, which meant each phase was reviewable and testable before moving forward.

**`CLAUDE.md` conventions propagated automatically.** Because the global config specified conventional commits, no verbose logging, comments only for *why* not *what*, these weren't things that needed to be re-stated in each session.

### Where there was friction

**The shell environment caused build tooling friction.** The bash shell inside VS Code on Windows didn't pass through `cmd.exe` output cleanly, so getting the initial CMake + MSVC build working required a PowerShell script (`build.ps1`) rather than a simple shell command. Once that was established it was fine, but it took a few iterations.

**Some issues needed two review passes.** A few fixes introduced their own small problems (e.g. removing an include that was also providing a needed type). The `/review` skill caught these on the next pass, but it's a reminder that automated review doesn't replace building and running the code.

**Test coverage of GL/GLFW code is zero.** The rendering pipeline, input handling, and window lifecycle are untested by unit tests. The `CamState` struct had to be extracted to its own header before it could be tested at all. In a real project you'd want more integration-level testing here.

### Overall

The workflow — plan → implement phase → review → fix → test → commit — turned out to be a good rhythm. The skills meant context didn't have to be re-established each time ("remember we use conventional commits"), and the `CLAUDE.md` file meant style preferences applied automatically across all sessions. The total time from empty directory to a working, tested raytracer with camera controls was a few hours of active conversation.

Whether this replaces understanding the domain — no. But it significantly compresses the gap between "I know what I want to build" and "I have something working and tested."
