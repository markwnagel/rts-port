# 32-bit Linux build (the SDL2 port). The code assumes 32-bit pointers and
# longs, which 64-bit Linux does not have. Needs gcc-multilib/g++-multilib and
# 32-bit SDL2 (e.g. Debian/Ubuntu: dpkg --add-architecture i386, then
# apt install libsdl2-dev:i386).
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_C_FLAGS_INIT "-m32")
set(CMAKE_CXX_FLAGS_INIT "-m32")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-m32")
set(CMAKE_LIBRARY_ARCHITECTURE i386-linux-gnu)
set(CMAKE_FIND_ROOT_PATH /usr/lib/i386-linux-gnu)
set(ENV{PKG_CONFIG_LIBDIR} "/usr/lib/i386-linux-gnu/pkgconfig:/usr/share/pkgconfig")
