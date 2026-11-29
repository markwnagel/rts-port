/* conio.h - console I/O; there is no console input here (PORT_SDL2). */
#pragma once
static inline int kbhit(void) { return 0; }
static inline int getch(void) { return 0; }
static inline int inp(unsigned short) { return 0; }
static inline int outp(unsigned short, int v) { return v; }
