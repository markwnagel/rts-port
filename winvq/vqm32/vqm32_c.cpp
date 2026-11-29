/*
 * vqm32_c.cpp - C++ versions of the VQA player's assembly: vqa32/unvqbuff.asm
 * (UnVQ_4x2), and stand-ins for the DOS-only routines in vqm32 (mono.asm,
 * vb.asm, mcgabuf.asm, portio.asm) that the Win32 player still references.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */

extern "C" {

/*
 * Draw a frame of 4x2 pixel blocks. 'pointers' holds two planes of
 * blocksperrow*numrows bytes: low bytes, then high bytes. A high byte of 0x0F
 * means "fill with the colour in the low byte"; otherwise (high << 8 | low)
 * selects an 8-byte codebook entry (two rows of four pixels).
 */
void __cdecl UnVQ_4x2(unsigned char *codebook, unsigned char *pointers, unsigned char *buffer,
	unsigned long blocksperrow, unsigned long numrows, unsigned long bufwidth)
{
	unsigned long entries = blocksperrow * numrows;
	unsigned char const *lo = pointers;
	unsigned char const *hi = pointers + entries;
	for (unsigned long row = 0; row < numrows; row++, buffer += bufwidth * 2) {
		unsigned char *dst = buffer;
		for (unsigned long b = 0; b < blocksperrow; b++, dst += 4, lo++, hi++) {
			if (*hi == 0x0F) {
				for (int i = 0; i < 4; i++) dst[i] = dst[bufwidth + i] = *lo;
			} else {
				unsigned char const *cb = codebook + ((((unsigned)*hi << 8) | *lo) << 3);
				for (int i = 0; i < 4; i++) {
					dst[i] = cb[i];
					dst[bufwidth + i] = cb[4 + i];
				}
			}
		}
	}
}

/* mono.asm: the debug text display on a second, monochrome monitor. */
void __cdecl Mono_Enable(void) {}
void __cdecl Mono_Disable(void) {}
void __cdecl Mono_Set_Cursor(long, long) {}
void __cdecl Mono_Clear_Screen(void) {}
void __cdecl Mono_Draw_Rect(long, long, long, long, long, long) {}
void __cdecl Mono_Print(void const *) {}

/* vb.asm: waits on the VGA vertical-blank bit; DirectDraw paces the Win32 player. */
void __cdecl WaitNoVB(short) {}
void __cdecl WaitVB(short) {}

/* mcgabuf.asm: copies to VGA mode 13h memory, which does not exist under Win32. */
void __cdecl MCGA_BufferCopy(unsigned char *, unsigned char *) {}
void __cdecl MCGA_Blit(unsigned char *, unsigned char *, long, long) {}

/* portio.asm: reading a hardware port is not possible from user mode. */
short __cdecl inp(unsigned short) { return 0; }

}	// extern "C"
