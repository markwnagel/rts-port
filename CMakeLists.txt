cmake_minimum_required(VERSION 3.16)
project(rts_port LANGUAGES C CXX)

# A modified version of EA's GPL v3 release of the 1996 Westwood RTS sources.
# Phase 1 target: 32-bit Windows, built by modern MinGW-w64 GCC (see PORTING.md).

set(GAME_LANGUAGE ENGLISH CACHE STRING "Text language: ENGLISH, GERMAN or FRENCH")
set_property(CACHE GAME_LANGUAGE PROPERTY STRINGS ENGLISH GERMAN FRENCH)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "This code assumes 32-bit pointers. Use cmake/mingw-i686.cmake (Windows) or cmake/linux-i686.cmake (SDL2).")
endif()

# WIN32: the original Win32/DirectX code, built with MinGW-w64.
# SDL2: the same code on the platform layer (platform/), with the parts of the
#       Windows API it uses emulated in compat/win32/. Work in progress.
if(WIN32)
  set(PORT_PLATFORM_DEFAULT WIN32)
else()
  set(PORT_PLATFORM_DEFAULT SDL2)
endif()
set(PORT_PLATFORM ${PORT_PLATFORM_DEFAULT} CACHE STRING "WIN32 or SDL2")
set_property(CACHE PORT_PLATFORM PROPERTY STRINGS WIN32 SDL2)

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_EXTENSIONS ON)

# Flags shared by every target, chosen to match what the Watcom build assumed.
add_library(port_compat INTERFACE)
if(PORT_PLATFORM STREQUAL "SDL2")
  # windows.h and friends, emulated; searched before compat/include.
  target_include_directories(port_compat INTERFACE ${CMAKE_SOURCE_DIR}/compat/win32/include)
  target_compile_definitions(port_compat INTERFACE PORT_SDL2=1)
endif()
target_include_directories(port_compat INTERFACE ${CMAKE_SOURCE_DIR}/compat/include)
target_compile_options(port_compat INTERFACE
  -include ${CMAKE_SOURCE_DIR}/compat/include/watcom_compat.h
  -fsigned-char            # Watcom /j
  -fno-strict-aliasing     # pervasive type punning
  -fwrapv                  # code relies on wrapping signed arithmetic
  $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
  -w                       # warnings off until the code compiles; then re-enable
)

if(PORT_PLATFORM STREQUAL "SDL2")
  add_subdirectory(platform)
  add_subdirectory(compat/win32)
endif()
add_subdirectory(compat)
add_subdirectory(win32lib)
if(PORT_PLATFORM STREQUAL "WIN32")
  add_subdirectory(winvq)
  add_subdirectory(code)
endif()

if(PORT_PLATFORM STREQUAL "SDL2")
  # The library on the SDL2 platform layer, tested headless.
  add_executable(wwlib_sdl_test tests/wwlib_sdl_test.cpp)
  target_link_libraries(wwlib_sdl_test PRIVATE wwlib win32emu platform_sdl2)
endif()
