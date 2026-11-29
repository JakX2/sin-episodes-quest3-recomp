cmake_minimum_required(VERSION 3.18)
project(sin_phase1807_native_first_init_prefix CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1807 requires native x86 Windows, test-only DLLs")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_library(sin_phase1807_stub_client SHARED
  native_client_first_init.cpp native_client_first_init.def)
add_library(sin_phase1807_stub_server SHARED
  native_server_first_init.cpp native_server_first_init.def)
add_executable(sin_phase1807_native_init_test
  "${SIN_ROOT}/tests/test_original_native_init_first_prefix_phase1807.cpp")
foreach(target sin_phase1807_stub_client sin_phase1807_stub_server
               sin_phase1807_native_init_test)
  target_include_directories(${target} PRIVATE "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()
set_target_properties(sin_phase1807_stub_client PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1807_stub_client")
set_target_properties(sin_phase1807_stub_server PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1807_stub_server")
add_test(NAME sin_phase1807_native_x86_first_init_prefix
  COMMAND $<TARGET_FILE:sin_phase1807_native_init_test>
          $<TARGET_FILE:sin_phase1807_stub_client>
          $<TARGET_FILE:sin_phase1807_stub_server>)
