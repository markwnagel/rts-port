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
    profile/wprofile.cpp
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
target_include_directories(wwlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(wwlib PUBLIC port_compat)

# rawfile/ is not part of win32lib.lib (see its makefile); the game has its own.

# Assembly routines still to be rewritten in C++ (TASM syntax, not built):
##   audio/auduncmp.asm
#   audio/olsosdec.asm
#   audio/soscodec.asm
#   drawbuff/bitblit.asm
#   drawbuff/clear.asm
#   drawbuff/drawline.asm
#   drawbuff/fillquad.asm
#   drawbuff/fillrect.asm
#   drawbuff/getclip.asm
#   drawbuff/getpix.asm
#   drawbuff/putpix.asm
#   drawbuff/remap.asm
#   drawbuff/scale.asm
#   drawbuff/stamp.asm
#   drawbuff/stmpcach.asm
#   drawbuff/szregion.asm
#   drawbuff/tobuff.asm
#   drawbuff/topage.asm
#   drawbuff/txtprnt.asm
#   font/setfpal.asm
#   font/textprnt.asm
#   iff/lcwcomp.asm
#   iff/lcwuncmp.asm
#   iff/pack2pln.asm
#   keyboard/wwmouse.asm
#   mem/mem_copy.asm
#   mem/vmpagein.asm
#   misc/cliprect.asm
#   misc/crc.asm
#   misc/detproc.asm
#   misc/facing16.asm
#   misc/facing8.asm
#   misc/facingff.asm
#   misc/fading.asm
#   misc/opsys.asm
#   misc/random.asm
#   misc/reverse.asm
#   misc/shakescr.asm
#   palette/pal.asm
#   profile/aprofile.asm
#   shape/drawshp.asm
#   shape/ds_dn.asm
#   shape/ds_dr.asm
#   shape/ds_ds.asm
#   shape/ds_dsr.asm
#   shape/ds_lrs.asm
#   shape/ds_ls.asm
#   shape/ds_lsrs.asm
#   shape/ds_lss.asm
#   shape/ds_rrs.asm
#   shape/ds_rs.asm
#   shape/ds_rsrs.asm
#   shape/ds_rss.asm
#   shape/ds_table.asm
#   shape/setshape.asm
#   shape/shape.asm
#   wsa/xordelta.asm
