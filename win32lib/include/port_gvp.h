/*
 * port_gvp.h - plain-data view of GraphicViewPortClass for the C++ ports of
 * the library's assembly routines.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * The TASM code reached into a viewport through the GraphicViewPort STRUC in
 * gbuffer.inc. This struct mirrors that layout (and the data members of
 * GraphicViewPortClass, which has no virtual functions). Like the original,
 * it assumes 32-bit pointers: Offset holds the address of the top-left pixel.
 */
#ifndef PORT_GVP_H
#define PORT_GVP_H

struct PortViewPort {
	long  Offset;      // address of the viewport's top-left pixel
	int   Width;
	int   Height;
	int   XAdd;        // extra bytes from the end of one row to the next
	int   XPos;
	int   YPos;
	long  Pitch;       // extra DirectDraw surface pitch
	void *GraphicBuff;

	unsigned char *Pixels(void) const { return (unsigned char *)Offset; }
	int Stride(void) const { return Width + XAdd + (int)Pitch; }
	unsigned char *Row(int y) const { return Pixels() + y * Stride(); }
};

static inline PortViewPort *Port_VP(void *p) { return (PortViewPort *)p; }
static inline PortViewPort const *Port_VP(void const *p) { return (PortViewPort const *)p; }

/*
 * Clip the rectangle [x0,x1) x [y0,y1) against a w x h viewport, the way the
 * blit routines (tobuff/topage/remap .asm) did. Returns false if nothing is
 * left; on success *skip_x/*skip_y say how many leading columns/rows were cut.
 */
static inline bool Port_Clip_Rect(int w, int h, int &x0, int &y0, int &x1, int &y1, int *skip_x = 0, int *skip_y = 0)
{
	int sx = 0, sy = 0;
	if (x1 <= 0 || y1 <= 0 || x0 > w || y0 > h) return false;
	if (x0 < 0) { sx = -x0; x0 = 0; }
	if (y0 < 0) { sy = -y0; y0 = 0; }
	if (x1 > w) x1 = w;
	if (y1 > h) y1 = h;
	if (skip_x) *skip_x = sx;
	if (skip_y) *skip_y = sy;
	return x1 > x0 && y1 > y0;
}

#endif
