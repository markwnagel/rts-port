# Westwood Win32 support library (graphics buffers, shapes, fonts, input, timers).
add_library(wwlib STATIC
    audio/audio_c.cpp
    audio/soundint.cpp
    audio/soundio.cpp
    audio/soundlck.cpp
    dipthong/_diptabl.cpp
    dipthong/dipthong.cpp
    drawbuff/buffer.cpp
    drawbuff/buffglbl.cpp
    drawbuff/drawbuff_c.cpp
    drawbuff/drawrect.cpp
    drawbuff/gbuffer.cpp
    drawbuff/iconcach.cpp
    drawbuff/regionsz.cpp
    drawbuff/txtprnt_c.cpp
    font/font.cpp
    font/loadfont.cpp
    font/set_font.cpp
    iff/iff.cpp
    iff/lcw_c.cpp
    iff/load.cpp
    iff/loadpcx.cpp
    iff/loadpict.cpp
    iff/writelbm.cpp
    iff/writepcx.cpp
    keyboard/keyboard.cpp
    keyboard/mouse.cpp
    keyboard/wwmouse_c.cpp
    mem/alloc.cpp
    mem/mem.cpp
    mem/newdel.cpp
    misc/ddraw.cpp
    misc/delay.cpp
    misc/exit.cpp
    misc/findargv.cpp
    misc/irandom.cpp
    misc/lib.cpp
    misc/misc_c.cpp
    misc/version.cpp
    mono/mono.cpp
    palette/loadpal.cpp
    palette/morphpal.cpp
    palette/pal_c.cpp
    palette/palette.cpp
    playcd/getcd.cpp
    profile/aprofile_c.cpp
    shape/getshape.cpp
    shape/prioinit.cpp
    shape/shape_c.cpp
    tile/iconset.cpp
    timer/timer.cpp
    timer/timerdwn.cpp
    timer/timerini.cpp
    wincomm/modemreg.cpp
    wincomm/wincomm.cpp
    wsa/wsa.cpp
    wsa/xordelta_c.cpp
    ww_win/windows.cpp
    ww_win/winhide.cpp
)
if(PORT_PLATFORM STREQUAL "SDL2")
  # Not part of the SDL2 build: serial-modem support (modem play is not
  # supported there) and the library's keyboard class (the game has its own,
  # code/key.cpp).
  get_target_property(WWLIB_SOURCES wwlib SOURCES)
  list(REMOVE_ITEM WWLIB_SOURCES wincomm/wincomm.cpp wincomm/modemreg.cpp keyboard/keyboard.cpp)
  set_property(TARGET wwlib PROPERTY SOURCES ${WWLIB_SOURCES})
endif()
target_include_directories(wwlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(wwlib PUBLIC port_compat)

# profile/wprofile.cpp (the sampling profiler) is left out: it needs the
# library's own RawFileClass, which clashes with the game's. Profiling is off;
# profile/aprofile_c.cpp has do-nothing entry points.

# rawfile/ is not part of win32lib.lib (see its makefile); the game has its own.

# The original TASM (.asm) sources stay alongside for reference but are not
# built: the routines this build needs have C++ versions in *_c.cpp files.
# See PORTING.md for the full list.
