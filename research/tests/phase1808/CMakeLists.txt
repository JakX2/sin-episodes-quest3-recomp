cmake_minimum_required(VERSION 3.18)
project(sin_phase1808_native_required_factory_queries CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1808 only builds synthetic native x86 Windows DLL tests")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(SIN_ORIGINAL_PHASE658 "${SIN_ROOT}/src/original_module_init_phase658.cpp")
add_library(sin_phase1808_stub_client SHARED
  native_client_required_prefix.cpp native_client_required_prefix.def
  "${SIN_ORIGINAL_PHASE658}")
add_library(sin_phase1808_stub_server SHARED
  native_server_required_prefix.cpp native_server_required_prefix.def
  "${SIN_ORIGINAL_PHASE658}")
add_executable(sin_phase1808_native_loader_test
  "${SIN_ROOT}/tests/test_original_native_required_factory_prefix_phase1808.cpp"
  "${SIN_ORIGINAL_PHASE658}")
foreach(target sin_phase1808_stub_client sin_phase1808_stub_server
               sin_phase1808_native_loader_test)
  target_include_directories(${target} PRIVATE "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()
set_target_properties(sin_phase1808_stub_client PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1808_stub_client")
set_target_properties(sin_phase1808_stub_server PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1808_stub_server")
add_test(NAME sin_phase1808_native_required_factory_prefix
  COMMAND $<TARGET_FILE:sin_phase1808_native_loader_test>
          $<TARGET_FILE:sin_phase1808_stub_client>
          $<TARGET_FILE:sin_phase1808_stub_server>)
