/* i86.h - shim for Watcom's real-mode register/interrupt header.
 * The structures exist so declarations compile; the Win32 build must not
 * reach any code that issues a software interrupt. */
#pragma once
#include <stdint.h>
struct DWORDREGS { uint32_t eax, ebx, ecx, edx, esi, edi, cflag; };
struct WORDREGS  { uint16_t ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; uint32_t cflag; };
struct BYTEREGS  { uint8_t al, ah, _1, _2, bl, bh, _3, _4, cl, ch, _5, _6, dl, dh, _7, _8; };
union REGS { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
union REGPACK { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
struct SREGS { uint16_t es, cs, ss, ds, fs, gs; };
#define FP_OFF(p) ((unsigned)(uintptr_t)(p))
#define FP_SEG(p) (0)
#define MK_FP(s,o) ((void*)(uintptr_t)(o))
