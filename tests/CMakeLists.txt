# Host-native tests for the C++ versions of the original assembly routines.
# Independent of the Windows build:
#   cmake -S tests -B build-tests && cmake --build build-tests && ./build-tests/test_ports
cmake_minimum_required(VERSION 3.16)
project(rts_port_tests LANGUAGES CXX)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_executable(test_ports
  test_ports.cpp
  ${ROOT}/win32lib/drawbuff/drawbuff_c.cpp
  ${ROOT}/win32lib/iff/lcw_c.cpp
  ${ROOT}/win32lib/wsa/xordelta_c.cpp
  ${ROOT}/win32lib/audio/audio_c.cpp
  ${ROOT}/win32lib/misc/misc_c.cpp
  ${ROOT}/winvq/vqm32/vqm32_c.cpp
  ${ROOT}/code/2keyfbuf_c.cpp
)
target_include_directories(test_ports PRIVATE ${ROOT}/win32lib/include)
# The ports keep the original's __cdecl annotations; they mean nothing here.
target_compile_definitions(test_ports PRIVATE __cdecl=)
target_compile_options(test_ports PRIVATE -fno-strict-aliasing -fsanitize=address,undefined -g)
target_link_options(test_ports PRIVATE -fsanitize=address,undefined)

# The SDL2 platform layer, tested headless (SDL dummy video and audio drivers).
# Skipped if SDL2 is not installed.
find_package(SDL2 QUIET)
if(SDL2_FOUND)
  include(${ROOT}/platform/CMakeLists.txt)
  add_executable(platform_selftest platform_selftest.cpp ${ROOT}/win32lib/drawbuff/drawbuff_c.cpp)
  target_include_directories(platform_selftest PRIVATE ${ROOT}/win32lib/include)
  target_compile_definitions(platform_selftest PRIVATE __cdecl=)
  target_link_libraries(platform_selftest PRIVATE platform_sdl2)
  target_compile_options(platform_selftest PRIVATE -fsanitize=address,undefined -g)
  target_link_options(platform_selftest PRIVATE -fsanitize=address,undefined)
else()
  message(STATUS "SDL2 not found: platform_selftest skipped")
endif()
