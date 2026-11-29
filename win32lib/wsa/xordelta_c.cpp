/*
 * xordelta_c.cpp - C++ version of wsa/xordelta.asm ("format 40" deltas).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Commands (cmd = first byte):
 *   0x00 n v          n bytes (8 bit) of value v
 *   0x01..0x7F        that many literal bytes follow
 *   0x81..0xFF        skip (cmd & 0x7F) bytes
 *   0x80 w            w (16 bit): 0 ends; < 0x8000 skips w bytes;
 *                     0x8000|n is n literal bytes; 0xC000|n is a run of n
 * Bytes are XORed into the target, or (in copy mode) stored.
 */
#include <stddef.h>

namespace {

/* Walks a linear target, or a width-wide rectangle whose rows are 'stride' apart. */
struct Cursor {
	unsigned char *row;
	int col, width, stride;
	unsigned char *p(void) { return row + col; }
	void advance(void) { if (++col == width) { col = 0; row += stride; } }
	void skip(unsigned n)
	{
		unsigned c = (unsigned)col + n;
		while (c >= (unsigned)width) { c -= width; row += stride; }
		col = (int)c;
	}
};

template<bool XOR>
void apply(Cursor &cur, unsigned char const *src)
{
	for (;;) {
		unsigned cmd = *src++;
		unsigned count;
		bool run = false;

		if (cmd == 0) {
			count = *src++;
			run = true;
		} else if (cmd < 0x80) {
			count = cmd;
		} else if (cmd != 0x80) {
			cur.skip(cmd - 0x80);
			continue;
		} else {
			unsigned word = src[0] | (src[1] << 8);
			src += 2;
			if (word == 0) return;
			if (!(word & 0x8000)) {
				cur.skip(word);
				continue;
			}
			word -= 0x8000;
			if (word & 0x4000) {
				count = word - 0x4000;
				run = true;
			} else {
				count = word;
			}
		}

		if (run) {
			unsigned char v = *src++;
			while (count--) {
				if (XOR) *cur.p() ^= v; else *cur.p() = v;
				cur.advance();
			}
		} else {
			while (count--) {
				if (XOR) *cur.p() ^= *src; else *cur.p() = *src;
				src++;
				cur.advance();
			}
		}
	}
}

}

extern "C" unsigned int __cdecl Apply_XOR_Delta(char *source_ptr, char *delta_ptr)
{
	/* A linear target: a "row" so wide it never wraps. */
	Cursor cur = { (unsigned char *)source_ptr, 0, 0x7FFFFFFF, 0 };
	apply<true>(cur, (unsigned char const *)delta_ptr);
	return 0;
}

/* copy: 0 = XOR the delta in (DO_XOR), otherwise store it. nextrow is the row stride. */
extern "C" void __cdecl Apply_XOR_Delta_To_Page_Or_Viewport(void *target, void *delta, int width, int nextrow, int copy)
{
	Cursor cur = { (unsigned char *)target, 0, width, nextrow };
	if (copy == 0) {
		apply<true>(cur, (unsigned char const *)delta);
	} else {
		apply<false>(cur, (unsigned char const *)delta);
	}
}
