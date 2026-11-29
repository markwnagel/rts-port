/*
 * misc_c.cpp - C++ versions of misc/reverse.asm, misc/cliprect.asm,
 * misc/random.asm, misc/fading.asm, mem/mem_copy.asm and mem/vmpagein.asm.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <string.h>

extern "C" {

/* reverse.asm */
long __cdecl Reverse_Long(long number)
{
	unsigned long n = (unsigned long)number;
	return (long)((n >> 24) | ((n >> 8) & 0xFF00) | ((n << 8) & 0xFF0000) | (n << 24));
}

short __cdecl Reverse_Short(short number)
{
	unsigned short n = (unsigned short)number;
	return (short)((n >> 8) | (n << 8));
}

long __cdecl Swap_Long(long number)
{
	unsigned long n = (unsigned long)number;
	return (long)((n >> 16) | (n << 16));
}

/*
 * cliprect.asm: Clip_Rect clips (*x,*y,*w,*h) to width x height. Returns -1
 * if nothing is left, 0 if no clipping was needed, 1 if it was clipped.
 */
static int outcode(int x, int y, int width, int height)
{
	int code = 0;
	if (x < 0) code |= 8;
	if (x > width) code |= 4;
	if (y < 0) code |= 2;
	if (y > height) code |= 1;
	return code;
}

int __cdecl Clip_Rect(int *x, int *y, int *w, int *h, int width, int height)
{
	int c0 = outcode(*x, *y, width, height);
	int c1 = outcode(*x + *w, *y + *h, width, height);
	if (c0 & c1) return -1;
	if (!(c0 | c1)) return 0;
	if (c0 & 8) { *w += *x; *x = 0; }
	if (c0 & 2) { *h += *y; *y = 0; }
	if (c1 & 4) { *w = width - *x; if (*w <= 0) return -1; }
	if (c1 & 1) { *h = height - *y; if (*h <= 0) return -1; }
	return 1;
}

/* Moves the rectangle (not resizing it) so it lies inside width x height. */
int __cdecl Confine_Rect(int *x, int *y, int w, int h, int width, int height)
{
	int moved = 0;
	if (!(*x > 0 && *x + w <= width)) {
		moved = 1;
		if (*x > 0) *x -= *x + w - width; else *x = 0;
	}
	if (!(*y > 0 && *y + h <= height)) {
		moved = 1;
		if (*y > 0) *y -= *y + h - height; else *y = 0;
	}
	return moved;
}

/* random.asm: a 24-bit shift-register generator. */
long RandNumb = 0x12349876;

unsigned char __cdecl Random(void)
{
	unsigned char *r = (unsigned char *)&RandNumb;
	unsigned char al = r[0];
	al >>= 2;
	/* rcl byte 2, then byte 1, through the carry (initially clear after shr). */
	unsigned carry = (r[0] >> 1) & 1;	// carry out of the second shr
	unsigned c2 = r[2] >> 7; r[2] = (unsigned char)((r[2] << 1) | carry);
	unsigned c1 = r[1] >> 7; r[1] = (unsigned char)((r[1] << 1) | c2);
	carry = !c1;										// cmc
	unsigned diff = (unsigned)al - r[0] - carry;		// sbb al,[esi]
	carry = (diff >> 8) & 1;
	al = (unsigned char)diff;
	carry = al & 1;										// shr al,1
	r[0] = (unsigned char)((r[0] >> 1) | (carry << 7));	// rcr byte 0
	return (unsigned char)(r[0] ^ r[1]);
}

int __cdecl Get_Random_Mask(int maxval)
{
	if (!maxval) return 1;
	int bits = 0;
	for (unsigned v = (unsigned)maxval; v; v >>= 1) bits++;
	return (int)((1u << bits) - 1);
}

/* fading.asm: for each colour, the closest palette match to that colour
 * moved 'frac'/256 of the way toward 'color'. Entry 0 stays 0. */
void *__cdecl Build_Fading_Table(void const *palette, void const *dest, long int color, long int frac)
{
	if (!palette || !dest) return (void *)dest;
	if ((unsigned long)frac >= 0x100) frac = 0xFF;
	unsigned char const *pal = (unsigned char const *)palette;
	unsigned char *out = (unsigned char *)dest;
	unsigned char const *target = pal + color * 3;
	int dl = (int)(frac >> 1);

	out[0] = 0;
	for (int i = 1; i < 256; i++) {
		unsigned char ideal[3];
		for (int ch = 0; ch < 3; ch++) {
			unsigned char p = pal[i * 3 + ch];
			short v = (short)((signed char)(p - target[ch]) * dl * 2);
			signed char ah = (signed char)(v >> 8);
			ideal[ch] = (unsigned char)(p - ah);
		}
		unsigned char match = (unsigned char)color;
		unsigned long best = 0xFFFFFFFFul;
		for (int j = 1; j < 256; j++) {
			if (j == i) continue;
			unsigned long d = 0;
			for (int ch = 0; ch < 3; ch++) {
				signed char diff = (signed char)(pal[j * 3 + ch] - ideal[ch]);
				d += (unsigned short)(diff * diff);
			}
			if (d == 0) { match = (unsigned char)j; break; }
			if (d <= best) { best = d; match = (unsigned char)j; }
		}
		out[i] = match;
	}
	return (void *)dest;
}

/* mem_copy.asm: an overlap-safe copy that ignores null pointers. */
void __cdecl Mem_Copy(void const *source, void *dest, unsigned long bytes_to_copy)
{
	if (source == dest || !source || !dest) return;
	memmove(dest, source, bytes_to_copy);
}

/* vmpagein.asm: touch each page so it is resident before time-critical use. */
void __cdecl Force_VM_Page_In(void *buffer, int length)
{
	volatile unsigned char const *p = (volatile unsigned char const *)buffer;
	for (int i = 0; i < length; i += 4096) (void)p[i];
}

}	// extern "C"
