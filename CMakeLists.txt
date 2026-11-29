cmake_minimum_required(VERSION 3.16)
project(rts_port LANGUAGES C CXX)

# A modified version of EA's GPL v3 release of the 1996 Westwood RTS sources.
# Phase 1 target: 32-bit Windows, built by modern MinGW-w64 GCC (see PORTING.md).

set(GAME_LANGUAGE ENGLISH CACHE STRING "Text language: ENGLISH, GERMAN or FRENCH")
set_property(CACHE GAME_LANGUAGE PROPERTY STRINGS ENGLISH GERMAN FRENCH)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "This code assumes 32-bit pointers. Use cmake/mingw-i686.cmake.")
endif()

set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_EXTENSIONS ON)

# Flags shared by every target, chosen to match what the Watcom build assumed.
add_library(port_compat INTERFACE)
target_include_directories(port_compat INTERFACE ${CMAKE_SOURCE_DIR}/compat/include)
target_compile_options(port_compat INTERFACE
  -include ${CMAKE_SOURCE_DIR}/compat/include/watcom_compat.h
  -fsigned-char            # Watcom /j
  -fno-strict-aliasing     # pervasive type punning
  -fwrapv                  # code relies on wrapping signed arithmetic
  $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
  -w                       # warnings off until the code compiles; then re-enable
)

add_subdirectory(compat)
add_subdirectory(win32lib)
add_subdirectory(winvq)
add_subdirectory(code)
