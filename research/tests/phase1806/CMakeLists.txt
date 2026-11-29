cmake_minimum_required(VERSION 3.18)
project(sin_phase1806_native_win32_message_vtable_smoke CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1806 requires native 32-bit Windows; never use retail DLLs")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_library(sin_phase1806_stub_client SHARED
  native_stub_client.cpp native_stub_client.def)
add_library(sin_phase1806_stub_server SHARED
  native_stub_server.cpp native_stub_server.def)
add_executable(sin_phase1806_native_loader_test
  "${SIN_ROOT}/tests/test_original_native_win32_message_vtables_phase1806.cpp")
foreach(target sin_phase1806_stub_client sin_phase1806_stub_server
               sin_phase1806_native_loader_test)
  target_include_directories(${target} PRIVATE "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()
set_target_properties(sin_phase1806_stub_client PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1806_stub_client")
set_target_properties(sin_phase1806_stub_server PROPERTIES
  PREFIX "" OUTPUT_NAME "sin_phase1806_stub_server")
add_test(NAME sin_phase1806_native_load_and_call
  COMMAND $<TARGET_FILE:sin_phase1806_native_loader_test>
          $<TARGET_FILE:sin_phase1806_stub_client>
          $<TARGET_FILE:sin_phase1806_stub_server>)
