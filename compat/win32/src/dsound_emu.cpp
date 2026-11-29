/*
 * dsound_emu.cpp - the DirectSound subset in dsound.h, as a software mixer
 * on the platform layer's audio callback (PORT_SDL2 builds).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Secondary buffers keep their own format and are resampled into one
 * 22050 Hz, 16-bit stereo output. The play cursor advances as the mixer
 * consumes data, which is what the library's streaming code (it refills
 * looping buffers ahead of GetCurrentPosition) relies on. The primary buffer
 * only accepts format changes. If no audio device can be opened, everything
 * still "works", silently.
 */
#include <dsound.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"

namespace {

enum { OUTPUT_RATE = 22050, MAX_BUFFERS = 64 };

class EmuSoundBuffer;
EmuSoundBuffer *Active[MAX_BUFFERS];		// buffers that exist (the mixer skips stopped ones)
int ActiveCount;
bool AudioOpen;

long Gain_From_Db(LONG hundredths)			// 16.16 fixed-point linear gain
{
	if (hundredths <= DSBVOLUME_MIN) return 0;
	if (hundredths >= 0) return 65536;
	return (long)(65536.0 * pow(10.0, hundredths / 2000.0));
}

class EmuSoundBuffer : public IDirectSoundBuffer {
public:
	EmuSoundBuffer(bool primary, LPCDSBUFFERDESC desc) :
		Refs(1), Primary(primary), Data(0), Size(0), Position(0), Playing(false), Looping(false),
		Volume(0), Pan(0), GainL(65536), GainR(65536), Rate(OUTPUT_RATE), Channels(2), Bits(16)
	{
		if (desc->lpwfxFormat) Take_Format(desc->lpwfxFormat);
		if (!Primary) {
			Size = desc->dwBufferBytes;
			Data = (unsigned char *)calloc(Size ? Size : 1, 1);
			if (Bits == 8) memset(Data, 0x80, Size);
		}
		Platform_Audio_Lock();
		if (ActiveCount < MAX_BUFFERS) Active[ActiveCount++] = this;
		Platform_Audio_Unlock();
	}

	virtual ~EmuSoundBuffer()
	{
		Platform_Audio_Lock();
		for (int i = 0; i < ActiveCount; i++) {
			if (Active[i] == this) { Active[i] = Active[--ActiveCount]; break; }
		}
		Platform_Audio_Unlock();
		free(Data);
	}

	HRESULT QueryInterface(const IID &, void **object) { *object = 0; return E_NOTIMPL; }
	ULONG AddRef(void) { return ++Refs; }
	ULONG Release(void) { ULONG r = --Refs; if (!r) delete this; return r; }

	HRESULT GetCurrentPosition(LPDWORD play, LPDWORD write)
	{
		Platform_Audio_Lock();
		DWORD p = Size ? (DWORD)((Position >> 16) * Block()) % Size : 0;
		Platform_Audio_Unlock();
		if (play) *play = p;
		if (write) *write = Size ? (p + (Rate / 100) * Block()) % Size : 0;	// ~10 ms ahead
		return DS_OK;
	}

	HRESULT GetFormat(LPWAVEFORMATEX format, DWORD, LPDWORD written)
	{
		if (format) {
			memset(format, 0, sizeof(*format));
			format->wFormatTag = WAVE_FORMAT_PCM;
			format->nChannels = (WORD)Channels;
			format->nSamplesPerSec = Rate;
			format->wBitsPerSample = (WORD)Bits;
			format->nBlockAlign = (WORD)Block();
			format->nAvgBytesPerSec = Rate * Block();
		}
		if (written) *written = sizeof(WAVEFORMATEX);
		return DS_OK;
	}

	HRESULT GetStatus(LPDWORD status)
	{
		if (!status) return DSERR_INVALIDPARAM;
		*status = (Playing ? DSBSTATUS_PLAYING : 0) | (Playing && Looping ? DSBSTATUS_LOOPING : 0);
		return DS_OK;
	}

	HRESULT GetVolume(LPLONG volume) { if (volume) *volume = Volume; return DS_OK; }

	HRESULT Lock(DWORD offset, DWORD bytes, LPVOID *ptr1, LPDWORD bytes1, LPVOID *ptr2, LPDWORD bytes2, DWORD flags)
	{
		if (Primary || !Data) return DSERR_INVALIDCALL;
		if (flags & DSBLOCK_ENTIREBUFFER) { offset = 0; bytes = Size; }
		if (flags & DSBLOCK_FROMWRITECURSOR) GetCurrentPosition(0, &offset);
		if (offset >= Size || bytes > Size) return DSERR_INVALIDPARAM;
		DWORD first = bytes < Size - offset ? bytes : Size - offset;
		if (ptr1) *ptr1 = Data + offset;
		if (bytes1) *bytes1 = first;
		if (ptr2) *ptr2 = bytes > first ? Data : 0;
		if (bytes2) *bytes2 = bytes - first;
		return DS_OK;
	}

	HRESULT Unlock(LPVOID, DWORD, LPVOID, DWORD) { return DS_OK; }

	HRESULT Play(DWORD, DWORD, DWORD flags)
	{
		Platform_Audio_Lock();
		Playing = true;
		Looping = (flags & DSBPLAY_LOOPING) != 0;
		Platform_Audio_Unlock();
		return DS_OK;
	}

	HRESULT Stop(void)
	{
		Platform_Audio_Lock();
		Playing = false;
		Platform_Audio_Unlock();
		return DS_OK;
	}

	HRESULT Restore(void) { return DS_OK; }

	HRESULT SetCurrentPosition(DWORD position)
	{
		if (position > Size) return DSERR_INVALIDPARAM;
		Platform_Audio_Lock();
		Position = (unsigned long long)(position / Block()) << 16;
		Platform_Audio_Unlock();
		return DS_OK;
	}

	HRESULT SetFormat(LPCWAVEFORMATEX format)
	{
		if (!format) return DSERR_INVALIDPARAM;
		if (!Primary) return DSERR_INVALIDCALL;
		Take_Format(format);
		return DS_OK;
	}

	HRESULT SetFrequency(DWORD frequency)
	{
		Platform_Audio_Lock();
		if (frequency) Rate = frequency;
		Platform_Audio_Unlock();
		return DS_OK;
	}

	HRESULT SetPan(LONG pan) { Pan = pan; Update_Gain(); return DS_OK; }
	HRESULT SetVolume(LONG volume) { Volume = volume; Update_Gain(); return DS_OK; }

	/* Add this buffer's next 'frames' output frames into 'mix' (L,R pairs). */
	void Mix(int *mix, int frames)
	{
		if (Primary || !Playing || !Data || !Size) return;
		unsigned long frames_in = Size / Block();
		if (!frames_in) return;
		unsigned long long step = ((unsigned long long)Rate << 16) / OUTPUT_RATE;
		for (int i = 0; i < frames; i++) {
			unsigned long f = (unsigned long)(Position >> 16);
			if (f >= frames_in) {
				if (!Looping) { Playing = false; Position = 0; return; }
				Position -= (unsigned long long)frames_in << 16;
				f = (unsigned long)(Position >> 16);
			}
			int l, r;
			Sample(f, l, r);
			mix[i * 2] += (int)((l * GainL) >> 16);
			mix[i * 2 + 1] += (int)((r * GainR) >> 16);
			Position += step;
		}
	}

private:
	DWORD Block(void) const { return (DWORD)(Channels * (Bits / 8)) ? (DWORD)(Channels * (Bits / 8)) : 1; }

	void Take_Format(LPCWAVEFORMATEX f)
	{
		Rate = f->nSamplesPerSec ? f->nSamplesPerSec : OUTPUT_RATE;
		Channels = f->nChannels == 2 ? 2 : 1;
		Bits = f->wBitsPerSample == 8 ? 8 : 16;
	}

	void Update_Gain(void)
	{
		long g = Gain_From_Db(Volume);
		long gl = g, gr = g;
		if (Pan < 0) gr = (long)(((long long)g * Gain_From_Db(Pan)) >> 16);
		if (Pan > 0) gl = (long)(((long long)g * Gain_From_Db(-Pan)) >> 16);
		Platform_Audio_Lock();
		GainL = gl;
		GainR = gr;
		Platform_Audio_Unlock();
	}

	void Sample(unsigned long frame, int &l, int &r) const
	{
		unsigned char const *p = Data + frame * Block();
		if (Bits == 8) {
			l = ((int)p[0] - 128) << 8;
			r = Channels == 2 ? ((int)p[1] - 128) << 8 : l;
		} else {
			l = (short)(p[0] | (p[1] << 8));
			r = Channels == 2 ? (short)(p[2] | (p[3] << 8)) : l;
		}
	}

	ULONG Refs;
	bool Primary;
	unsigned char *Data;
	DWORD Size;
	unsigned long long Position;	// in frames, 16.16 fixed point
	bool Playing, Looping;
	LONG Volume, Pan;
	long GainL, GainR;
	DWORD Rate;
	int Channels, Bits;
};

void Mix_Callback(void *, unsigned char *stream, int len)
{
	static int mix[4096 * 2];
	int frames = len / 4;
	short *out = (short *)stream;
	while (frames > 0) {
		int n = frames < 4096 ? frames : 4096;
		memset(mix, 0, n * 2 * sizeof(int));
		for (int i = 0; i < ActiveCount; i++) Active[i]->Mix(mix, n);
		for (int i = 0; i < n * 2; i++) {
			int v = mix[i];
			out[i] = (short)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
		}
		out += n * 2;
		frames -= n;
	}
}

class EmuDirectSound : public IDirectSound {
public:
	EmuDirectSound() : Refs(1)
	{
		if (!AudioOpen) AudioOpen = Platform_Audio_Open(OUTPUT_RATE, 2, 16, Mix_Callback, 0) != 0;
	}
	HRESULT QueryInterface(const IID &, void **object) { *object = 0; return E_NOTIMPL; }
	ULONG AddRef(void) { return ++Refs; }
	ULONG Release(void) { ULONG r = --Refs; if (!r) delete this; return r; }

	HRESULT CreateSoundBuffer(LPCDSBUFFERDESC desc, IDirectSoundBuffer **buffer, IUnknown *)
	{
		if (!desc || !buffer) return DSERR_INVALIDPARAM;
		bool primary = (desc->dwFlags & DSBCAPS_PRIMARYBUFFER) != 0;
		if (!primary && (!desc->lpwfxFormat || !desc->dwBufferBytes)) return DSERR_INVALIDPARAM;
		*buffer = new EmuSoundBuffer(primary, desc);
		return DS_OK;
	}

	HRESULT GetCaps(LPDSCAPS caps)
	{
		if (!caps) return DSERR_INVALIDPARAM;
		DWORD size = caps->dwSize;
		memset(caps, 0, sizeof(*caps));
		caps->dwSize = size;
		caps->dwMinSecondarySampleRate = 4000;
		caps->dwMaxSecondarySampleRate = 96000;
		caps->dwPrimaryBuffers = 1;
		return DS_OK;
	}

	HRESULT SetCooperativeLevel(HWND, DWORD) { return DS_OK; }

private:
	ULONG Refs;
};

}	// namespace

HRESULT WINAPI DirectSoundCreate(LPGUID, LPDIRECTSOUND *object, IUnknown *)
{
	if (!object) return DSERR_INVALIDPARAM;
	*object = new EmuDirectSound;
	return DS_OK;
}
