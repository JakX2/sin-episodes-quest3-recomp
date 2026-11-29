cmake_minimum_required(VERSION 3.18)
project(sin_phase1802_original_engine_usermessage_receive CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_engine_usermessage_receive_phase1802_test
  "${SIN_ROOT}/tests/test_original_engine_usermessage_receive_phase1802.cpp")
add_executable(sin_original_engine_dd_receive_phase1802_test
  "${SIN_ROOT}/tests/test_original_engine_usermessage_dd_bridge_phase1802.cpp")
foreach(target sin_original_engine_usermessage_receive_phase1802_test
               sin_original_engine_dd_receive_phase1802_test)
  target_include_directories(${target} PRIVATE "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()
add_test(NAME sin_original_engine_usermessage_receive_phase1802
  COMMAND sin_original_engine_usermessage_receive_phase1802_test)
add_test(NAME sin_original_engine_dd_receive_phase1802
  COMMAND sin_original_engine_dd_receive_phase1802_test)
