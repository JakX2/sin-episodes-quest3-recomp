cmake_minimum_required(VERSION 3.18)
project(sin_phase1801_original_engine_usermessage CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_engine_usermessage_phase1801_test
  "${SIN_ROOT}/tests/test_original_engine_usermessage_frame_phase1801.cpp")
target_include_directories(sin_original_engine_usermessage_phase1801_test PRIVATE "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_engine_usermessage_phase1801_test PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_engine_usermessage_phase1801_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_engine_usermessage_phase1801
  COMMAND sin_original_engine_usermessage_phase1801_test)

add_executable(sin_original_engine_dd_bridge_phase1801_test
  "${SIN_ROOT}/tests/test_original_engine_usermessage_dd_bridge_phase1801.cpp")
target_include_directories(sin_original_engine_dd_bridge_phase1801_test PRIVATE "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_engine_dd_bridge_phase1801_test PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_engine_dd_bridge_phase1801_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_engine_dd_bridge_phase1801
  COMMAND sin_original_engine_dd_bridge_phase1801_test)
