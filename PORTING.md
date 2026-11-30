# Porting notes

What was changed to build EA's GPL source release with a modern toolchain,
why, and what is left. The first commit in the history is the release
exactly as imported; every change since is a separate commit.

## Build model

* **Target:** 32-bit Windows (i686), built by MinGW-w64 GCC 13 through CMake.
  The original was a 32-bit Watcom build and the code stores pointers in
  `long` and `int` throughout, so 32-bit is kept for now.
* **What is built:** the targets the original `code/makefile` built with
  `WIN32` defined: `win32lib` (the support library), `winvq` (the VQA movie
  player, minus its DOS-only VESA/VGA files) and the game. `wwflat32/`, `vq/`
  and `ipx/` are the DOS versions; `launcher/` and `tools/` are separate
  programs. None of these are built.
* **Compiler settings** (top-level `CMakeLists.txt`) mirror the Watcom flags:
  signed `char` (`/j`), and `-fno-strict-aliasing -fwrapv` because the code
  depends on type punning and wrapping arithmetic. `-fpermissive` and `-w` are
  on for now; turning warnings back on is phase 2.
* **`compat/include/watcom_compat.h`** is force-included into every file. It
  removes the segment keywords (`far`, `near`, `_loadds`, ...), defines the
  constants and `min`/`max` macros Watcom headers supplied, and switches on
  structure packing (below).

## Structure packing

The game and the VQA player were built with Watcom's `/zp1`, and EA's
Remastered build also used `/Zp1`. File headers are read straight into
structures: a `.AUD` header is 12 bytes, but `AUDHeaderType` would be 16 with
normal alignment. The same goes for save games and network packets.

So all project code is compiled under `#pragma pack(1)`. Windows API structures
must keep their normal layout, so every system header the project uses is
parsed first, in `compat/include/port_syshdrs.h`. **A system header with
structures that is added later must be added to that file**; otherwise its
structures will be packed and will no longer match Windows.
`code/port_layout_check.cpp` fails the build if either side goes wrong.

## Source changes

Every changed spot is marked "modified version" where a note helps.

| Change | Why |
|---|---|
| Lowercased all file names and `#include` paths, `\` to `/`, stripped DOS EOF (0x1A) bytes | Case-sensitive file systems; GCC rejects the stray bytes |
| Renamed `code/dde.h`, `control.h`, `search.h` and `win32lib/include/profile.h` | They hid Windows SDK headers of the same name |
| Game headers via `-iquote`, library headers via `-I` | The game and library both have `mouse.h`, `defines.h`, `palette.h`... Watcom's search rules kept them apart; this does the same |
| `PORT_GAME_TU` controls `WIN32` | MinGW predefines `WIN32`; the library uses "`WIN32` undefined" to mean "include `windows.h` now" |
| Hoisted `for (int i ...)` declarations used after the loop | Watcom's pre-standard for-scope rule. `compat/fix_for_scope.py` did most of it |
| `this->` in templates, `typename`, `template<>` | Standard two-phase lookup and specialization syntax |
| Named temporaries passed by non-const reference | Watcom (and MSVC) allowed binding them |
| `bool` vs `int` in signatures, `ScenarioInit` made `int` | Watcom's `bool` was an `int`; the code decrements `ScenarioInit` |
| Commented out declarations such as `inline ThreatType operator \|(ThreatType, ThreatType);` | Watcom's way of asking for a template instantiation. In standard C++ they hide the template and are never defined |
| Defined the `MIN`/`MAX`/`ABS` overloads in `wwstd.h` | Same idiom, but these overloads also let mixed-type calls compile |
| Explicit instantiations in `heap.cpp`, `ccptr.cpp`, `mixfile.cpp`; vector bodies moved to `vectmpl.h` | Watcom instantiated templates whose bodies lived in a `.cpp` for the types named in `function.h` |
| Library `TickCount` renamed to `WWLib_TickCount` | The game defines its own of another type; Watcom's name mangling kept them apart |
| `rawfile/` left out of `win32lib` | The original library makefile didn't build it; the game has its own copy |
| `profile/wprofile.cpp` left out; `rotbmp.cpp` hides the library's file classes | The game and the library each define `FileClass`, `RawFileClass`, `MonoClass` and `WWKeyboardClass`. With GCC's name mangling, mixing them would silently pick one class's inline functions for both. No library object that gets linked now uses the library's versions |
| `WOLAPI_INTEGRATION` defined | As in the original makefile (Westwood Online; the service is long gone) |

### Files missing from the release

| File | Source |
|---|---|
| `code/phone.h` | Tiberian Dawn's `PHONE.H` from EA's GPL [Remastered Collection](https://github.com/electronicarts/CnC_Remastered_Collection), which declares the same class |
| `code/palette.h`, `code/palette.cpp` | `PALETTEC.H/.CPP` from the Remastered Collection (the same `/CounterStrike/palette.*` files), with its 2019 `Get_Data()` change reverted |
| `code/pcx.h` | Reconstructed from its users |
| `code/passedit.h`, `code/passedit.cpp` | Reconstructed: the online login's password box |

## Proprietary libraries

| Library | Replacement |
|---|---|
| DirectX 5 SDK | MinGW-w64's `ddraw.h`, `dsound.h` and import libraries |
| Greenleaf Communications Library (modem play) | Declarations in `compat/include/modem.h`; every call fails. Serial ports go through `win32lib/wincomm`, which is intact |
| HMI Sound Operating System | Only its ADPCM codec was used by the Win32 build; reimplemented (below) |
| MPEG movie DLL (`mpgdll.lib`) | Do-nothing stubs in `code/hwstubs_c.cpp`: MPEG movies are skipped, VQA movies play as normal |

## Assembly routines

Every TASM routine and Watcom `#pragma aux` inline function the Win32 build
calls now has a C++ version. It lives next to the original as `<name>_c.cpp`
(except `code/lzo1x_c.cpp`, which is an original file), keeps the original's
behaviour and quirks, and says which `.asm` it replaces. The `.asm` files stay
for reference.

| Area | Routines | File |
|---|---|---|
| Drawing | pixels, lines, fill, remap, buffer-to-buffer/page, linear blit, scaled blit, icon stamps, icon cache (disabled, see below) | `win32lib/drawbuff/drawbuff_c.cpp` |
| Text | `Buffer_Print`, font palette | `win32lib/drawbuff/txtprnt_c.cpp` |
| Shapes | `Buffer_Frame_To_Page` with transparency, ghost, fading, predator and partial effects | `code/2keyfbuf_c.cpp` |
| Mouse | cursor save/restore, draw, shape-to-cursor | `win32lib/keyboard/wwmouse_c.cpp` |
| Compression | LCW ("format 80") decoder and a new encoder, XOR delta ("format 40") | `win32lib/iff/lcw_c.cpp`, `win32lib/wsa/xordelta_c.cpp` |
| Audio | Westwood ADPCM, IMA ADPCM ("sosCODEC", both struct variants) | `win32lib/audio/audio_c.cpp` |
| Movies | VQA 4x2 block decoder; 2x interpolation | `winvq/vqm32/vqm32_c.cpp`, `code/winasm_c.cpp` |
| Misc | palette, fading tables, clip/confine rect, random, byte swaps, CPU detection, RDTSC, bit arrays, fixed point, movement steps | `win32lib/misc/misc_c.cpp`, `win32lib/palette/pal_c.cpp`, `code/winasm_c.cpp` |
| Stubs | VGA ports and mode X, vertical blank waits, mono debug screen, profiler | `code/hwstubs_c.cpp`, `winvq/vqm32/vqm32_c.cpp`, `win32lib/profile/aprofile_c.cpp` |

Deliberate differences:

* **LCW encoder:** new code. Its output is valid LCW but not byte-identical to
  Westwood's; every decoder reads it.
* **Icon video-memory cache:** `Is_Icon_Cached` always says "not cached", so map
  tiles take the software path, which gives the same picture.
* **`Asm_Interpolate_Line_Interpolate`:** the original read one line past the
  end of its source on the last line; this version repeats the last line.
* **Shape header fast path:** the original precomputed per-line flags; the C++
  version applies the effects per pixel instead, with the same result.

## What has not been tested

The build environment had no working Windows or Wine, so **the game has not
been run yet.** What is verified:

* everything compiles and links;
* the layout checks above;
* `tests/test_ports.cpp`: 70 checks over the codecs, blitters and clipping,
  under AddressSanitizer and UBSan.

Expect runtime issues in the first Windows runs. The likely ones:

* Code that depends on Watcom's bitfield layout. MinGW uses MSVC's bitfield
  rules, as EA's Remastered build did.
* Old save games and network play against the 1996 executable. Class layouts
  differ, so neither is expected to work. Saves and multiplayer between copies
  of this build should.
* DirectDraw and DirectSound behaviour on current Windows (the Remastered and
  community ports have dealt with this before).

## SDL2 port (in progress)

Goal: run in the browser (WebAssembly via Emscripten), with Linux and macOS
builds along the way. WebAssembly is 32-bit, which suits this code; the native
test target is 32-bit Linux (`cmake/linux-i686.cmake`), because 64-bit Linux
has 8-byte `long`s, which would break the file formats.

The operating-system interface lives in `platform/include/platform.h`, with
an SDL2 implementation in `platform/sdl2/`:

* **Video:** an 8-bit framebuffer owned by the platform, a 6-bit VGA palette,
  and `Platform_Present()`, which converts and scales (aspect kept, nearest
  neighbour).
* **Input:** `Platform_Pump()` reports keys as Windows virtual-key codes, which
  the game's keyboard code already uses, plus mouse moves and buttons in game
  screen coordinates. It is meant to replace the Windows message pumps
  (`code/key.cpp`, `code/keyboard.cpp`, `code/winstub.cpp`), and presents the
  framebuffer about 60 times a second.
* **Time:** read on demand (`Platform_Ticks_60Hz()` is the game's tick rate).
  There is no timer thread, since browsers have none to give.
* **Audio:** an SDL audio callback.
* **Files:** case-insensitive lookup with `\` accepted, for paths like
  `"MAIN.MIX"` on case-sensitive file systems.

`tests/platform_selftest.cpp` checks all of this headless (SDL's dummy video
and audio drivers), drawing through the ported library routines and reading
the presented pixels back.

### Emulated Windows API (`compat/win32/`)

SDL2 builds (`-DCMAKE_TOOLCHAIN_FILE=cmake/linux-i686.cmake`, which selects
`PORT_PLATFORM=SDL2`) compile the original Win95 code paths against an
emulation of the parts of the Windows API they use, rather than rewriting each
subsystem. The original sources need few changes that way.

* **DirectDraw** (`ddraw_emu.cpp`): the primary surface is the platform
  framebuffer and other surfaces are plain memory. Offscreen surfaces report
  system memory, which steers the game onto its software drawing paths; the
  primary does not, because start-up treats that as fatal. `Blt` handles
  colour fill and copies; palettes go to the platform.
* **DirectSound** (`dsound_emu.cpp`): a software mixer. Each buffer keeps
  its own format and is resampled into one 22050 Hz stereo output, with
  DirectSound's volume and pan. Play cursors advance as the mixer consumes
  data, which the library's streaming code (refilling looping buffers ahead
  of the cursor) depends on.
* **Timers** (`timeSetEvent`) fire from `Platform_Pump()`. The game's tick
  counter (`WinTimerClass`) reads the clock directly instead, because some
  loops wait on it without pumping.
* **Everything else** (`windows.h`, `win32emu.cpp`): types, message boxes,
  critical sections, an always-empty registry, cursor and key state, drive
  queries (only C:, a fixed disk), `_findfirst`, and DOS C-library extras
  (`itoa`, `strupr`, `_splitpath`, ...).

Rules that keep this working:

* SDL2 builds define `WIN32` (the original's switch for its Win95 code) but
  never `_WIN32`, which system headers read as "this is Windows". Library
  headers that defined `_WIN32` are guarded with `PORT_SDL2`.
* SDL's own headers also read `WIN32` as Windows, so code built with the game's
  settings includes SDL through `compat/win32/include/port_sdl.h`.
* Left out of the SDL2 build: the serial-modem code (`win32lib/wincomm`) and
  the library's keyboard class (the game uses its own).

`tests/wwlib_sdl_test.cpp` runs the library's real start-up on the
emulation: `Set_Video_Mode`, a `GraphicBufferClass` on the primary surface,
drawing and blits, palettes, timers, the tick counter in a busy-wait loop, and
DirectSound playback (22 checks; run in CI).

### The game on SDL2

The game builds and links as a 32-bit Linux program (`build-sdl/code/game`)
and runs the original start-up (`WinMain` in `startup.cpp`, called from
`code/sdl_main.cpp`) on the emulation:

* **Windows and messages** (`compat/win32/src/win32emu_ui.cpp`): one window.
  Platform input becomes the Windows messages the game's window procedure
  handles (`WM_KEYDOWN`, `WM_LBUTTONDOWN`, `WM_ACTIVATEAPP`, ...) with the same
  parameter encodings, and `PeekMessage`/`GetMessage`/`DispatchMessage` work as
  on Windows, so the game's input code is unchanged. Showing the window
  activates it, as on Windows. Keys are translated with a US layout.
* **Files** (`win32emu_file.cpp`): `CreateFile` and friends over POSIX, finding
  existing files case-insensitively.
* **Left out**: Westwood Online (`WOLAPI_INTEGRATION` is not defined), DDE,
  TCP/IP and IPX play, modem play, and MPEG movies. The original's own
  `INTERNET_OFF` switch removes internet play from the menus; `MPEGMOVIE` is
  off, so movies use VQA. `code/sdl_stubs.cpp` stands in for the left-out code,
  reporting each feature as unavailable. Code that used Westwood Online
  without checking for it now does.
* **Fixes found by running it**: `MixFileClass::Offset` upper-cased the
  caller's file name in place, usually a string literal (read-only on modern
  systems). Without data files the game now says which files it needs instead
  of crashing, and without `REDALERT.INI` it shows the "run SETUP" message in a
  box instead of waiting for a key at a console that does not exist.

CI runs the whole start-up headless with no data and checks that it stops
with the "data files were not found" message. Running with real data has not
been possible here yet.

### Browser build (`PORT_PLATFORM=WEB`)

`emcmake cmake` selects it. It is the SDL2 build's emulated Windows layer on
a second platform back end, `platform/web/platform_web.cpp`, written directly
on Emscripten's HTML5 API (canvas `ImageData` for video, DOM key and mouse
events, a Web Audio `ScriptProcessorNode` that pulls from the DirectSound
mixer, resampled to the context's rate). No SDL is needed, so Ubuntu's
frozen-cache Emscripten package works.

- **Asyncify.** The game's loops never return to the browser, so
  `Platform_Pump()` yields with `emscripten_sleep(0)` about 60 times a
  second; event callbacks only queue events.
- **Same layout as the 32-bit builds:** wasm32 has 4-byte `long` and
  pointers, so the packed structures and pointer-in-`long` code are unchanged.
- **Clang.** Emscripten's compiler is stricter than GCC with `-fpermissive`.
  The fixes are small and shared by all builds: `this->` in templates,
  forward declarations before use, no `static` on out-of-class member
  definitions, no extra qualification, no implicit `int`, `const` casts on
  `strchr`, and explicit constructors in the trigger action/event tables.
- **Entry point.** Ubuntu pairs Emscripten 3.1.6 with clang 18, which renames
  `main(argc, argv)` to a symbol that version does not look for, so the web
  build defines `main(void)` (`code/sdl_main.cpp`).
- **Files.** `web/loader.js` mounts IDBFS at `/game`, downloads the `.MIX`
  files there once from `dataUrl`, writes back saves and settings, then
  `chdir`s there and calls `main`. `tests/web/smoke.js` tests it headless.

### Steps still to do

1. Run with real game data (Linux and browser) and fix what breaks.
2. Movies, sound and input checked by hand; touch input for tablets.

## Roadmap

1. **Run it on Windows** with real game data and fix what breaks.
2. **Clean up:** warnings on, `-fpermissive` off, an MSVC build, `long` and
   pointer casts made 64-bit-safe.
3. **SDL2 platform layer:** replace DirectDraw, DirectSound, Win32 input and
   Winsock behind small interfaces so the game builds on Linux and macOS.
