# VQA movie player library (Win32 variant).
add_library(vqa STATIC
    vqa32/audio.cpp
    vqa32/caption.cpp
    vqa32/config.cpp
    vqa32/drawer.cpp
    vqa32/dstream.cpp
    vqa32/loader.cpp
    vqa32/monodisp.cpp
    vqa32/task.cpp
    vqa32/vertag.cpp
    vqm32/audzap.cpp
    vqm32/captoken.cpp
    vqm32/chrwidth.cpp
    vqm32/font.cpp
    vqm32/huffcmp.cpp
    vqm32/iff.cpp
    vqm32/mem.cpp
    vqm32/mixfile.cpp
    vqm32/profile.cpp
    vqm32/sortpal.cpp
    vqm32/targa.cpp
    vqm32/testvb.cpp
    vqm32/vertag.cpp
    vqm32/vqm32_c.cpp
    vqm32/xmodepg.cpp
)
target_include_directories(vqa PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(vqa PUBLIC port_compat wwlib)	# shares LCW and other routines

# DOS-only (Phar Lap extender, VESA/VGA modes), not part of the Win32 build:
#   vqm32/vesablit.cpp vqm32/vesavid.cpp vqm32/video.cpp

# The original TASM (.asm) sources stay alongside for reference but are not
# built: the routines this build needs have C++ versions in *_c.cpp files.
# See PORTING.md for the full list.
