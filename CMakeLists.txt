cmake_minimum_required(VERSION 3.20)
project(markdown_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(MDE_BUILD_TESTS "Build unit tests" ON)
option(MDE_BUILD_BENCHMARKS "Build Google Benchmark latency benchmarks" ON)

add_library(markdown_engine
  src/geo.cpp
  src/matching_engine.cpp
)
target_include_directories(markdown_engine PUBLIC include)
if(MSVC)
  target_compile_options(markdown_engine PRIVATE /W4)
else()
  target_compile_options(markdown_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(mde_replay tools/replay.cpp)
target_include_directories(mde_replay PRIVATE tools)
target_link_libraries(mde_replay PRIVATE markdown_engine)

include(FetchContent)

if(MDE_BUILD_TESTS)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  add_executable(mde_tests tests/geo_test.cpp tests/matching_engine_test.cpp)
  target_link_libraries(mde_tests PRIVATE markdown_engine GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(mde_tests)
endif()

if(MDE_BUILD_BENCHMARKS)
  FetchContent_Declare(
    benchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.9.1
    GIT_SHALLOW TRUE
  )
  set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(benchmark)

  add_executable(mde_bench bench/matching_bench.cpp)
  target_link_libraries(mde_bench PRIVATE markdown_engine benchmark::benchmark)
endif()
