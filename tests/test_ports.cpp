/*
 * test_ports.cpp - host-native tests for the C++ replacements of the TASM
 * routines. Build with tests/CMakeLists.txt (any compiler, any platform).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "port_gvp.h"

extern "C" {
unsigned long LCW_Uncompress(void *source, void *dest, unsigned long length);
unsigned long LCW_Compress(void *source, void *dest, unsigned long length);
unsigned int Apply_XOR_Delta(char *source_ptr, char *delta_ptr);
void Apply_XOR_Delta_To_Page_Or_Viewport(void *target, void *delta, int width, int nextrow, int copy);
long Decompress_Frame(void *source, void *dest, long size);
void Buffer_Clear(void *thisptr, unsigned char color);
void Buffer_Fill_Rect(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color);
void Buffer_Put_Pixel(void *thisptr, int x, int y, unsigned char color);
int  Buffer_Get_Pixel(void *thisptr, int x, int y);
void Buffer_Draw_Line(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color);
long Buffer_To_Buffer(void *thisptr, int x, int y, int w, int h, void *buff, long size);
long Buffer_To_Page(int x, int y, int w, int h, void *Buffer, void *view);
int  Linear_Blit_To_Linear(void *thisptr, void *dest, int x_pixel, int y_pixel, int dx_pixel,
	int dy_pixel, int pixel_width, int pixel_height, int trans);
int  Linear_Scale_To_Linear(void *, void *, int, int, int, int, int, int, int, int, int, char *);
long Buffer_Frame_To_Page(int x, int y, int w, int h, void *Buffer, void *view, int flags, ...);
int  Clip_Rect(int *x, int *y, int *w, int *h, int width, int height);
void UnVQ_4x2(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
	unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth);

/* Globals the shape blitter reads (normally defined by the game). */
char *BigShapeBufferStart = 0;
char *TheaterShapeBufferStart = 0;
int UseBigShapeBuffer = 0;
bool UseOldShapeDraw = false;
}

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

/* A viewport over an owned buffer, optionally a window into a larger one. */
struct TestView {
	std::vector<unsigned char> mem;
	PortViewPort vp;
	TestView(int w, int h, int xadd = 0) : mem((w + xadd) * h, 0xEE)
	{
		memset(&vp, 0, sizeof(vp));
		vp.Offset = (long)&mem[0];
		vp.Width = w; vp.Height = h; vp.XAdd = xadd;
	}
	unsigned char &at(int x, int y) { return mem[y * (vp.Width + vp.XAdd) + x]; }
};

static void test_lcw(void)
{
	/* Hand-built stream: literal "AB", relative copy 3 from 2 back, fill 5 x 'z',
	 * absolute copy 4 from offset 0, end. */
	unsigned char stream[] = {
		0x82, 'A', 'B',
		0x00, 0x02,
		0xFE, 0x05, 0x00, 'z',
		0xC1, 0x00, 0x00,
		0x80
	};
	unsigned char out[32];
	memset(out, 0, sizeof(out));
	unsigned long n = LCW_Uncompress(stream, out, sizeof(out));
	CHECK(n == 14);
	CHECK(memcmp(out, "ABABAzzzzzABAB", 14) == 0);

	/* Decoding stops at 'length' even if the stream has more. */
	memset(out, 0, sizeof(out));
	CHECK(LCW_Uncompress(stream, out, 4) == 4);
	CHECK(memcmp(out, "ABAB", 4) == 0 && out[4] == 0);

	/* Round trips over data with runs, repeats and noise, including > 64K. */
	srand(1234);
	size_t sizes[] = { 0, 1, 2, 3, 63, 64, 65, 1000, 70000, 200000 };
	for (size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); si++) {
		size_t len = sizes[si];
		std::vector<unsigned char> src(len + 1), packed(len + len / 63 + 16), back(len + 1);
		for (size_t i = 0; i < len; i++) {
			int kind = (int)((i / 97) % 4);
			src[i] = kind == 0 ? (unsigned char)(rand() & 0xFF)
			       : kind == 1 ? 0x55
			       : kind == 2 ? (unsigned char)(i & 0x0F)
			       : (i >= 300 ? src[i - 300] : 7);
		}
		unsigned long plen = LCW_Compress(len ? &src[0] : 0, &packed[0], len);
		CHECK(plen <= packed.size());
		unsigned long ulen = LCW_Uncompress(&packed[0], &back[0], len);
		CHECK(ulen == len);
		CHECK(len == 0 || memcmp(&src[0], &back[0], len) == 0);
	}
}

static void test_xor_delta(void)
{
	char target[16];
	memset(target, 0x10, sizeof(target));
	/* 2 literal bytes, skip 3, run of 4 x 0x01, long skip 1, long run 2 x 0x02, end */
	unsigned char delta[] = {
		0x02, 0x01, 0x02,
		0x83,
		0x00, 0x04, 0x01,
		0x80, 0x01, 0x00,
		0x80, 0x02, 0xC0, 0x02,
		0x80, 0x00, 0x00
	};
	Apply_XOR_Delta(target, (char *)delta);
	unsigned char expect[16] = { 0x11, 0x12, 0x10, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x10, 0x12, 0x12, 0x10, 0x10, 0x10, 0x10 };
	CHECK(memcmp(target, expect, 16) == 0);

	/* The same delta stored (copy mode) into a 4-wide window of an 8-wide page. */
	unsigned char page[8 * 4];
	memset(page, 0, sizeof(page));
	Apply_XOR_Delta_To_Page_Or_Viewport(page, delta, 4, 8, 1);
	CHECK(page[0] == 0x01 && page[1] == 0x02);			// literals
	CHECK(page[5 - 4 + 8] == 0x01);						// run starts at index 5 = row 1, col 1
	CHECK(page[4] == 0);								// outside the 4-wide window
	CHECK(page[8 + 3] == 0x01 && page[16 + 0] == 0x01);	// run wraps to row 2
}

static void test_westwood_adpcm(void)
{
	/* raw delta +3, raw copy of 2, silence x3, 4-bit pair (+1,-1). */
	unsigned char src[] = { 0x80 | 0x20 | 0x03, 0x80 | 0x01, 0x90, 0xA0, 0xC0 | 0x02, 0x40 | 0x00, 0x79 };
	unsigned char out[16];
	memset(out, 0, sizeof(out));
	long used = Decompress_Frame(src, out, 8);
	CHECK(out[0] == 0x83);
	CHECK(out[1] == 0x90 && out[2] == 0xA0);
	CHECK(out[3] == 0xA0 && out[4] == 0xA0 && out[5] == 0xA0);
	CHECK(out[6] == 0xA1 && out[7] == 0xA0);	// 0x79: low nibble 9 = +1, high nibble 7 = -1
	CHECK(used == 7);
}

static void test_primitives(void)
{
	TestView v(10, 6, 2);
	Buffer_Clear(&v.vp, 1);
	CHECK(v.at(0, 0) == 1 && v.at(9, 5) == 1);
	CHECK(v.mem[10] == 0xEE);		// XAdd padding untouched

	Buffer_Put_Pixel(&v.vp, 3, 2, 9);
	CHECK(Buffer_Get_Pixel(&v.vp, 3, 2) == 9);
	Buffer_Put_Pixel(&v.vp, 10, 0, 9);	// out of range: ignored
	CHECK(v.mem[10] == 0xEE);
	CHECK(Buffer_Get_Pixel(&v.vp, -1, 0) == 0);

	/* Inclusive corners, swapped order, clipped at the edges. */
	Buffer_Fill_Rect(&v.vp, 12, 4, 8, 7, 5);
	CHECK(v.at(8, 4) == 5 && v.at(9, 5) == 5 && v.at(7, 4) == 1);
	CHECK(v.mem[10] == 0xEE);

	Buffer_Clear(&v.vp, 0);
	Buffer_Draw_Line(&v.vp, -5, 0, 20, 0, 7);	// clipped horizontal line
	int count = 0;
	for (int x = 0; x < 10; x++) count += v.at(x, 0) == 7;
	CHECK(count == 10);
	Buffer_Draw_Line(&v.vp, 0, 0, 5, 5, 3);	// diagonal
	CHECK(v.at(5, 5) == 3 && v.at(2, 2) == 3);
}

static void test_copies(void)
{
	TestView v(8, 8);
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) v.at(x, y) = (unsigned char)(y * 8 + x);

	/* Viewport -> linear, clipped on the left: destination keeps its layout. */
	unsigned char buf[4 * 3];
	memset(buf, 0xAA, sizeof(buf));
	Buffer_To_Buffer(&v.vp, -1, 2, 4, 3, buf, sizeof(buf));
	CHECK(buf[0] == 0xAA && buf[1] == 16 && buf[3] == 18 && buf[4 + 1] == 24);

	/* Linear -> viewport, clipped at the bottom right. */
	unsigned char src[3 * 3] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
	Buffer_To_Page(6, 6, 3, 3, src, &v.vp);
	CHECK(v.at(6, 6) == 1 && v.at(7, 7) == 5);

	/* Overlapping blit within one buffer (shift right by 1). */
	TestView w(8, 1);
	for (int x = 0; x < 8; x++) w.at(x, 0) = (unsigned char)x;
	Linear_Blit_To_Linear(&w.vp, &w.vp, 0, 0, 1, 0, 7, 1, 0);
	CHECK(w.at(1, 0) == 0 && w.at(7, 0) == 6);

	/* Transparent blit skips colour 0. */
	TestView a(4, 1), b(4, 1);
	a.at(0, 0) = 0; a.at(1, 0) = 5; a.at(2, 0) = 0; a.at(3, 0) = 6;
	memset(&b.mem[0], 9, 4);
	Linear_Blit_To_Linear(&a.vp, &b.vp, 0, 0, 0, 0, 4, 1, 1);
	CHECK(b.at(0, 0) == 9 && b.at(1, 0) == 5 && b.at(2, 0) == 9 && b.at(3, 0) == 6);

	/* 2x upscale. */
	TestView s(2, 1), d(4, 2);
	s.at(0, 0) = 1; s.at(1, 0) = 2;
	Linear_Scale_To_Linear(&s.vp, &d.vp, 0, 0, 0, 0, 2, 1, 4, 2, 0, 0);
	CHECK(d.at(0, 0) == 1 && d.at(1, 0) == 1 && d.at(2, 0) == 2 && d.at(3, 1) == 2);
}

static void test_shape_blit(void)
{
	enum { SHAPE_CENTER = 0x20, SHAPE_TRANS = 0x40, SHAPE_FADING = 0x100, SHAPE_GHOST = 0x1000 };
	unsigned char shape[3 * 2] = { 0, 1, 2, 3, 0, 4 };

	TestView v(6, 4);
	memset(&v.mem[0], 8, v.mem.size());
	Buffer_Frame_To_Page(1, 1, 3, 2, shape, &v.vp, SHAPE_TRANS);
	CHECK(v.at(1, 1) == 8 && v.at(2, 1) == 1 && v.at(3, 1) == 2 && v.at(1, 2) == 3 && v.at(2, 2) == 8);

	/* Centered and clipped on the left: pixel (1,0) of the shape lands at (0,0). */
	memset(&v.mem[0], 8, v.mem.size());
	Buffer_Frame_To_Page(0, 1, 3, 2, shape, &v.vp, SHAPE_CENTER);
	CHECK(v.at(0, 0) == 1 && v.at(1, 0) == 2 && v.at(0, 1) == 0);

	/* Fading applied twice through a +1 table. */
	unsigned char fade[256];
	for (int i = 0; i < 256; i++) fade[i] = (unsigned char)(i + 1);
	memset(&v.mem[0], 8, v.mem.size());
	Buffer_Frame_To_Page(0, 0, 3, 2, shape, &v.vp, SHAPE_TRANS | SHAPE_FADING, fade, 2);
	CHECK(v.at(1, 0) == 3 && v.at(0, 0) == 8);

	/* Ghost: colour 4 blends with the screen via the translucency table. */
	std::vector<unsigned char> ghost(256 + 256 * 256, 0xFF);
	ghost[4] = 0;							// colour 4 uses translucency row 0
	ghost[256 + (0 << 8) + 8] = 42;			// blend of row 0 with screen colour 8
	memset(&v.mem[0], 8, v.mem.size());
	Buffer_Frame_To_Page(0, 0, 3, 2, shape, &v.vp, SHAPE_TRANS | SHAPE_GHOST, &ghost[0]);
	CHECK(v.at(2, 1) == 42 && v.at(1, 0) == 1);
}

static void test_clip_rect(void)
{
	int x = -2, y = 1, w = 5, h = 3;
	CHECK(Clip_Rect(&x, &y, &w, &h, 10, 10) == 1);
	CHECK(x == 0 && w == 3);
	x = 2; y = 2; w = 3; h = 3;
	CHECK(Clip_Rect(&x, &y, &w, &h, 10, 10) == 0);
	x = 12; y = 0; w = 3; h = 3;
	CHECK(Clip_Rect(&x, &y, &w, &h, 10, 10) == -1);
	x = 8; y = 8; w = 5; h = 5;
	CHECK(Clip_Rect(&x, &y, &w, &h, 10, 10) == 1);
	CHECK(w == 2 && h == 2);
}

static void test_unvq(void)
{
	unsigned char codebook[8 * 2];
	for (int i = 0; i < 16; i++) codebook[i] = (unsigned char)(100 + i);
	/* Two blocks: codebook entry 1, then solid colour 7. Low plane, then high plane. */
	unsigned char pointers[4] = { 1, 7, 0x00, 0x0F };
	unsigned char frame[8 * 2];
	memset(frame, 0, sizeof(frame));
	UnVQ_4x2(codebook, pointers, frame, 2, 1, 8);
	CHECK(frame[0] == 108 && frame[3] == 111 && frame[8] == 112 && frame[11] == 115);
	CHECK(frame[4] == 7 && frame[15] == 7);
}

int main(void)
{
	test_lcw();
	test_xor_delta();
	test_westwood_adpcm();
	test_primitives();
	test_copies();
	test_shape_blit();
	test_clip_rect();
	test_unvq();
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
