/*
 * port_syshdrs.h - system headers parsed with their normal layout before the
 * project's 1-byte structure packing takes effect (see watcom_compat.h).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Every system header the project includes that defines structures belongs
 * here. Anything included later (and not already seen) would be laid out
 * with 1-byte packing and no longer match the system's binary interface.
 * Headers that declare no structures the project uses (math.h, conio.h)
 * are left out: they declare names, such as y1() and inp(), that the
 * original code reuses.
 */
#ifndef PORT_SYSHDRS_H
#define PORT_SYSHDRS_H

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <malloc.h>
#include <memory.h>
#include <search.h>
#include <share.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/timeb.h>
#include <sys/types.h>
#include <direct.h>
#include <io.h>
#include <mem.h>
#include <process.h>
#include <dos.h>		/* compat/include/dos.h, which pulls in MinGW's */

#ifndef PORT_SDL2
#include <windows.h>
#include <winerror.h>
#include <mmsystem.h>
#include <digitalv.h>
#include <objbase.h>
#include <ole2.h>
#include <olectl.h>
#include <commctrl.h>
#include <vdmdbg.h>
#include <winsock.h>
#include <wsipx.h>
#include <nspapi.h>
#include <svcguid.h>
#include <ddraw.h>
#include <dsound.h>
#include <mmstream.h>
#include <amstream.h>
#include <ddstream.h>

#else
/* SDL2 build: the emulated Windows headers in compat/win32/include. */
#include <windows.h>
#include <mmsystem.h>
#include <winsock.h>
#include <ddraw.h>
#include <dsound.h>
/* The library defines its own random(), unrelated to POSIX random(). */
#define random Port_WW_random
/* glibc always defines these byte-order constants; the game reads
 * BIG_ENDIAN as "this machine is big-endian". */
#undef BIG_ENDIAN
#undef LITTLE_ENDIAN
#undef PDP_ENDIAN
#undef BYTE_ORDER
#endif

#ifdef __cplusplus
#include <cstddef>
#include <new>
#endif

#endif
