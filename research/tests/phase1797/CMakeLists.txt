cmake_minimum_required(VERSION 3.18)
project(sin_phase1797_original_dddecisionmade_host CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_dddecisionmade_server_replay_phase1797_test
  "${SIN_REPO_ROOT}/tests/test_original_dd_decisionmade_server_replay_phase1797.cpp")
target_include_directories(sin_original_dddecisionmade_server_replay_phase1797_test
  PRIVATE "${SIN_REPO_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_dddecisionmade_server_replay_phase1797_test
    PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_dddecisionmade_server_replay_phase1797_test
    PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_dddecisionmade_server_replay_phase1797
  COMMAND sin_original_dddecisionmade_server_replay_phase1797_test)
