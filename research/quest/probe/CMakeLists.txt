cmake_minimum_required(VERSION 3.16)
project(sin_quest_arm64_module_probe LANGUAGES CXX)

# Build this isolated module against an authorized Android NDK without
# compiling any Source engine, third-party SDK, retail DLL, or game asset.
# This is only an architecture/ABI contract compile, NOT engine execution.
add_library(sin_engine_probe SHARED ../../../src/engine_probe.cpp)
target_include_directories(sin_engine_probe PRIVATE ../../../include)
target_compile_features(sin_engine_probe PRIVATE cxx_std_17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(sin_engine_probe PRIVATE -Wall -Wextra -Wpedantic -fvisibility=hidden)
endif()
