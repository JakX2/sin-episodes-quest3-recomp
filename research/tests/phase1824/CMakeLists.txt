cmake_minimum_required(VERSION 3.18)
project(sin_phase1824_original_server_init_composition CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1824 integrates source exact native Win32 x86 virtual ABI, not host x64")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_server_init_composition_phase1824_test
  "${SIN_ROOT}/tests/test_original_server_init_composition_phase1824.cpp"
  "${SIN_ROOT}/src/original_module_init_phase658.cpp"
  "${SIN_ROOT}/src/original_server_autogamesystem_phase660.cpp"
)
target_include_directories(sin_original_server_init_composition_phase1824_test PRIVATE
  "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_server_init_composition_phase1824_test PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_server_init_composition_phase1824_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_server_init_composition_phase1824
  COMMAND sin_original_server_init_composition_phase1824_test)
