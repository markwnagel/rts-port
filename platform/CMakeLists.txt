# Platform layer: the operating-system interface (platform.h) and its
# implementations: SDL2 (Linux, macOS, ...) or the browser (Emscripten).
# Either way the library is reachable as port_platform.
if(PORT_PLATFORM STREQUAL "WEB")
  add_library(platform_web STATIC ${CMAKE_CURRENT_LIST_DIR}/web/platform_web.cpp ${CMAKE_CURRENT_LIST_DIR}/common/resolve_path.cpp)
  target_include_directories(platform_web PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
  add_library(port_platform ALIAS platform_web)
else()
  find_package(SDL2 REQUIRED)
  add_library(platform_sdl2 STATIC ${CMAKE_CURRENT_LIST_DIR}/sdl2/platform_sdl2.cpp ${CMAKE_CURRENT_LIST_DIR}/common/resolve_path.cpp)
  target_include_directories(platform_sdl2 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
  target_link_libraries(platform_sdl2 PUBLIC SDL2::SDL2)
  add_library(port_platform ALIAS platform_sdl2)
endif()
