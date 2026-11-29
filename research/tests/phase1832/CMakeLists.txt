cmake_minimum_required(VERSION 3.20)
project(sin_phase1832_native_windows_game_dll_boot LANGUAGES C CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Phase1832 requires native Win32 x86 Source 2006 thiscall, not x64/Android")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
get_filename_component(SIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(PROXY "${SIN_ROOT}/pc/windows_x86_proxy")
set(OUTPUT "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
set_source_files_properties("${PROXY}/src/init_witness_phase1828.c" PROPERTIES LANGUAGE CXX)
function(setup_native target output)
 set_target_properties(${target} PROPERTIES PREFIX "" OUTPUT_NAME "${output}"
   RUNTIME_OUTPUT_DIRECTORY "${OUTPUT}")
 if(MSVC)
   target_compile_options(${target} PRIVATE /W4 /WX)
 else()
   target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
 endif()
endfunction()
# The very same production .c files and .def exports used by real
# owner-staged Windows game DLL targets, not replacement test shims.
add_library(sin_phase1832_client SHARED
  "${PROXY}/src/factory_proxy.c"
  "${PROXY}/src/init_witness_phase1828.c"
  "${PROXY}/src/client.def")
target_compile_definitions(sin_phase1832_client PRIVATE SIN_PC_PROXY_CLIENT=1)
target_link_libraries(sin_phase1832_client PRIVATE bcrypt)
setup_native(sin_phase1832_client client)
add_library(sin_phase1832_server SHARED
  "${PROXY}/src/factory_proxy.c"
  "${PROXY}/src/init_witness_phase1828.c"
  "${PROXY}/src/server.def")
target_compile_definitions(sin_phase1832_server PRIVATE SIN_PC_PROXY_SERVER=1)
target_link_libraries(sin_phase1832_server PRIVATE bcrypt)
setup_native(sin_phase1832_server server)
# Two entirely original-free synthetic sibling modules provide
# exactly native 31/48 virtual entries and real Init callbacks.
add_library(sin_phase1832_fake_client SHARED
  native_fake_game_original.cpp
  "${PROXY}/tests/fake_client.def")
target_compile_definitions(sin_phase1832_fake_client PRIVATE SIN_PHASE1832_BOOT_FAKE_CLIENT=1)
setup_native(sin_phase1832_fake_client sin_original_client)
add_library(sin_phase1832_fake_server SHARED
  native_fake_game_original.cpp
  "${PROXY}/tests/fake_server.def")
target_compile_definitions(sin_phase1832_fake_server PRIVATE SIN_PHASE1832_BOOT_FAKE_SERVER=1)
setup_native(sin_phase1832_fake_server sin_original_server)
add_executable(sin_phase1832_fake_source_engine_boot
  native_fake_source_engine_boot.cpp)
setup_native(sin_phase1832_fake_source_engine_boot sin_phase1832_fake_source_engine_boot)
add_dependencies(sin_phase1832_fake_source_engine_boot
  sin_phase1832_client sin_phase1832_server
  sin_phase1832_fake_client sin_phase1832_fake_server)
add_test(NAME sin_phase1832_native_proxy_game_dll_init_boot
  COMMAND $<TARGET_FILE:sin_phase1832_fake_source_engine_boot>)
set_tests_properties(sin_phase1832_native_proxy_game_dll_init_boot PROPERTIES
  WORKING_DIRECTORY "$<TARGET_FILE_DIR:sin_phase1832_fake_source_engine_boot>")
