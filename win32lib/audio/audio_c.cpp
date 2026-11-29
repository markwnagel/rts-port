/*
 * audio_c.cpp - C++ versions of the audio decoders:
 *   audio/auduncmp.asm   Decompress_Frame   (Westwood ADPCM)
 *   vqm32/audunzap.asm   AudioUnzap         (the same codec, VQA player copy)
 *   audio/soscodec.asm   sosCODECInitStream / sosCODECDecompressData
 *   audio/olsosdec.asm   General_sosCODECDecompressData
 *   vqm32/soscodec.asm   VQA_sosCODECInitStream / VQA_sosCODECDecompressData
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * The "sosCODEC" routines (from HMI's Sound Operating System) are IMA ADPCM.
 * Their source and the VQA player's copy keep their state in two differently
 * laid out _SOS_COMPRESS_INFO structs, so the decoder is a template.
 */
#include <stddef.h>

/* ------------------------------------------------------------------------- */
/* Westwood ADPCM. Each command byte: top two bits = mode, low six = count.  */

static const signed char Decode2[4]  = { -2, -1, 0, 1 };
static const signed char Decode4[16] = { -9, -8, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 8 };

static inline unsigned char clamp_add(unsigned char sample, int delta)
{
	int v = sample + delta;
	return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

/* Returns the number of source bytes consumed; 'count' is the output size. */
static long westwood_adpcm(void *source, void *dest, long count)
{
	enum { CODE_2BIT = 0, CODE_4BIT = 1, CODE_RAW = 2, CODE_SILENCE = 3 };
	unsigned char const *src = (unsigned char const *)source;
	unsigned char *dst = (unsigned char *)dest;
	unsigned char sample = 0x80;
	long incount = 0;

	while (count > 0) {
		unsigned char cmd = *src++;
		incount++;
		int mode = cmd >> 6;
		int n = cmd & 0x3F;

		if (mode == CODE_RAW) {
			if (n & 0x20) {
				/* One 5-bit signed delta, added without clamping. */
				sample = (unsigned char)(sample + ((signed char)(n << 3) >> 3));
				*dst++ = sample;
				count--;
			} else {
				n++;
				for (int i = 0; i < n; i++) *dst++ = *src++;
				incount += n;
				count -= n;
				sample = dst[-1];
			}
			continue;
		}

		n++;
		if (mode == CODE_4BIT) {
			while (n--) {
				unsigned char b = *src++;
				incount++;
				sample = clamp_add(sample, Decode4[b & 0x0F]);
				*dst++ = sample;
				sample = clamp_add(sample, Decode4[b >> 4]);
				*dst++ = sample;
				count -= 2;
			}
		} else if (mode == CODE_2BIT) {
			while (n--) {
				unsigned char b = *src++;
				incount++;
				for (int shift = 0; shift < 8; shift += 2) {
					sample = clamp_add(sample, Decode2[(b >> shift) & 3]);
					*dst++ = sample;
				}
				count -= 4;
			}
		} else {
			/* CODE_SILENCE: repeat the current sample. */
			for (int i = 0; i < n; i++) *dst++ = sample;
			count -= n;
		}
	}
	return incount;
}

extern "C" long __cdecl Decompress_Frame(void *source, void *dest, long size)
{
	if (!source || !dest || !size) return 0;
	return westwood_adpcm(source, dest, size);
}

extern "C" long __cdecl AudioUnzap(void *source, void *dest, long count)
{
	return westwood_adpcm(source, dest, count);
}

/* ------------------------------------------------------------------------- */
/* IMA ADPCM ("sosCODEC").                                                   */

static const short IndexTab[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
static const short StepTab[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
	34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
	157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
	724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
	3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
	15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

/* One channel's decoder state, as the asm kept it in the info struct. */
struct ImaChannel {
	unsigned long *sample_index;
	long *predicted;
	long *difference;
	short *code_buf;
	short *code;
	short *step;
	short *index;
};

/* Decodes 'samples' samples for one channel. Nibbles come low then high from
 * every 'src_step'-th byte; output samples are 'dst_step' bytes apart. */
static void ima_channel(ImaChannel const &ch, unsigned char const *src, unsigned char *dst,
	long samples, int src_step, int dst_step, bool sixteen)
{
	while (samples-- > 0) {
		int code;
		if (*ch.sample_index & 1) {
			code = ((unsigned short)*ch.code_buf >> 4) & 0x0F;
		} else {
			*ch.code_buf = *src;
			src += src_step;
			code = *ch.code_buf & 0x0F;
		}
		*ch.code = (short)code;

		long step = (unsigned short)*ch.step;
		long diff = step >> 3;
		if (code & 4) diff += step;
		if (code & 2) diff += step >> 1;
		if (code & 1) diff += step >> 2;
		if (code & 8) diff = -diff;
		*ch.difference = diff;

		long p = *ch.predicted + diff;
		if (p >= 0x7FFF) p = 0x7FFF;
		if (p <= -0x8000) p = -0x8000;
		*ch.predicted = p;

		if (sixteen) {
			dst[0] = (unsigned char)p;
			dst[1] = (unsigned char)(p >> 8);
		} else {
			dst[0] = (unsigned char)((p >> 8) ^ 0x80);
		}
		dst += dst_step;

		int index = *ch.index + IndexTab[code];
		if (index < 0) index = 0;
		if (index > 88) index = 88;
		*ch.index = (short)index;
		*ch.step = StepTab[index];
		(*ch.sample_index)++;
	}
}

/* General_/VQA_sosCODECDecompressData: 8 or 16 bit, mono or stereo. */
template<class INFO>
static unsigned long ima_decompress(INFO *info, unsigned long bytes)
{
	bool sixteen = info->wBitSize == 16;
	long samples = sixteen ? (long)(bytes >> 1) : (long)bytes;
	unsigned char const *src = (unsigned char const *)info->lpSource;
	unsigned char *dst = (unsigned char *)info->lpDest;
	info->dwSampleIndex = 0;
	info->dwSampleIndex2 = 0;

	ImaChannel left = { &info->dwSampleIndex, &info->dwPredicted, &info->dwDifference,
		&info->wCodeBuf, &info->wCode, &info->wStep, &info->wIndex };

	if (info->wChannels != 2) {
		ima_channel(left, src, dst, samples, 1, sixteen ? 2 : 1, sixteen);
	} else {
		ImaChannel right = { &info->dwSampleIndex2, &info->dwPredicted2, &info->dwDifference2,
			&info->wCodeBuf2, &info->wCode2, &info->wStep2, &info->wIndex2 };
		int dst_step = sixteen ? 4 : 2;
		ima_channel(left, src, dst, samples / 2, 2, dst_step, sixteen);
		ima_channel(right, src + 1, dst + (sixteen ? 2 : 1), samples / 2, 2, dst_step, sixteen);
	}
	return bytes;
}

/* win32lib's info struct (_SOS_COMPRESS_INFO in include/soscomp.h). */
struct PortSosInfo {
	char *lpSource;
	char *lpDest;
	unsigned long dwCompSize, dwUnCompSize;
	unsigned long dwSampleIndex;
	long dwPredicted, dwDifference;
	short wCodeBuf, wCode, wStep, wIndex;
	unsigned long dwSampleIndex2;
	long dwPredicted2, dwDifference2;
	short wCodeBuf2, wCode2, wStep2, wIndex2;
	short wBitSize;
	short wChannels;
};

/* The VQA player's info struct (winvq/include/vqm32/soscomp.h). */
struct VQA_COMPRESS_INFO {
	char *lpSource;
	char *lpDest;
	unsigned long dwCompSize, dwUnCompSize;
	short wBitSize, wChannels;
	unsigned long dwSampleIndex;
	long dwPredicted, dwDifference;
	short wCodeBuf, wCode, wStep, wIndex;
	unsigned long dwSampleIndex2;
	long dwPredicted2, dwDifference2;
	short wCodeBuf2, wCode2, wStep2, wIndex2;
};

extern "C" {

/* Like the original, this does not reset wStep (the general decoder reads it). */
void __cdecl sosCODECInitStream(PortSosInfo *info)
{
	info->wIndex = 0;
	info->dwPredicted = 0;
	info->wIndex2 = 0;
	info->dwPredicted2 = 0;
}

/*
 * The original's fast path handled only 16-bit mono (other formats returned
 * without decoding); its tables derive the step from wIndex alone.
 */
unsigned long __cdecl sosCODECDecompressData(PortSosInfo *info, unsigned long bytes)
{
	if (info->wBitSize != 16 || info->wChannels != 1) return 0;
	unsigned long sample_index = 0;
	long difference = 0;
	short code_buf = 0, code = 0, step = StepTab[info->wIndex];
	ImaChannel ch = { &sample_index, &info->dwPredicted, &difference, &code_buf, &code, &step, &info->wIndex };
	ima_channel(ch, (unsigned char const *)info->lpSource, (unsigned char *)info->lpDest, (long)(bytes >> 1), 1, 2, true);
	return bytes;
}

unsigned long __cdecl General_sosCODECDecompressData(PortSosInfo *info, unsigned long bytes)
{
	return ima_decompress(info, bytes);
}

void __cdecl VQA_sosCODECInitStream(VQA_COMPRESS_INFO *info)
{
	info->wIndex = 0;
	info->wStep = 7;
	info->dwPredicted = 0;
	info->dwSampleIndex = 0;
	info->wIndex2 = 0;
	info->wStep2 = 7;
	info->dwPredicted2 = 0;
	info->dwSampleIndex2 = 0;
}

unsigned long __cdecl VQA_sosCODECDecompressData(VQA_COMPRESS_INFO *info, unsigned long bytes)
{
	return ima_decompress(info, bytes);
}

}	// extern "C"
