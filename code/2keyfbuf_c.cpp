/*
 * 2keyfbuf_c.cpp - C++ version of 2keyfbuf.asm: Buffer_Frame_To_Page, the
 * blitter that draws every shape (units, buildings, effects) to a viewport.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * The original had a hand-unrolled routine for each of the 16 combinations
 * of four effects, plus a per-line "shape header" fast path. This version
 * applies the effects per pixel, in the original order, with the original's
 * quirks preserved:
 *
 *   SHAPE_TRANS     colour 0 is not drawn
 *   SHAPE_PREDATOR  "cloaking shimmer": every time a partial counter passes
 *                   256 the pixel is replaced by a nearby screen pixel taken
 *                   from a small offset table. With no other effect set,
 *                   pixels that do not shimmer are left undrawn; with any
 *                   other effect they are drawn normally.
 *   SHAPE_GHOST     IsTranslucent[c] != 0xFF blends c into the screen via
 *                   the 256-entry Translucent table that follows it
 *   SHAPE_FADING    c = FadingTable[c], repeated FadingNum (1..63) times
 *
 * Variable arguments after 'flags', in this order and only when the flag is
 * set: GHOST (IsTranslucent table), FADING (table, count), PREDATOR (offset),
 * PARTIAL (partial shimmer rate, 0..255; default 256 = every pixel).
 *
 * The per-line header optimisation is not reproduced; it never changed the
 * picture. When UseBigShapeBuffer is set, 'src' is a ShapeHeaderType that
 * locates the pixels, as before.
 */
#include <stdarg.h>
#include <string.h>
#include "port_gvp.h"

enum {
	SHAPE_CENTER   = 0x0020,
	SHAPE_TRANS    = 0x0040,
	SHAPE_FADING   = 0x0100,
	SHAPE_PREDATOR = 0x0200,
	SHAPE_GHOST    = 0x1000,
	SHAPE_PARTIAL  = 0x4000,
	PRED_MASK      = 0x000E
};

struct PortShapeHeader {	// 2keyfram.cpp ShapeHeaderType
	unsigned draw_flags;
	char    *shape_data;
	int      shape_buffer;	// 1 if the shape is in the theater buffer
};

extern "C" {
	extern char *BigShapeBufferStart;
	extern char *TheaterShapeBufferStart;
	extern int   UseBigShapeBuffer;		// BOOL in 2keyfram.cpp
	extern bool  UseOldShapeDraw;		// conquer.cpp
}

/* Offsets to the shimmer source pixel: to the right, or (for negative predator
 * offsets) one row down and to the left. */
static const short PredTable[8]    = { 1, 3, 2, 5, 2, 3, 4, 1 };
static const short PredNegTable[8] = { -1, -3, -2, -5, -2, -4, -3, -1 };

extern "C" long __cdecl Buffer_Frame_To_Page(int x, int y, int w, int h, void *Buffer, void *view, int flags, ...)
{
	if (!Buffer) return 0;

	unsigned char const *src = (unsigned char const *)Buffer;
	if (UseBigShapeBuffer && !UseOldShapeDraw) {
		PortShapeHeader const *header = (PortShapeHeader const *)Buffer;
		char *base = header->shape_buffer ? TheaterShapeBufferStart : BigShapeBufferStart;
		src = (unsigned char const *)(header->shape_data + (long)base);
	}

	unsigned char const *is_translucent = 0, *translucent = 0, *fading_table = 0;
	int fading_num = 0;
	bool negative_pred = false;
	unsigned pred_index = 0;	// byte offset into the table, 0..14, even
	unsigned partial_pred = 0x100, partial_count = 0;

	va_list args;
	va_start(args, flags);
	if (flags & SHAPE_GHOST) {
		is_translucent = va_arg(args, unsigned char const *);
		translucent = is_translucent + 0x100;
	}
	if (flags & SHAPE_FADING) {
		fading_table = va_arg(args, unsigned char const *);
		fading_num = va_arg(args, int) & 0x3F;
		if (!fading_num) flags &= ~SHAPE_FADING;
	}
	if (flags & SHAPE_PREDATOR) {
		int offset = va_arg(args, int) * 2;
		if (offset < 0) {
			negative_pred = true;
			offset = -offset;
		}
		pred_index = (unsigned)offset & PRED_MASK;
	}
	if (flags & SHAPE_PARTIAL) {
		partial_pred = (unsigned)va_arg(args, int) & 0xFF;
	}
	va_end(args);

	if (flags & SHAPE_CENTER) {
		x -= w >> 1;
		y -= h >> 1;
	}

	PortViewPort const *vp = Port_VP(view);
	int x0 = x, y0 = y, x1 = x + w, y1 = y + h, skip_x, skip_y;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1, &skip_x, &skip_y)) return 0;

	int stride = vp->Stride();
	int cols = x1 - x0, rows = y1 - y0;
	unsigned char *dst = vp->Row(y0) + x0;
	src += skip_y * w + skip_x;

	int effects = flags & (SHAPE_TRANS | SHAPE_FADING | SHAPE_PREDATOR | SHAPE_GHOST);

	if (!effects) {
		for (int r = 0; r < rows; r++, src += w, dst += stride) memcpy(dst, src, cols);
		return 0;
	}

	bool trans = (flags & SHAPE_TRANS) != 0;
	bool predator = (flags & SHAPE_PREDATOR) != 0;
	bool ghost = (flags & SHAPE_GHOST) != 0;
	bool fading = (flags & SHAPE_FADING) != 0;
	bool predator_only = effects == SHAPE_PREDATOR;

	short pred_offsets[8];
	for (int i = 0; i < 8; i++) {
		pred_offsets[i] = negative_pred ? (short)(PredNegTable[i] + stride) : PredTable[i];
	}

	for (int r = 0; r < rows; r++, src += w, dst += stride) {
		unsigned char const *s = src;
		unsigned char *d = dst;
		for (int c = 0; c < cols; c++, s++, d++) {
			unsigned char pixel = *s;
			if (trans && !pixel) continue;

			if (predator) {
				unsigned count = partial_count + partial_pred;
				if (count & 0xFF00) {
					partial_count = count & 0xFF;
					pixel = d[pred_offsets[pred_index >> 1]];
					pred_index = (pred_index + 2) & PRED_MASK;
				} else {
					partial_count = count;
					if (predator_only) continue;
				}
			}

			if (ghost) {
				unsigned char t = is_translucent[pixel];
				if (t != 0xFF) pixel = translucent[(t << 8) | *d];
			}

			if (fading) {
				for (int n = 0; n < fading_num; n++) pixel = fading_table[pixel];
			}

			*d = pixel;
		}
	}
	return 0;
}
