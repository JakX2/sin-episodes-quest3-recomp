cmake_minimum_required(VERSION 3.18)
project(sin_phase1827_original_dictionary_vector CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(sin_original_dictionary_vector_phase1827_test
  "${SIN_ROOT}/tests/test_original_dictionary_vector_phase1827.cpp")
target_include_directories(sin_original_dictionary_vector_phase1827_test PRIVATE
  "${SIN_ROOT}/include")
if(MSVC)
  target_compile_options(sin_original_dictionary_vector_phase1827_test PRIVATE /W4 /WX /EHsc)
else()
  target_compile_options(sin_original_dictionary_vector_phase1827_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME sin_original_dictionary_vector_phase1827
  COMMAND sin_original_dictionary_vector_phase1827_test)
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  add_executable(sin_original_dictionary_vector_native_phase1827_test
    "${SIN_ROOT}/tests/test_original_dictionary_vector_native_phase1827.cpp"
    "${SIN_ROOT}/src/original_server_autogamesystem_phase660.cpp")
  target_include_directories(sin_original_dictionary_vector_native_phase1827_test PRIVATE
    "${SIN_ROOT}/include")
  if(MSVC)
    target_compile_options(sin_original_dictionary_vector_native_phase1827_test PRIVATE /W4 /WX /EHsc)
  else()
    target_compile_options(sin_original_dictionary_vector_native_phase1827_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME sin_original_dictionary_vector_native_phase1827
    COMMAND sin_original_dictionary_vector_native_phase1827_test)
endif()
