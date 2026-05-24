cmake_minimum_required(VERSION 3.20)
project(CacheSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()


# Engine library (shared between CLI and tests)
add_library(cache_engine
  src/CacheSet.cpp
  src/MissClassifier.cpp
  src/Prefetcher.cpp
  src/Stats.cpp
  src/Cache.cpp
  src/CacheHierarchy.cpp
  src/TraceParser.cpp
)
target_include_directories(cache_engine PUBLIC src)

# CLI binary
add_executable(cache_sim src/main.cpp)
target_link_libraries(cache_sim PRIVATE cache_engine)

# Google Test
include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
enable_testing()

# One test binary per test file
set(TEST_FILES
  tests/test_address_decomp.cpp
  tests/test_hit_miss.cpp
  tests/test_replacement.cpp
  tests/test_miss_classification.cpp
  tests/test_write_policy.cpp
  tests/test_hierarchy.cpp
  tests/test_edge_cases.cpp
  tests/test_reference_traces.cpp
)

foreach(tf ${TEST_FILES})
  get_filename_component(tname ${tf} NAME_WE)
  add_executable(${tname} ${tf})
  target_link_libraries(${tname} PRIVATE cache_engine GTest::gtest_main)
  add_test(NAME ${tname} COMMAND ${tname})
endforeach()
