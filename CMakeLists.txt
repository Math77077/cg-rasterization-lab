cmake_minimum_required(VERSION 3.14)
project(RasterLab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.0
)
FetchContent_MakeAvailable(raylib)

add_executable(rasterizador
    src/main.cpp
    src/core.cpp
    src/lines.cpp
    src/circles.cpp
    src/fill.cpp
    src/bezier.cpp
    src/clipping.cpp
    src/compute.cpp
    src/render.cpp
    src/export.cpp
    src/benchmark.cpp
)
target_include_directories(rasterizador PRIVATE include)
target_link_libraries(rasterizador PRIVATE raylib)