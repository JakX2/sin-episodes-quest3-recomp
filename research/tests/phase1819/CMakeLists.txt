cmake_minimum_required(VERSION 3.18)
project(sin_phase1819_owner_gamma_compare CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1819 original owner x87 witness requires native Windows x86 only")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_phase1819_owner_gamma_compare
  "${SIN_ROOT}/research/tools/sin_owner_original_gamma_compare_phase1819.cpp")
target_include_directories(sin_phase1819_owner_gamma_compare PRIVATE
  "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_phase1819_owner_gamma_compare PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_phase1819_owner_gamma_compare PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
# Public CI is allowed to run ONLY this fake-source/no-original self-test.
# It will NOT execute or load any proprietary original game executable.
add_test(NAME sin_phase1819_public_original_free_self_test
  COMMAND $<TARGET_FILE:sin_phase1819_owner_gamma_compare> --self-test)
