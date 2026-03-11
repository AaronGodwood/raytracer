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

# Copy glfw3.dll next to the exe on Windows
if(WIN32)
    add_custom_command(TARGET raytracer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:glfw>
            $<TARGET_FILE_DIR:raytracer>
    )
endif()
