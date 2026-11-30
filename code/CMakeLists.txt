# The game itself. Source list mirrors the WIN32 object list in code/makefile.
add_executable(game WIN32
    2keyfbuf_c.cpp
    2keyfram.cpp
    _wsproto.cpp
    aadata.cpp
    abstract.cpp
    adata.cpp
    aircraft.cpp
    anim.cpp
    audio.cpp
    b64pipe.cpp
    b64straw.cpp
    bar.cpp
    base.cpp
    base64.cpp
    bbdata.cpp
    bdata.cpp
    bench.cpp
    bfiofile.cpp
    bigcheck.cpp
    blowfish.cpp
    blowpipe.cpp
    blwstraw.cpp
    buff.cpp
    building.cpp
    bullet.cpp
    cargo.cpp
    carry.cpp
    ccdde.cpp
    ccfile.cpp
    ccini.cpp
    ccptr.cpp
    cdata.cpp
    cdfile.cpp
    cell.cpp
    checkbox.cpp
    cheklist.cpp
    colrlist.cpp
    combat.cpp
    combuf.cpp
    cominit.cpp
    connect.cpp
    conquer.cpp
    const.cpp
    control.cpp
    coord.cpp
    crate.cpp
    crc.cpp
    crcpipe.cpp
    crcstraw.cpp
    credits.cpp
    crew.cpp
    dde.cpp
    debug.cpp
    dial8.cpp
    dialog.cpp
    dibfile.cpp
    dibutil.cpp
    display.cpp
    door.cpp
    drive.cpp
    drop.cpp
    dynavec.cpp
    edit.cpp
    egos.cpp
    ending.cpp
    event.cpp
    expand.cpp
    face.cpp
    facing.cpp
    factory.cpp
    field.cpp
    findpath.cpp
    fixed.cpp
    flasher.cpp
    fly.cpp
    foot.cpp
    fuse.cpp
    gadget.cpp
    gamedlg.cpp
    gauge.cpp
    getcpu.cpp
    globals.cpp
    goptions.cpp
    gscreen.cpp
    hdata.cpp
    heap.cpp
    help.cpp
    house.cpp
    hsv.cpp
    hwstubs_c.cpp
    iconlist.cpp
    idata.cpp
    infantry.cpp
    ini.cpp
    init.cpp
    int.cpp
    internet.cpp
    interpal.cpp
    intro.cpp
    iomap.cpp
    ioobj.cpp
    ipx.cpp
    ipx95.cpp
    ipxaddr.cpp
    ipxconn.cpp
    ipxgconn.cpp
    ipxmgr.cpp
    jshell.cpp
    key.cpp
    layer.cpp
    lcw.cpp
    lcwpipe.cpp
    lcwstraw.cpp
    link.cpp
    list.cpp
    loaddlg.cpp
    logic.cpp
    lzo1x_c.cpp
    lzo1x_d.cpp
    lzopipe.cpp
    lzostraw.cpp
    lzw.cpp
    lzwpipe.cpp
    lzwstraw.cpp
    map.cpp
    mapeddlg.cpp
    mapedit.cpp
    mapedplc.cpp
    mapedtm.cpp
    mapsel.cpp
    mci.cpp
    mcimovie.cpp
    menus.cpp
    mission.cpp
    mixfile.cpp
    monoc.cpp
    mouse.cpp
    mp.cpp
    mpgset.cpp
    mplayer.cpp
    mpu.cpp
    msgbox.cpp
    msglist.cpp
    netdlg.cpp
    nullconn.cpp
    nulldlg.cpp
    nullmgr.cpp
    object.cpp
    odata.cpp
    options.cpp
    overlay.cpp
    packet.cpp
    palette.cpp
    passedit.cpp
    pipe.cpp
    pk.cpp
    pkpipe.cpp
    pkstraw.cpp
    port_layout_check.cpp
    power.cpp
    profile.cpp
    queue.cpp
    radar.cpp
    radio.cpp
    ramfile.cpp
    random.cpp
    rawfile.cpp
    rawolapi.cpp
    readline.cpp
    rect.cpp
    reinf.cpp
    rgb.cpp
    rndstraw.cpp
    rotbmp.cpp
    rules.cpp
    saveload.cpp
    scenario.cpp
    score.cpp
    scroll.cpp
    sdata.cpp
    seditdlg.cpp
    sendfile.cpp
    session.cpp
    sha.cpp
    shapebtn.cpp
    shapipe.cpp
    shastraw.cpp
    sidebar.cpp
    slider.cpp
    smudge.cpp
    sounddlg.cpp
    special.cpp
    sprite.cpp
    startup.cpp
    statbtn.cpp
    stats.cpp
    straw.cpp
    super.cpp
    tab.cpp
    taction.cpp
    target.cpp
    tcpip.cpp
    tdata.cpp
    team.cpp
    teamtype.cpp
    techno.cpp
    template.cpp
    terrain.cpp
    tevent.cpp
    textbtn.cpp
    theme.cpp
    toggle.cpp
    tooltip.cpp
    tracker.cpp
    trigger.cpp
    trigtype.cpp
    txtlabel.cpp
    udata.cpp
    udpaddr.cpp
    unit.cpp
    utracker.cpp
    vdata.cpp
    vector.cpp
    version.cpp
    vessel.cpp
    visudlg.cpp
    vortex.cpp
    w95trace.cpp
    warhead.cpp
    weapon.cpp
    winasm_c.cpp
    winstub.cpp
    wol_cgam.cpp
    wol_chat.cpp
    wol_dnld.cpp
    wol_gsup.cpp
    wol_logn.cpp
    wol_main.cpp
    wol_opt.cpp
    wolapiob.cpp
    woledit.cpp
    wolstrng.cpp
    writepcx.cpp
    wspipx.cpp
    wsproto.cpp
    wspudp.cpp
    xpipe.cpp
    xstraw.cpp
)
# Game headers are found only by #include "..."; the library's identically
# named headers (mouse.h, defines.h, ...) by #include <...>, as with Watcom.
target_compile_options(game PRIVATE -iquote ${CMAKE_CURRENT_SOURCE_DIR})
if(NOT PORT_EMULATED_WIN32)
  target_compile_definitions(game PRIVATE PORT_GAME_TU WOLAPI_INTEGRATION WINSOCK_IPX ${GAME_LANGUAGE}=1)
  # Link the GCC and C++ runtimes in, so game.exe needs no MinGW DLLs.
  target_link_options(game PRIVATE -static-libgcc -static-libstdc++ -static)
  target_link_libraries(game PRIVATE wwlib vqa port_compat
    ddraw dsound dxguid winmm wsock32 ws2_32 ole32 oleaut32 uuid gdi32 user32)
else()
  # SDL2 build: no Westwood Online (WOLAPI_INTEGRATION), DDE, MCI/MPEG movies,
  # modem or network play. Those sources are left out below.
  target_compile_definitions(game PRIVATE PORT_GAME_TU ${GAME_LANGUAGE}=1)
  target_link_libraries(game PRIVATE wwlib vqa port_compat win32emu port_platform)
  set_target_properties(game PROPERTIES WIN32_EXECUTABLE OFF)
  get_target_property(GAME_SOURCES game SOURCES)
  list(REMOVE_ITEM GAME_SOURCES
    dde.cpp ccdde.cpp                                   # DDE
    tcpip.cpp internet.cpp wsproto.cpp _wsproto.cpp     # TCP/IP and IPX play
    wspudp.cpp wspipx.cpp ipx95.cpp
    mci.cpp mcimovie.cpp mpgset.cpp                     # MCI/MPEG movies
    dibutil.cpp dibfile.cpp tooltip.cpp cominit.cpp     # Westwood Online helpers, COM
    port_layout_check.cpp                               # checks the Win32 layouts
    udpaddr.cpp                                         # UDP address entry (network play)
  )
  list(APPEND GAME_SOURCES sdl_main.cpp sdl_stubs.cpp)
  set_property(TARGET game PROPERTY SOURCES ${GAME_SOURCES})
  if(PORT_PLATFORM STREQUAL "WEB")
    # game.js + game.wasm, started by web/loader.js once the data is in place.
    # Asyncify lets the game's loops (which never return) yield to the browser.
    set_target_properties(game PROPERTIES SUFFIX ".js")
    target_link_options(game PRIVATE
      -sASYNCIFY -sASYNCIFY_STACK_SIZE=1048576
      -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sTOTAL_STACK=5242880
      -sFORCE_FILESYSTEM=1 -lidbfs.js
      -sINVOKE_RUN=0 -sEXIT_RUNTIME=1
      --profiling-funcs                  # keep function names for readable crash stack traces
      "-sEXPORTED_RUNTIME_METHODS=['FS','callMain']"
      "-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']")
    # The loader page goes next to game.js; config.js is the player's own.
    # (configure_file re-copies whenever one of them changes.)
    foreach(page index.html loader.js config.example.js)
      configure_file(${CMAKE_SOURCE_DIR}/web/${page} ${CMAKE_CURRENT_BINARY_DIR}/${page} COPYONLY)
    endforeach()
  endif()
endif()

# The original TASM (.asm) sources stay alongside for reference but are not
# built: the routines this build needs have C++ versions in *_c.cpp files.
# See PORTING.md for the full list.
