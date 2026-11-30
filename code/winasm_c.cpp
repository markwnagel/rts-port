/*
 * winasm_c.cpp - C++ versions of the game's small assembly helpers:
 * winasm.asm (movie interpolation, Stop_Execution), cpuid.asm, coorda.asm,
 * and the Watcom "#pragma aux" inline functions in jshell.h, coord.cpp and
 * mpu.h (bit arrays, fixed-point conversion, trig steps, RDTSC).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <string.h>
#if defined(__i386__) || defined(__x86_64__)
#include <cpuid.h>
#include <x86intrin.h>
#define PORT_X86 1
#else
#include "platform.h"
#endif

/* -------------------------------------------------------------------------
 * winasm.asm: 2x scaling of 320-wide movie frames for 640x400 playback.
 * PaletteInterpolationTable[b][a] is the palette colour closest to the
 * average of colours a and b (see interpal.cpp).
 */
extern unsigned char PaletteInterpolationTable[256][256];

static inline unsigned char mix(unsigned char a, unsigned char b)
{
	return PaletteInterpolationTable[b][a];
}

/* One source line to 2*width bytes: each pixel, then its blend with the next.
 * The last pixel is followed by a 0, as in the original. */
static void interpolate_line(unsigned char const *src, unsigned char *dst, int width)
{
	for (int i = 0; i < width - 1; i++) {
		*dst++ = src[i];
		*dst++ = mix(src[i], src[i + 1]);
	}
	*dst++ = src[width - 1];
	*dst = 0;
}

extern "C" {

void __cdecl Asm_Interpolate(unsigned char *src_ptr, unsigned char *dest_ptr, int lines, int src_width, int dest_width)
{
	for (int y = 0; y < lines; y++, src_ptr += src_width, dest_ptr += dest_width) {
		interpolate_line(src_ptr, dest_ptr, src_width);
	}
}

/* Doubles each line: dest_width is the stride of a pair of output lines. */
void __cdecl Asm_Interpolate_Line_Double(unsigned char *src_ptr, unsigned char *dest_ptr, int lines, int src_width, int dest_width)
{
	int stride = dest_width / 2;
	for (int y = 0; y < lines; y++, src_ptr += src_width, dest_ptr += dest_width) {
		interpolate_line(src_ptr, dest_ptr, src_width);
		memcpy(dest_ptr + stride, dest_ptr, src_width * 2);
	}
}

/*
 * Blends between lines as well: each output line pair is a source line and
 * its blend with the next one. The original's final step re-read one line
 * past the end of the source; this version outputs the last source line.
 */
void __cdecl Asm_Interpolate_Line_Interpolate(unsigned char *src_ptr, unsigned char *dest_ptr, int lines, int src_width, int dest_width)
{
	static unsigned char a[640 * 4], b[640 * 4], between[640 * 4];
	if (lines <= 0 || src_width <= 0 || src_width * 2 > (int)sizeof(a)) return;
	int stride = dest_width / 2;
	int out_width = src_width * 2;
	unsigned char *last = a, *next = b;

	interpolate_line(src_ptr, last, src_width);
	src_ptr += src_width;
	for (int y = 1; y < lines; y++, src_ptr += src_width) {
		interpolate_line(src_ptr, next, src_width);
		for (int i = 0; i < out_width; i++) between[i] = mix(last[i], next[i]);
		memcpy(dest_ptr, last, out_width);
		dest_ptr += stride;
		memcpy(dest_ptr, between, out_width);
		dest_ptr += stride;
		unsigned char *t = last; last = next; next = t;
	}
	memcpy(dest_ptr, last, out_width);
}

/* winasm.asm: a debugger breakpoint hook; there is nothing to stop here. */
void __cdecl Stop_Execution(void)
{
}

/* -------------------------------------------------------------------------
 * cpuid.asm
 */
char CPUType = 0;
char VendorID[20] = "Not available";

bool __cdecl Detect_MMX_Availability(void)
{
#ifndef PORT_X86
	CPUType = 5;				// a Pentium-class CPU, for the game's purposes
	return false;
#else
	unsigned eax, ebx, ecx, edx;
	CPUType = 4;
	if (!__get_cpuid(0, &eax, &ebx, &ecx, &edx)) return false;
	memcpy(VendorID + 0, &ebx, 4);
	memcpy(VendorID + 4, &edx, 4);
	memcpy(VendorID + 8, &ecx, 4);
	memcpy(VendorID + 12, " ", 2);
	if (eax < 1) return false;
	__get_cpuid(1, &eax, &ebx, &ecx, &edx);
	CPUType = (char)((eax >> 8) & 0x0F);
	if (CPUType < 5) return false;
	return (edx & 0x00800000) != 0;
#endif
}

}	// extern "C"

/* -------------------------------------------------------------------------
 * jshell.h "#pragma aux" functions (C++ linkage, as declared there).
 */
void Set_Bit(void *array, int bit, int value)
{
	unsigned long *a = (unsigned long *)array;
	unsigned long mask = 1ul << (bit & 31);
	if (value) a[bit >> 5] |= mask; else a[bit >> 5] &= ~mask;
}

int Get_Bit(void const *array, int bit)
{
	unsigned long const *a = (unsigned long const *)array;
	return (int)((a[bit >> 5] >> (bit & 31)) & 1);
}

/* Like the original, these scan without a limit: the caller guarantees a hit. */
int First_True_Bit(void const *array)
{
	unsigned long const *a = (unsigned long const *)array;
	for (int i = 0;; i++) {
		if (a[i]) return i * 32 + __builtin_ctzl(a[i]);
	}
}

int First_False_Bit(void const *array)
{
	unsigned long const *a = (unsigned long const *)array;
	for (int i = 0;; i++) {
		if (~a[i]) return i * 32 + __builtin_ctzl(~a[i]);
	}
}

/* base * fixed / 256, rounded, saturating at 0xFFFF. */
unsigned Fixed_To_Cardinal(unsigned base, unsigned fixed)
{
	unsigned v = base * fixed + 0x80;
	if (v & 0xFF000000u) v = 0x00FFFFFFu;
	return v >> 8;
}

/* cardinal * 256 / base. The inline version returned 'cardinal' for base 0. */
unsigned Cardinal_To_Fixed(unsigned base, unsigned cardinal)
{
	if (!base) return cardinal;
	return (cardinal << 8) / base;
}

/* -------------------------------------------------------------------------
 * coord.cpp "#pragma aux": one step of a movement vector. The 16x16 product
 * is doubled and its middle 16 bits taken (i.e. value * distance / 128);
 * callers keep only the low 16 bits of the result.
 */
int calcx(signed short value, short distance)
{
	long product = (long)value * (long)distance * 2;
	return (short)(product >> 8);
}

int calcy(signed short value, short distance)
{
	return -calcx(value, distance);
}

/* -------------------------------------------------------------------------
 * mpu.h "#pragma aux": the Pentium time-stamp counter.
 */
unsigned long Get_CPU_Clock(unsigned long &high)
{
#ifdef PORT_X86
	unsigned long long t = __rdtsc();
#else
	unsigned long long t = (unsigned long long)Platform_Ticks_Ms() * 1000000ull;	// "1 GHz"
#endif
	high = (unsigned long)(t >> 32);
	return (unsigned long)t;
}
