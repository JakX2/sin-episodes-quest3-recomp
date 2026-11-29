cmake_minimum_required(VERSION 3.18)
project(sin_phase1810_native_client_commandline_material CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1810 test-only native Win32 x86 required")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(SIN_PHASE658 "${SIN_ROOT}/src/original_module_init_phase658.cpp")
add_library(sin_phase1810_stub_client SHARED
  native_client_commandline_material.cpp
  native_client_commandline_material.def
  "${SIN_PHASE658}")
add_executable(sin_phase1810_native_client_test
  "${SIN_ROOT}/tests/test_original_native_client_material_gate_phase1810.cpp"
  "${SIN_PHASE658}")
foreach(target sin_phase1810_stub_client sin_phase1810_native_client_test)
  target_include_directories(${target} PRIVATE "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()
set_target_properties(sin_phase1810_stub_client PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1810_stub_client")
add_test(NAME sin_phase1810_native_client_commandline_material
  COMMAND $<TARGET_FILE:sin_phase1810_native_client_test>
          $<TARGET_FILE:sin_phase1810_stub_client>)
