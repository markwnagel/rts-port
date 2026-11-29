/*
 * drawbuff_c.cpp - C++ versions of the drawbuff TASM routines.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * Each function follows the .asm file named in its comment. Behaviour,
 * including clipping, matches the original; only the instruction-level
 * speed tricks (dword-aligned stores and so on) are left to the compiler.
 */
#include <string.h>
#include "port_gvp.h"

extern "C" {

/* putpix.asm */
void __cdecl Buffer_Put_Pixel(void *thisptr, int x, int y, unsigned char color)
{
	PortViewPort const *vp = Port_VP(thisptr);
	if ((unsigned)x >= (unsigned)vp->Width || (unsigned)y >= (unsigned)vp->Height) return;
	vp->Row(y)[x] = color;
}

/* getpix.asm */
int __cdecl Buffer_Get_Pixel(void *thisptr, int x, int y)
{
	PortViewPort const *vp = Port_VP(thisptr);
	if ((unsigned)x >= (unsigned)vp->Width || (unsigned)y >= (unsigned)vp->Height) return 0;
	return vp->Row(y)[x];
}

/* clear.asm */
void __cdecl Buffer_Clear(void *thisptr, unsigned char color)
{
	PortViewPort const *vp = Port_VP(thisptr);
	for (int y = 0; y < vp->Height; y++) {
		memset(vp->Row(y), color, vp->Width);
	}
}

/* fillrect.asm: corners are inclusive and taken as 16-bit values. */
void __cdecl Buffer_Fill_Rect(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color)
{
	PortViewPort const *vp = Port_VP(thisptr);
	int x0 = (short)sx, y0 = (short)sy, x1 = (short)dx, y1 = (short)dy;
	if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
	if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
	x1++; y1++;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1)) return;
	for (int y = y0; y < y1; y++) {
		memset(vp->Row(y) + x0, color, x1 - x0);
	}
}

/* remap.asm */
void __cdecl Buffer_Remap(void *thisptr, int sx, int sy, int width, int height, void *remap)
{
	if (!remap) return;
	PortViewPort const *vp = Port_VP(thisptr);
	unsigned char const *table = (unsigned char const *)remap;
	int x0 = sx, y0 = sy, x1 = sx + width, y1 = sy + height;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1)) return;
	for (int y = y0; y < y1; y++) {
		unsigned char *p = vp->Row(y) + x0;
		for (int x = x0; x < x1; x++, p++) *p = table[*p];
	}
}

/* drawline.asm: Cohen-Sutherland clip, then a Bresenham walk. */
static int outcode(int x, int y, int maxx, int maxy)
{
	int code = 0;
	if (y < 0) code |= 1;
	if (y > maxy) code |= 2;
	if (x < 0) code |= 4;
	if (x > maxx) code |= 8;
	return code;
}

void __cdecl Buffer_Draw_Line(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color)
{
	PortViewPort const *vp = Port_VP(thisptr);
	int maxx = vp->Width - 1, maxy = vp->Height - 1;
	int x0 = sx, y0 = sy, x1 = dx, y1 = dy;

	for (;;) {
		int c0 = outcode(x0, y0, maxx, maxy);
		int c1 = outcode(x1, y1, maxx, maxy);
		if (!(c0 | c1)) break;
		if (c0 & c1) return;
		int c = c0 ? c0 : c1;
		int x, y;
		if (c & 1)      { y = 0;    x = x0 + (int)((long long)(x1 - x0) * (0 - y0) / (y1 - y0)); }
		else if (c & 2) { y = maxy; x = x0 + (int)((long long)(x1 - x0) * (maxy - y0) / (y1 - y0)); }
		else if (c & 4) { x = 0;    y = y0 + (int)((long long)(y1 - y0) * (0 - x0) / (x1 - x0)); }
		else            { x = maxx; y = y0 + (int)((long long)(y1 - y0) * (maxx - x0) / (x1 - x0)); }
		if (c == c0) { x0 = x; y0 = y; } else { x1 = x; y1 = y; }
	}

	int stride = vp->Stride();
	int ddx = x1 > x0 ? x1 - x0 : x0 - x1;
	int ddy = y1 > y0 ? y1 - y0 : y0 - y1;
	int stepx = x1 >= x0 ? 1 : -1;
	int stepy = y1 >= y0 ? stride : -stride;
	unsigned char *p = vp->Row(y0) + x0;

	if (ddx >= ddy) {
		int accum = ddx >> 1;
		for (int i = 0; i <= ddx; i++) {
			*p = color;
			p += stepx;
			accum -= ddy;
			if (accum < 0) { accum += ddx; p += stepy; }
		}
	} else {
		int accum = ddy >> 1;
		for (int i = 0; i <= ddy; i++) {
			*p = color;
			p += stepy;
			accum -= ddx;
			if (accum < 0) { accum += ddy; p += stepx; }
		}
	}
}

/* tobuff.asm: copy a viewport rectangle into a linear buffer w bytes wide. */
long __cdecl Buffer_To_Buffer(void *thisptr, int x, int y, int w, int h, void *buff, long size)
{
	PortViewPort const *vp = Port_VP(thisptr);
	int x0 = x, y0 = y, x1 = x + w, y1 = y + h, skip_x, skip_y;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1, &skip_x, &skip_y)) return 0;
	if ((long)w * (y1 - y0) > size) return 0;
	unsigned char *dst = (unsigned char *)buff + skip_y * w + skip_x;
	for (int row = y0; row < y1; row++, dst += w) {
		memcpy(dst, vp->Row(row) + x0, x1 - x0);
	}
	return 0;
}

/* topage.asm: copy a linear buffer w bytes wide into a viewport. */
long __cdecl Buffer_To_Page(int x, int y, int w, int h, void *Buffer, void *view)
{
	PortViewPort const *vp = Port_VP(view);
	int x0 = x, y0 = y, x1 = x + w, y1 = y + h, skip_x, skip_y;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1, &skip_x, &skip_y)) return 0;
	unsigned char const *src = (unsigned char const *)Buffer + skip_y * w + skip_x;
	for (int row = y0; row < y1; row++, src += w) {
		memcpy(vp->Row(row) + x0, src, x1 - x0);
	}
	return 0;
}

}	// extern "C"

extern "C" {

/*
 * bitblit.asm. The source rectangle is clipped to the source viewport and the
 * destination to the destination viewport, in that order. As in the original,
 * clipping the source on the left or top does not move the destination.
 * Overlapping copies within one buffer go backwards when the source is first.
 */
int __cdecl Linear_Blit_To_Linear(void *thisptr, void *dest, int x_pixel, int y_pixel, int dx_pixel,
	int dy_pixel, int pixel_width, int pixel_height, int trans)
{
	PortViewPort const *src = Port_VP(thisptr);
	PortViewPort const *dst = Port_VP(dest);

	int sx0 = x_pixel, sy0 = y_pixel, sx1 = x_pixel + pixel_width, sy1 = y_pixel + pixel_height;
	if (!Port_Clip_Rect(src->Width, src->Height, sx0, sy0, sx1, sy1)) return 0;

	int dx0 = dx_pixel, dy0 = dy_pixel;
	int dx1 = dx0 - sx0 + sx1, dy1 = dy0 - sy0 + sy1;
	if (dx1 <= 0 || dy1 <= 0 || dx0 > dst->Width || dy0 > dst->Height) return 0;
	if (dx0 < 0) { sx0 -= dx0; dx0 = 0; }
	if (dy0 < 0) { sy0 -= dy0; dy0 = 0; }
	if (dx1 > dst->Width) dx1 = dst->Width;
	if (dy1 > dst->Height) dy1 = dst->Height;

	int w = dx1 - dx0, h = dy1 - dy0;
	if (w <= 0 || h <= 0) return 0;

	unsigned char const *s = src->Row(sy0) + sx0;
	unsigned char *d = dst->Row(dy0) + dx0;
	if (s == d) return 0;
	int ss = src->Stride(), ds = dst->Stride();

	if (s > d) {
		for (int y = 0; y < h; y++, s += ss, d += ds) {
			if (trans & 1) {
				for (int x = 0; x < w; x++) if (s[x]) d[x] = s[x];
			} else {
				memmove(d, s, w);
			}
		}
	} else {
		s += (h - 1) * ss; d += (h - 1) * ds;
		for (int y = 0; y < h; y++, s -= ss, d -= ds) {
			if (trans & 1) {
				for (int x = w - 1; x >= 0; x--) if (s[x]) d[x] = s[x];
			} else {
				memmove(d, s, w);
			}
		}
	}
	return 1;
}

}	// extern "C"

extern "C" {

/*
 * scale.asm. Clips the source, maps the clipped edges to the destination,
 * clips the destination and maps back, then steps through the source in
 * 16.16 fixed point horizontally and with a Bresenham accumulator vertically.
 * trans skips colour 0; remap, when given, translates every pixel.
 */
int __cdecl Linear_Scale_To_Linear(void *thisptr, void *dest, int src_x, int src_y, int dst_x, int dst_y,
	int src_width, int src_height, int dst_width, int dst_height, int trans, char *remap)
{
	if (!dst_width || !dst_height || !src_width || !src_height) return 0;

	PortViewPort const *src = Port_VP(thisptr);
	PortViewPort const *dst = Port_VP(dest);

	int sx0 = src_x, sy0 = src_y, sx1 = src_x + src_width, sy1 = src_y + src_height;
	int dx0 = dst_x, dy0 = dst_y, dx1 = dst_x + dst_width, dy1 = dst_y + dst_height;

	/* Clip against the source viewport (accept 0..Width inclusive, as the asm did). */
	if ((sx0 < 0 && sx1 < 0) || (sx0 > src->Width && sx1 > src->Width) ||
		(sy0 < 0 && sy1 < 0) || (sy0 > src->Height && sy1 > src->Height)) return 0;
	if (sx0 < 0) { sx0 = 0; dx0 = (0 - src_x) * dst_width / src_width + dst_x; }
	if (sy0 < 0) { sy0 = 0; dy0 = (0 - src_y) * dst_height / src_height + dst_y; }
	if (sx1 > src->Width) { sx1 = src->Width; dx1 = (sx1 - src_x) * dst_width / src_width + dst_x; }
	if (sy1 > src->Height) { sy1 = src->Height; dy1 = (sy1 - src_y) * dst_height / src_height + dst_y; }

	/* Clip against the destination viewport. */
	if ((dx0 < 0 && dx1 < 0) || (dx0 > dst->Width && dx1 > dst->Width) ||
		(dy0 < 0 && dy1 < 0) || (dy0 > dst->Height && dy1 > dst->Height)) return 0;
	if (dx0 < 0) { dx0 = 0; sx0 = (0 - dst_x) * src_width / dst_width + src_x; }
	if (dy0 < 0) { dy0 = 0; sy0 = (0 - dst_y) * src_height / dst_height + src_y; }
	if (dx1 > dst->Width) { dx1 = dst->Width; }
	if (dy1 > dst->Height) { dy1 = dst->Height; }

	int rows = dy1 - dy0, cols = dx1 - dx0;
	if (rows <= 0 || cols <= 0) return 0;

	int sstride = src->Stride();
	unsigned char const *s = src->Row(sy0) + sx0;
	unsigned char *d = dst->Row(dy0) + dx0;
	unsigned char const *table = (unsigned char const *)remap;

	int dy_intr = (src_height / dst_height) * sstride;
	int dy_frac = src_height % dst_height;
	int dy_acc = -dst_height;
	unsigned long step = ((unsigned long)src_width << 16) / (unsigned long)dst_width;

	for (int y = 0; y < rows; y++) {
		unsigned long pos = 0;
		for (int x = 0; x < cols; x++) {
			unsigned char c = s[pos >> 16];
			pos += step;
			if (trans && !c) continue;
			d[x] = table ? table[c] : c;
		}
		d += dst->Stride();
		s += dy_intr;
		dy_acc += dy_frac;
		if (dy_acc > 0) {
			s += sstride;
			dy_acc -= dst_height;
		}
	}
	return 1;
}

}	// extern "C"

/*
 * stamp.asm. An iconset (see IControl_Type in tile.h / stamp.inc) holds
 * same-sized 8-bit tiles. Init_Stamps caches the set's layout; the map table
 * translates logical icon numbers to stored ones. Colour 0 is transparent
 * unless the set's per-icon flag says the icon is opaque; with a remap
 * table, the remapped colour 0 is transparent.
 */
struct PortIconset {	// stamp.inc IControl_Type (the variant with map size)
	short Width, Height, Count, Allocated, MapWidth, MapHeight;
	long  Size, Icons, Palettes, Remaps, TransFlag, ColorMap, Map;
};

static void const    *LastIconset;
static unsigned char *StampPtr;
static unsigned char *IsTrans;
static unsigned char *MapPtr;
static int IconWidth, IconHeight, IconSize, IconCount;

extern "C" void __cdecl Init_Stamps(void const *icondata)
{
	if (!icondata || icondata == LastIconset) return;
	LastIconset = icondata;
	PortIconset const *set = (PortIconset const *)icondata;
	unsigned char *base = (unsigned char *)icondata;
	IconCount  = (unsigned short)set->Count;
	IconWidth  = (unsigned short)set->Width;
	IconHeight = (unsigned short)set->Height;
	IconSize   = IconWidth * IconHeight;
	MapPtr     = base + set->Map;		// never null, exactly as in the original
	StampPtr   = base + set->Icons;
	IsTrans    = base + set->TransFlag;
}

extern "C" void __cdecl Buffer_Draw_Stamp_Clip(void const *thisptr, void const *icondata, int icon, int x_pixel, int y_pixel,
	void const *remap, int min_x, int min_y, int max_x, int max_y)
{
	if (!icondata) return;
	Init_Stamps(icondata);

	unsigned index = (unsigned)icon;
	if (MapPtr) index = (index & ~0xFFu) | MapPtr[index];	// the asm replaced only the low byte
	if (index >= (unsigned)IconCount) return;

	PortViewPort const *vp = Port_VP(thisptr);
	unsigned char const *src = StampPtr + index * IconSize;

	/* The clip window is relative to the viewport; work in viewport coordinates. */
	max_x += min_x; x_pixel += min_x;
	max_y += min_y; y_pixel += min_y;
	if (x_pixel >= max_x || y_pixel >= max_y) return;
	if (y_pixel + IconHeight <= min_y || x_pixel + IconWidth <= min_x) return;

	int iwidth = IconWidth, rows = IconHeight;
	if (x_pixel < min_x) {
		src += min_x - x_pixel;
		iwidth -= min_x - x_pixel;
		x_pixel = min_x;
	}
	int skip = IconWidth - iwidth;
	if (x_pixel + iwidth > max_x) {
		int clipped = max_x - x_pixel;
		skip += iwidth - clipped;
		iwidth = clipped;
	}
	if (min_y > y_pixel) {
		rows -= min_y - y_pixel;
		src += (min_y - y_pixel) * IconWidth;
		y_pixel = min_y;
	}
	if (y_pixel + rows > max_y) rows = max_y - y_pixel;

	unsigned char *dst = vp->Row(y_pixel) + x_pixel;
	int modulo = vp->Stride();
	unsigned char const *table = (unsigned char const *)remap;

	for (int y = 0; y < rows; y++, dst += modulo, src += iwidth + skip) {
		if (table) {
			for (int x = 0; x < iwidth; x++) {
				unsigned char c = table[src[x]];
				if (c) dst[x] = c;
			}
		} else if (!IsTrans[index]) {
			memcpy(dst, src, iwidth);
		} else {
			for (int x = 0; x < iwidth; x++) {
				if (src[x]) dst[x] = src[x];
			}
		}
	}
}

/*
 * stmpcach.asm. The original kept up to a few hundred map icons in DirectDraw
 * video memory. That cache is a speed optimisation only: reporting every icon
 * as "not cacheable" makes GraphicViewPortClass::Draw_Stamp use the software
 * path above, which gives the same picture.
 */
extern "C" int Is_Icon_Cached(void const *icon_data, int icon)
{
	(void)icon_data; (void)icon;
	return -1;
}

/* Copies one ICON_WIDTH x ICON_HEIGHT icon into a surface with the given pitch. */
extern "C" void Cache_Copy_Icon(void const *icon_ptr, void *dest, int pitch)
{
	enum { PORT_ICON_WIDTH = 24, PORT_ICON_HEIGHT = 24 };	// iconcach.h ICON_WIDTH/HEIGHT
	unsigned char const *s = (unsigned char const *)icon_ptr;
	unsigned char *d = (unsigned char *)dest;
	for (int y = 0; y < PORT_ICON_HEIGHT; y++, s += PORT_ICON_WIDTH, d += pitch) {
		memcpy(d, s, PORT_ICON_WIDTH);
	}
}
