/*
 * lcw_c.cpp - C++ versions of iff/lcwuncmp.asm, iff/lcwcomp.asm and the
 * game's code/lcwcomp.asm (LCW, a.k.a. "format 80" compression).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Commands (cmd = first byte):
 *   0cccpppp p           copy (ccc+3) bytes from (pppp p) bytes back
 *   10cccccc             copy cccccc literal bytes (0x80 alone ends the data)
 *   11cccccc p p         copy (cccccc+3) bytes from absolute offset p (16 bit)
 *   0xFE c c v           fill c (16 bit) bytes with v
 *   0xFF c c p p         copy c (16 bit) bytes from absolute offset p
 *
 * The decoder follows the original exactly, including never writing more
 * than 'length' bytes. The encoder is new (greedy, hash-chain match search);
 * its output is valid LCW but not byte-identical to Westwood's encoder.
 */
#include <stdlib.h>
#include <string.h>

extern "C" unsigned long __cdecl LCW_Uncompress(void *source, void *dest, unsigned long length)
{
	unsigned char const *src = (unsigned char const *)source;
	unsigned char *start = (unsigned char *)dest;
	unsigned char *dst = start;
	unsigned char *end = start + length;

	while (dst < end) {
		unsigned long maxlen = (unsigned long)(end - dst);
		unsigned char cmd = *src++;

		if (!(cmd & 0x80)) {
			/* Short relative copy. */
			unsigned long count = (cmd >> 4) + 3;
			unsigned long offset = ((cmd & 0x0F) << 8) | *src++;
			if (count > maxlen) count = maxlen;
			unsigned char const *from = dst - offset;
			while (count--) *dst++ = *from++;
			continue;
		}

		if (!(cmd & 0x40)) {
			/* Literal run; 0x80 terminates. */
			if (cmd == 0x80) break;
			unsigned long count = cmd & 0x3F;
			if (count > maxlen) count = maxlen;
			memcpy(dst, src, count);
			dst += count;
			src += count;
			continue;
		}

		unsigned long count = (cmd & 0x3F) + 3;
		if (cmd == 0xFE) {
			count = src[0] | (src[1] << 8);
			unsigned char value = src[2];
			src += 3;
			if (count > maxlen) count = maxlen;
			memset(dst, value, count);
			dst += count;
			continue;
		}
		if (cmd == 0xFF) {
			count = src[0] | (src[1] << 8);
			src += 2;
		}
		unsigned long offset = src[0] | (src[1] << 8);
		src += 2;
		if (count > maxlen) count = maxlen;
		unsigned char const *from = start + offset;
		while (count--) *dst++ = *from++;	// may overlap the output, so byte by byte
	}
	return (unsigned long)(dst - start);
}

/* ------------------------------------------------------------------------- */

namespace {

enum { HASH_BITS = 15, HASH_SIZE = 1 << HASH_BITS, MAX_CHAIN = 64, MIN_MATCH = 3 };

struct Writer {
	unsigned char *out;
	unsigned char *literal_cmd;	// open literal command byte, or null
	void literal(unsigned char c)
	{
		if (!literal_cmd || *literal_cmd == 0x80 + 63) {
			literal_cmd = out++;
			*literal_cmd = 0x80;
		}
		(*literal_cmd)++;
		*out++ = c;
	}
	void close_literal(void) { literal_cmd = 0; }
};

inline unsigned hash3(unsigned char const *p)
{
	return ((p[0] << 10) ^ (p[1] << 5) ^ p[2]) & (HASH_SIZE - 1);
}

}

/* Returns the number of bytes written to dest. Worst case is length*64/63+2. */
static unsigned long Port_LCW_Compress(unsigned char const *src, unsigned char *dest, unsigned long length)
{
	Writer w = { dest, 0 };
	if (!length) { *w.out++ = 0x80; return 1; }

	int *head = (int *)malloc(HASH_SIZE * sizeof(int));
	int *chain = (int *)malloc(length * sizeof(int));
	if (!head || !chain) {
		/* Out of memory: store everything as literals. */
		for (unsigned long i = 0; i < length; i++) w.literal(src[i]);
		*w.out++ = 0x80;
		free(head); free(chain);
		return (unsigned long)(w.out - dest);
	}
	for (int i = 0; i < HASH_SIZE; i++) head[i] = -1;

	unsigned long pos = 0;
	while (pos < length) {
		unsigned long remain = length - pos;
		unsigned long best_len = 0, best_pos = 0;

		/* A run of one byte value is cheapest as a fill. */
		unsigned long run = 1;
		while (run < remain && run < 0xFFFF && src[pos + run] == src[pos]) run++;

		if (remain >= MIN_MATCH) {
			unsigned h = hash3(src + pos);
			int cand = head[h];
			for (int tries = 0; cand >= 0 && tries < MAX_CHAIN; tries++, cand = chain[cand]) {
				unsigned long c = (unsigned long)cand;
				bool absolute_ok = c <= 0xFFFF;
				bool relative_ok = pos - c <= 0x0FFF;
				if (!absolute_ok && !relative_ok) continue;	// older entries may be in absolute range
				unsigned long limit = remain < 0xFFFF ? remain : 0xFFFF;
				if (!absolute_ok) limit = limit < 10 ? limit : 10;
				unsigned long n = 0;
				while (n < limit && src[c + n] == src[pos + n]) n++;
				if (n > best_len) { best_len = n; best_pos = c; if (n == limit) break; }
			}
		}

		unsigned long used;
		if (run >= MIN_MATCH && run >= best_len) {
			w.close_literal();
			*w.out++ = 0xFE;
			*w.out++ = (unsigned char)run;
			*w.out++ = (unsigned char)(run >> 8);
			*w.out++ = src[pos];
			used = run;
		} else if (best_len >= MIN_MATCH) {
			w.close_literal();
			unsigned long dist = pos - best_pos;
			if (best_len <= 10 && dist <= 0x0FFF) {
				*w.out++ = (unsigned char)(((best_len - 3) << 4) | (dist >> 8));
				*w.out++ = (unsigned char)dist;
			} else if (best_len <= 64) {
				*w.out++ = (unsigned char)(0xC0 | (best_len - 3));
				*w.out++ = (unsigned char)best_pos;
				*w.out++ = (unsigned char)(best_pos >> 8);
			} else {
				*w.out++ = 0xFF;
				*w.out++ = (unsigned char)best_len;
				*w.out++ = (unsigned char)(best_len >> 8);
				*w.out++ = (unsigned char)best_pos;
				*w.out++ = (unsigned char)(best_pos >> 8);
			}
			used = best_len;
		} else {
			w.literal(src[pos]);
			used = 1;
		}

		/* Index every position we passed. */
		for (unsigned long i = 0; i < used; i++, pos++) {
			if (length - pos >= MIN_MATCH) {
				unsigned h = hash3(src + pos);
				chain[pos] = head[h];
				head[h] = (int)pos;
			}
		}
	}
	*w.out++ = 0x80;
	free(head);
	free(chain);
	return (unsigned long)(w.out - dest);
}

extern "C" unsigned long __cdecl LCW_Compress(void *source, void *dest, unsigned long length)
{
	return Port_LCW_Compress((unsigned char const *)source, (unsigned char *)dest, length);
}

/* The game's own entry point (code/lcwcomp.asm), same format. */
extern "C" int __cdecl LCW_Comp(void const *source, void *dest, int length)
{
	return (int)Port_LCW_Compress((unsigned char const *)source, (unsigned char *)dest, (unsigned long)length);
}
