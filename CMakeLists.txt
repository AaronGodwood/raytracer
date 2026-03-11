cmake_minimum_required(VERSION 3.20)
project(raytracer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg toolchain sets this up; find packages normally
find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_executable(raytracer
    src/main.cpp
)

target_link_libraries(raytracer PRIVATE glfw glad::glad)

enable_testing()

add_executable(test_gradient tests/test_gradient.cpp)
target_include_directories(test_gradient PRIVATE src)
add_test(NAME gradient COMMAND test_gradient)

add_executable(test_vec3 tests/test_vec3.cpp)
target_include_directories(test_vec3 PRIVATE src)
add_test(NAME vec3 COMMAND test_vec3)

add_executable(test_shapes tests/test_shapes.cpp)
target_include_directories(test_shapes PRIVATE src)
add_test(NAME shapes COMMAND test_shapes)

add_executable(test_camera tests/test_camera.cpp)
target_include_directories(test_camera PRIVATE src)
add_test(NAME camera COMMAND test_camera)

add_executable(test_lighting tests/test_lighting.cpp)
target_include_directories(test_lighting PRIVATE src)
add_test(NAME lighting COMMAND test_lighting)

add_executable(test_cam_state tests/test_cam_state.cpp)
target_include_directories(test_cam_state PRIVATE src)
add_test(NAME cam_state COMMAND test_cam_state)

# Copy glfw3.dll next to the exe on Windows
if(WIN32)
    add_custom_command(TARGET raytracer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:glfw>
            $<TARGET_FILE_DIR:raytracer>
    )
endif()
