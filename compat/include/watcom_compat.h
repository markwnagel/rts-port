/*
 * watcom_compat.h - force-included into every translation unit.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * Maps Watcom C/C++ 10.6 and DOS-extender keywords onto modern compilers.
 */
#ifndef WATCOM_COMPAT_H
#define WATCOM_COMPAT_H

/* Watcom predefined only __NT__ for Win32 targets. MinGW also predefines
 * WIN32, which the library headers use to mean "windows.h already included"
 * (see win32lib/include/wwstd.h). The game's makefile passed /DWIN32=1, so
 * the game target defines PORT_GAME_TU to keep it. */
#undef WIN32
#if defined(PORT_GAME_TU) || defined(PORT_SDL2)
/* SDL2 builds compile the Win95 code paths (against the emulated API), and
 * must keep the library headers from defining _WIN32, which system headers
 * take to mean "this is Windows". */
#define WIN32 1
#endif

/* Watcom accepted the bare calling-convention keywords. */
#ifndef cdecl
#define cdecl __cdecl
#endif

/* Segment/pointer-model keywords have no meaning in a flat 32-bit model. */
#define far
#define near
#define huge
#define _far
#define _near
#define _huge
#define __far
#define __near
#define __huge
#define __interrupt
#define _interrupt
#define __loadds
#define _loadds
#define __saveregs
#define _saveregs
#define __export
#define _export


/* FILE flag bits from Watcom's <stdio.h>; the libraries spell their file
 * access rights READ/WRITE as these. */
#define _READ   0x0001
#define _WRITE  0x0002

/* Watcom's <stdlib.h> supplied min()/max() macros to C++ code as well.
 * (MinGW's minwindef.h only does so for C.) libstdc++'s c++config.h
 * #undefs min/max, so pull it in first; its include guard keeps it from
 * running again. Code here must not use std::min/std::max. */
#ifdef __cplusplus
#include <cstddef>
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

/* Watcom 10.6 had no bool; the sources define one unless this is set.
 * Modern C++ has a native bool, so suppress the old enum/typedef. */
#ifdef __cplusplus
#define TRUE_FALSE_DEFINED
#endif

/*
 * Structure packing. The game and the VQA player were built with Watcom's
 * /zp1 (EA's Remastered build used /Zp1 for all of this code too): file
 * headers, save data and network packets are read and written as raw
 * structures. System headers are parsed first, at their normal layout; all
 * project code that follows is packed to 1 byte.
 */
#include "port_syshdrs.h"
#pragma pack(1)

#endif
