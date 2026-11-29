# Platform layer: the operating-system interface (platform.h) and its SDL2
# implementation, for the non-Windows builds (Linux, macOS, the browser).
find_package(SDL2 REQUIRED)
add_library(platform_sdl2 STATIC ${CMAKE_CURRENT_LIST_DIR}/sdl2/platform_sdl2.cpp)
target_include_directories(platform_sdl2 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
target_link_libraries(platform_sdl2 PUBLIC SDL2::SDL2)
