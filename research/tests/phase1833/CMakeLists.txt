cmake_minimum_required(VERSION 3.18)
project(sin_phase1833_original_client_post_material_init_gates CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_client_gates_phase1833_test
  "${SIN_ROOT}/tests/test_original_client_post_material_gates_phase1833.cpp")
target_include_directories(sin_original_client_gates_phase1833_test PRIVATE
  "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_client_gates_phase1833_test PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_client_gates_phase1833_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_client_post_material_init_gates_phase1833
  COMMAND sin_original_client_gates_phase1833_test)
