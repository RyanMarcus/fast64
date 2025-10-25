cmake_minimum_required(VERSION 3.25)
project(fast64_cpp VERSION 0.1.0 LANGUAGES CXX)

# Require C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include FetchContent for Google Highway
include(FetchContent)

# Fetch Google Highway
FetchContent_Declare(
    highway
    GIT_REPOSITORY https://github.com/google/highway.git
    GIT_TAG        1.2.0
)

set(HWY_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(HWY_ENABLE_EXAMPLES OFF CACHE BOOL "" FORCE)
set(HWY_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(highway)

# Compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -march=native)
    if(CMAKE_BUILD_TYPE MATCHES Release)
        add_compile_options(-O3)
    endif()
elseif(MSVC)
    add_compile_options(/W4)
    if(CMAKE_BUILD_TYPE MATCHES Release)
        add_compile_options(/O2)
    endif()
endif()

# Main library
add_library(fast64_cpp
    cpp/fast64.cpp
    cpp/lookup.cpp
)

target_include_directories(fast64_cpp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp
)

target_link_libraries(fast64_cpp
    PUBLIC hwy
)

# Optional: Build tests
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()

    # Fetch Catch2 (header-only)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.1
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(fast64_tests
        cpp/tests.cpp
    )

    target_link_libraries(fast64_tests
        PRIVATE fast64_cpp
        PRIVATE Catch2::Catch2WithMain
    )

    include(CTest)
    include(Catch)
    catch_discover_tests(fast64_tests)
endif()

# Optional: Build benchmarks
option(BUILD_BENCHMARKS "Build benchmarks" OFF)
if(BUILD_BENCHMARKS)
    find_package(benchmark QUIET)
    if(benchmark_FOUND)
        add_executable(fast64_bench
            cpp/benchmark.cpp
        )
        target_link_libraries(fast64_bench
            fast64_cpp
            benchmark::benchmark
        )
    else()
        message(WARNING "Google Benchmark not found - benchmarks will not be built")
    endif()
endif()
