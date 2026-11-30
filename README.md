# Modern source port of a 1996 Westwood RTS

A **modified version** of the source code that Electronic Arts released under
the GPL v3 for *Command & Conquer: Red Alert* (imported unmodified from
[markwnagel/CnC_revisited](https://github.com/markwnagel/CnC_revisited), which
mirrors EA's release). This project is not affiliated with or endorsed by
Electronic Arts. "Command & Conquer" and "Red Alert" are EA trademarks, used
here only to identify where the code came from.

The original only builds with Watcom C/C++ 10.6, Borland TASM 4.0, the DirectX 5
SDK and two proprietary libraries. This port builds it with a current, free
toolchain.

## Status

| Phase | Goal | State |
|---|---|---|
| 1 | Build the Win32 game with modern GCC (MinGW-w64) and CMake | **Done.** Every file compiles, all assembly is replaced by C++, and `game.exe` links |
| 1b | Run it: fix what breaks at runtime on Windows | Next. Not yet run; see [PORTING.md](PORTING.md#what-has-not-been-tested) |
| 2 | Clean up: warnings on, MSVC build, 64-bit-safe types | Planned |
| 3 | SDL2 platform layer for Linux (32-bit) | **Starts up.** Runs the original start-up headless and stops cleanly without data; not yet run with real data |
| 4 | Browser build (WebAssembly) with a private loader page | **Starts up** in Chromium the same way; see [web/README.md](web/README.md) |

What was changed, and why, is in [PORTING.md](PORTING.md).

## Building

You need CMake 3.16+, Ninja (or Make) and a 32-bit MinGW-w64 GCC. The code
assumes 32-bit pointers, so the target is i686.

On Debian or Ubuntu:

```bash
sudo apt install cmake ninja-build g++-mingw-w64-i686
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
```

```bash
cmake --build build
```

The result is `build/code/game.exe`. On Windows, MSYS2's
`mingw-w64-i686-toolchain` should work the same way (leave out the toolchain
file), but only the Linux cross-build has been tried.

`-DGAME_LANGUAGE=GERMAN` or `FRENCH` selects the text language, as the original
makefile did.

### Tests

The C++ versions of the original assembly routines have host-native tests
(they build with any C++ compiler, with AddressSanitizer and UBSan on):

```bash
cmake -S tests -B build-tests && cmake --build build-tests && ./build-tests/test_ports
```

## Running

You need the game's data files from a copy you own. EA sells it as part of
*The Ultimate Collection* (EA app, Steam). Put `game.exe` in the folder that
holds the game's `.MIX` files. Nothing has been verified at runtime yet, so
expect problems; issue reports with details are welcome.

### In a browser

The web build loads your own data files from a private location you control
and keeps them in your browser; nothing is bundled or published. How to build
it and host it privately is in [web/README.md](web/README.md).

## Layout

| Path | Contents |
|---|---|
| `code/` | The game |
| `win32lib/` | Westwood's Win32 support library (graphics buffers, shapes, fonts, input, timers, audio) |
| `winvq/` | VQA movie player (Win32) |
| `compat/` | New: shims for Watcom/DOS-isms, stand-ins for the proprietary libraries |
| `platform/` | New: platform layer (SDL2, and a browser back end) |
| `web/` | New: the browser loader page |
| `tests/` | New: tests for the replaced assembly routines, the platform layer and the web page |
| `cmake/` | New: toolchain file |
| `wwflat32/`, `vq/`, `ipx/`, `launch/`, `launcher/`, `tools/` | DOS-era libraries, the launcher and tools from the release; not built |

## License

GPL v3 with EA's additional terms; see [LICENSE.md](LICENSE.md). In short:
no EA trademark rights are granted, modified versions must be marked as
modified, and you may not claim affiliation with EA. EA's original README is
kept as [README.EA.md](README.EA.md).
