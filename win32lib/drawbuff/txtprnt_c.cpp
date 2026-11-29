/*
 * txtprnt_c.cpp - C++ version of drawbuff/txtprnt.asm (and of the game's
 * identical code/2txtprnt.asm), plus font/setfpal.asm.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Fonts are 4 bits per pixel. ColorXlat maps a pixel's nibble to a palette
 * index: entries 0..15 serve low nibbles and entries 0x00,0x10..0xF0 serve
 * high nibbles (the asm masked the byte to 0xF00F and used each half as an
 * index). Index 0 is the background; a translated value of 0 is transparent.
 */
#include "port_gvp.h"

extern "C" {

extern int FontXSpacing;
extern int FontYSpacing;
extern void const *FontPtr;

unsigned char ColorXlat[256] = {
	0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,
	0x01,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x02,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x03,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x04,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x05,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x06,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x07,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x08,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x09,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0A,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0B,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0C,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0D,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0E,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0x0F,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
};

void *__cdecl Get_Font_Palette_Ptr(void)
{
	return ColorXlat;
}

/* setfpal.asm: load colours start..end (0..15) of the font palette. */
void __cdecl Set_Font_Palette_Range(void const *palette, int start, int endval)
{
	unsigned char const *p = (unsigned char const *)palette;
	start &= 0x0F;
	endval &= 0x0F;
	for (int i = start; i <= endval; i++) {
		unsigned char c = *p++;
		ColorXlat[i] = c;
		ColorXlat[i << 4] = c;
	}
}

/* Offsets within the font header and its info block (txtprnt.asm). */
enum {
	FONTINFOBLOCK = 4, FONTOFFSETBLOCK = 6, FONTWIDTHBLOCK = 8, FONTHEIGHTBLOCK = 12,
	FONTINFOMAXHEIGHT = 4
};

static inline unsigned short font_word(unsigned char const *font, int offset)
{
	return (unsigned short)(font[offset] | (font[offset + 1] << 8));
}

/*
 * Prints a string with the current font. Returns the address just past the
 * last character drawn (0 if the text ran off the bottom), as the asm did.
 * '\n' returns to x = 0, '\r' to the starting x; a character that would cross
 * the right edge wraps like '\r'.
 */
long __cdecl Buffer_Print(void *thisptr, const char *str, int x, int y, int fcolor, int bcolor)
{
	if (!str) return 0;
	PortViewPort const *vp = Port_VP(thisptr);
	unsigned char const *font = (unsigned char const *)FontPtr;
	if (!font) return 0;

	int bufferwidth = vp->Stride();
	unsigned char *curline = vp->Pixels() + y * bufferwidth;
	unsigned char *startdraw = curline + x;
	int original_x = x;

	unsigned char const *offsetblock = font + font_word(font, FONTOFFSETBLOCK);
	unsigned char const *infoblock   = font + font_word(font, FONTINFOBLOCK);
	unsigned char const *widthblock  = font + font_word(font, FONTWIDTHBLOCK);
	unsigned char const *heightblock = font + font_word(font, FONTHEIGHTBLOCK);
	int maxheight = infoblock[FONTINFOMAXHEIGHT];

	int ybottom = y + maxheight;
	if (ybottom > vp->Height) return 0;

	ColorXlat[1] = (unsigned char)fcolor;
	ColorXlat[16] = (unsigned char)fcolor;
	ColorXlat[0] = (unsigned char)bcolor;

	for (;;) {
		unsigned char ch = (unsigned char)*str;
		if (!ch) break;
		str++;

		bool newline = (ch == 10 || ch == 13);
		int width = 0;
		if (!newline) {
			width = widthblock[ch];
			if (x + width + FontXSpacing > vp->Width) {
				str--;			// wrap: print this character on the next line
				ch = 0;
				newline = true;
			}
		}

		if (newline) {
			int advance = maxheight + FontYSpacing;
			if (ybottom + advance > vp->Height) return 0;
			curline += advance * bufferwidth;
			ybottom += advance;
			x = (ch == 10) ? 0 : original_x;
			startdraw = curline + x;
			continue;
		}

		unsigned char *dst = startdraw;
		startdraw += width + FontXSpacing;
		x += width + FontXSpacing;
		int nextdraw = bufferwidth - width;

		unsigned char const *data = font + font_word(offsetblock, ch * 2);
		int topblank = heightblock[ch * 2];
		int charheight = heightblock[ch * 2 + 1];
		int bottomblank = maxheight - (charheight + topblank);
		unsigned char background = ColorXlat[0];

		/* Blank rows above the glyph: filled with the background, if any. */
		if (topblank) {
			if (background) {
				for (int r = 0; r < topblank; r++, dst += bufferwidth) {
					for (int c = 0; c < width; c++) dst[c] = background;
				}
			} else {
				dst += topblank * bufferwidth;
			}
		}

		if (!charheight) continue;

		/* Glyph rows: two pixels per byte, low nibble first, rows byte aligned. */
		for (int r = 0; r < charheight; r++) {
			int remaining = width;
			while (remaining > 0) {
				unsigned char b = *data++;
				unsigned char lo = ColorXlat[b & 0x0F];
				if (lo) *dst = lo;
				dst++;
				if (--remaining == 0) break;
				unsigned char hi = ColorXlat[b & 0xF0];
				if (hi) *dst = hi;
				dst++;
				--remaining;
			}
			dst += nextdraw;
		}

		/* Blank rows below the glyph. */
		if (bottomblank > 0 && background) {
			for (int r = 0; r < bottomblank; r++, dst += bufferwidth) {
				for (int c = 0; c < width; c++) dst[c] = background;
			}
		}
	}
	return (long)startdraw;
}

}	// extern "C"
