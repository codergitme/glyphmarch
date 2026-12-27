cmake_minimum_required(VERSION 3.16)
project(glyphmarch VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(glyphmarch_core STATIC
    src/scene.cpp
    src/renderer.cpp
    src/output.cpp
)
target_include_directories(glyphmarch_core PUBLIC src)
target_compile_options(glyphmarch_core PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O3 -march=native>
)
target_link_libraries(glyphmarch_core PUBLIC Threads::Threads)

add_executable(glyphmarch src/main.cpp)
target_link_libraries(glyphmarch PRIVATE glyphmarch_core)
target_compile_options(glyphmarch PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O3 -march=native>
)

enable_testing()
add_executable(glyphmarch_tests tests/test_sdf.cpp)
target_link_libraries(glyphmarch_tests PRIVATE glyphmarch_core)
target_compile_options(glyphmarch_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME sdf_tests COMMAND glyphmarch_tests)
