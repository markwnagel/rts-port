/*
 * dsound.h - the DirectSound subset this code uses, emulated with a software
 * mixer on the platform layer (PORT_SDL2 builds). See dsound_emu.cpp.
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#ifndef PORT_WIN32EMU_DSOUND_H
#define PORT_WIN32EMU_DSOUND_H
#include <windows.h>
#include <mmsystem.h>
#include "unknwn.h"

#define MAKE_DSHRESULT(code) ((HRESULT)(0x88780000ul | (code)))
#define DS_OK S_OK
#define DSERR_ALLOCATED        MAKE_DSHRESULT(10)
#define DSERR_CONTROLUNAVAIL   MAKE_DSHRESULT(30)
#define DSERR_INVALIDPARAM     ((HRESULT)0x80070057L)
#define DSERR_INVALIDCALL      MAKE_DSHRESULT(50)
#define DSERR_GENERIC          E_FAIL
#define DSERR_PRIOLEVELNEEDED  MAKE_DSHRESULT(70)
#define DSERR_OUTOFMEMORY      E_OUTOFMEMORY
#define DSERR_BADFORMAT        MAKE_DSHRESULT(100)
#define DSERR_UNSUPPORTED      E_NOTIMPL
#define DSERR_NODRIVER         MAKE_DSHRESULT(120)
#define DSERR_ALREADYINITIALIZED MAKE_DSHRESULT(130)
#define DSERR_NOAGGREGATION    ((HRESULT)0x80040110L)
#define DSERR_BUFFERLOST       MAKE_DSHRESULT(150)
#define DSERR_OTHERAPPHASPRIO  MAKE_DSHRESULT(160)
#define DSERR_UNINITIALIZED    MAKE_DSHRESULT(170)

#define DSSCL_NORMAL        1
#define DSSCL_PRIORITY      2
#define DSSCL_EXCLUSIVE     3
#define DSSCL_WRITEPRIMARY  4

#define DSBCAPS_PRIMARYBUFFER   0x00000001
#define DSBCAPS_STATIC          0x00000002
#define DSBCAPS_LOCHARDWARE     0x00000004
#define DSBCAPS_LOCSOFTWARE     0x00000008
#define DSBCAPS_CTRLFREQUENCY   0x00000020
#define DSBCAPS_CTRLPAN         0x00000040
#define DSBCAPS_CTRLVOLUME      0x00000080
#define DSBCAPS_CTRLDEFAULT     0x000000E0
#define DSBCAPS_STICKYFOCUS     0x00004000
#define DSBCAPS_GLOBALFOCUS     0x00008000
#define DSBCAPS_GETCURRENTPOSITION2 0x00010000

#define DSBPLAY_LOOPING     0x00000001
#define DSBSTATUS_PLAYING   0x00000001
#define DSBSTATUS_BUFFERLOST 0x00000002
#define DSBSTATUS_LOOPING   0x00000004
#define DSBLOCK_FROMWRITECURSOR 0x00000001
#define DSBLOCK_ENTIREBUFFER    0x00000002
#define DSBVOLUME_MIN       -10000
#define DSBVOLUME_MAX       0
#define DSBPAN_LEFT         -10000
#define DSBPAN_CENTER       0
#define DSBPAN_RIGHT        10000

typedef struct _DSBUFFERDESC {
	DWORD dwSize, dwFlags, dwBufferBytes, dwReserved;
	LPWAVEFORMATEX lpwfxFormat;
} DSBUFFERDESC, *LPDSBUFFERDESC;
typedef const DSBUFFERDESC *LPCDSBUFFERDESC;
typedef struct _DSCAPS {
	DWORD dwSize, dwFlags, dwMinSecondarySampleRate, dwMaxSecondarySampleRate, dwPrimaryBuffers;
	DWORD dwMaxHwMixingAllBuffers, dwMaxHwMixingStaticBuffers, dwMaxHwMixingStreamingBuffers;
	DWORD dwFreeHwMixingAllBuffers, dwFreeHwMixingStaticBuffers, dwFreeHwMixingStreamingBuffers;
	DWORD dwMaxHw3DAllBuffers, dwMaxHw3DStaticBuffers, dwMaxHw3DStreamingBuffers;
	DWORD dwFreeHw3DAllBuffers, dwFreeHw3DStaticBuffers, dwFreeHw3DStreamingBuffers;
	DWORD dwTotalHwMemBytes, dwFreeHwMemBytes, dwMaxContigFreeHwMemBytes;
	DWORD dwUnlockTransferRateHwBuffers, dwPlayCpuOverheadSwBuffers, dwReserved1, dwReserved2;
} DSCAPS, *LPDSCAPS;

struct IDirectSoundBuffer : public IUnknown {
	virtual HRESULT GetCurrentPosition(LPDWORD play, LPDWORD write) = 0;
	virtual HRESULT GetFormat(LPWAVEFORMATEX format, DWORD size, LPDWORD written) = 0;
	virtual HRESULT GetStatus(LPDWORD status) = 0;
	virtual HRESULT GetVolume(LPLONG volume) = 0;
	virtual HRESULT Lock(DWORD offset, DWORD bytes, LPVOID *ptr1, LPDWORD bytes1, LPVOID *ptr2, LPDWORD bytes2, DWORD flags) = 0;
	virtual HRESULT Play(DWORD reserved, DWORD priority, DWORD flags) = 0;
	virtual HRESULT Restore(void) = 0;
	virtual HRESULT SetCurrentPosition(DWORD position) = 0;
	virtual HRESULT SetFormat(LPCWAVEFORMATEX format) = 0;
	virtual HRESULT SetFrequency(DWORD frequency) = 0;
	virtual HRESULT SetPan(LONG pan) = 0;
	virtual HRESULT SetVolume(LONG volume) = 0;
	virtual HRESULT Stop(void) = 0;
	virtual HRESULT Unlock(LPVOID ptr1, DWORD bytes1, LPVOID ptr2, DWORD bytes2) = 0;
};

struct IDirectSound : public IUnknown {
	virtual HRESULT CreateSoundBuffer(LPCDSBUFFERDESC desc, IDirectSoundBuffer **buffer, IUnknown *outer) = 0;
	virtual HRESULT GetCaps(LPDSCAPS caps) = 0;
	virtual HRESULT SetCooperativeLevel(HWND window, DWORD level) = 0;
};

typedef IDirectSound *LPDIRECTSOUND;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;

HRESULT WINAPI DirectSoundCreate(LPGUID device, LPDIRECTSOUND *object, IUnknown *outer);
#endif
