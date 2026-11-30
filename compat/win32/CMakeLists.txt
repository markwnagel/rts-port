# The parts of the Windows API (and DirectX) that the code uses, emulated on
# the platform layer. Only for PORT_PLATFORM=SDL2.
file(GLOB WIN32EMU_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(win32emu STATIC ${WIN32EMU_SOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/include/windows.h)
target_link_libraries(win32emu PUBLIC port_platform port_compat)
target_link_libraries(port_compat INTERFACE win32emu)
