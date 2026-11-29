/*
 * wwmouse_c.cpp - C++ version of keyboard/wwmouse.asm (software mouse cursor).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <string.h>
#include "port_gvp.h"

extern "C" {
	unsigned long __cdecl LCW_Uncompress(void *source, void *dest, unsigned long length);
	int __cdecl Get_Shape_Width(void const *shape);
	int __cdecl Get_Shape_Original_Height(void const *shape);
	int __cdecl Get_Shape_Uncomp_Size(void const *shape);
	extern char *_ShapeBuffer;
}

/* Mirrors the data members of WWMouseClass (mouse.h), which has no virtual
 * functions, in the same order: the asm used the same layout (mouse.inc). */
struct PortMouse {
	char *MouseCursor;
	int   MouseXHot, MouseYHot;
	int   CursorWidth, CursorHeight;
	char *MouseBuffer;
	int   MouseBuffX, MouseBuffY;
	int   MaxWidth, MaxHeight;
	int   MouseCXLeft, MouseCYUpper, MouseCXRight, MouseCYLower;
	char  MCFlags, MCCount;
	void *Screen;
	char *PrevCursor;
	int   MouseUpdate;
	int   State;
	char *EraseBuffer;
	int   EraseBuffX, EraseBuffY;
};

enum { MAKESHAPE_COMPACT = 0x0001, MAKESHAPE_NOCOMP = 0x0002, SHAPE_HEADER = 10 };

/*
 * Clip the cursor rectangle at (x,y) to the viewport. On success gives the
 * screen rectangle and where in the cursor-sized buffer it starts.
 */
static bool clip_cursor(PortMouse const *m, PortViewPort const *vp, int x, int y,
	int &x0, int &y0, int &x1, int &y1, int &buff_offset)
{
	x0 = x; y0 = y;
	x1 = x + m->CursorWidth; y1 = y + m->CursorHeight;
	int bx = 0, by = 0;
	if (!Port_Clip_Rect(vp->Width, vp->Height, x0, y0, x1, y1, &bx, &by)) return false;
	buff_offset = by * m->CursorWidth + bx;
	return true;
}

extern "C" {

/* Save (store = 1) or restore (store = 0) the screen under the cursor. */
void __cdecl Mouse_Shadow_Buffer(void *thisptr, void *srcdst, void *buffer, int x, int y, int hotx, int hoty, int store)
{
	PortMouse const *m = (PortMouse const *)thisptr;
	PortViewPort const *vp = Port_VP(srcdst);
	int x0, y0, x1, y1, off;
	if (!clip_cursor(m, vp, x - hotx, y - hoty, x0, y0, x1, y1, off)) return;

	unsigned char *buf = (unsigned char *)buffer + off;
	unsigned char *scr = vp->Row(y0) + x0;
	int w = x1 - x0;
	for (int r = y0; r < y1; r++, buf += m->CursorWidth, scr += vp->Stride()) {
		if (store == 1) memcpy(buf, scr, w); else memcpy(scr, buf, w);
	}
}

/* Draw the cursor with its hot spot at (mousex, mousey); colour 0 is clear. */
void __cdecl Draw_Mouse(void *thisptr, void *dest, int mousex, int mousey)
{
	PortMouse const *m = (PortMouse const *)thisptr;
	PortViewPort const *vp = Port_VP(dest);
	int x0, y0, x1, y1, off;
	if (!clip_cursor(m, vp, mousex - m->MouseXHot, mousey - m->MouseYHot, x0, y0, x1, y1, off)) return;

	unsigned char const *cur = (unsigned char const *)m->MouseCursor + off;
	unsigned char *scr = vp->Row(y0) + x0;
	int w = x1 - x0;
	for (int r = y0; r < y1; r++, cur += m->CursorWidth, scr += vp->Stride()) {
		for (int c = 0; c < w; c++) if (cur[c]) scr[c] = cur[c];
	}
}

/*
 * Unpack a shape into the cursor buffer. Shapes may be LCW compressed
 * (decompressed through _ShapeBuffer first) and/or "compact" (16 colours via
 * a table after the header). Pixel data is RLE: 0 followed by a count is a
 * run of transparent pixels. Returns the previous cursor shape.
 */
void *__cdecl ASM_Set_Mouse_Cursor(void *thisptr, int hotspotx, int hotspoty, void *cursor)
{
	PortMouse *m = (PortMouse *)thisptr;
	int datasize = Get_Shape_Uncomp_Size(cursor);
	int swidth = Get_Shape_Width(cursor);
	int sheight = 0;
	bool fits = swidth <= m->MaxWidth;
	if (fits) {
		sheight = Get_Shape_Original_Height(cursor);
		fits = sheight <= m->MaxHeight;
	}

	if (fits) {
		unsigned char const *src = (unsigned char const *)cursor;
		unsigned short stype = (unsigned short)(src[0] | (src[1] << 8));

		if (!(stype & MAKESHAPE_NOCOMP)) {
			unsigned char *buf = (unsigned char *)_ShapeBuffer;
			stype |= MAKESHAPE_NOCOMP;
			buf[0] = (unsigned char)stype;
			buf[1] = (unsigned char)(stype >> 8);
			int head = (stype & MAKESHAPE_COMPACT) ? 8 + 16 : 8;
			memcpy(buf + 2, src + 2, head);
			LCW_Uncompress((void *)(src + 2 + head), buf + 2 + head, datasize);
			src = buf;
		}

		unsigned char const *table = 0;
		src += SHAPE_HEADER;
		if (stype & MAKESHAPE_COMPACT) {
			table = src;
			src += 16;
		}

		unsigned char *dst = (unsigned char *)m->MouseCursor;
		long remaining = (long)swidth * sheight;
		while (remaining > 0) {
			unsigned char c = *src++;
			if (c) {
				*dst++ = table ? table[c] : c;
				remaining--;
			} else {
				unsigned count = *src++;
				memset(dst, 0, count);
				dst += count;
				remaining -= count;
			}
		}

		m->MouseXHot = hotspotx;
		m->MouseYHot = hotspoty;
		m->CursorHeight = sheight;
		m->CursorWidth = swidth;
	}

	void *previous = m->PrevCursor;
	m->PrevCursor = (char *)cursor;
	return previous;
}

}	// extern "C"
