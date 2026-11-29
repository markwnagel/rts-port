/*
 * ddraw_emu.cpp - the DirectDraw subset in ddraw.h, in software, on the
 * platform layer (PORT_SDL2 builds).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Only 8-bit (palettized) display modes exist. The primary surface's pixels
 * are the platform framebuffer, presented by Platform_Pump(); everything else
 * is ordinary memory. Blt supports colour fill and copies, with scaling and
 * colour-key 0, which is all the code asks of it.
 */
#include <ddraw.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"

const IID IID_IUnknown     = { 0x00000000, 0x0000, 0x0000, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
const IID IID_IDirectDraw2 = { 0xB3A6F3E0, 0x2B43, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };

namespace {

template<class BASE>
class RefCounted : public BASE {
public:
	RefCounted() : Refs(1) {}
	ULONG AddRef(void) { return ++Refs; }
	ULONG Release(void) { ULONG r = --Refs; if (!r) delete this; return r; }
	HRESULT QueryInterface(const IID &iid, void **object)
	{
		if (iid == IID_IUnknown) { *object = this; AddRef(); return S_OK; }
		*object = 0;
		return E_NOTIMPL;
	}
protected:
	ULONG Refs;
};

class EmuPalette;
EmuPalette *DisplayPalette;		// palette attached to the primary surface

class EmuPalette : public RefCounted<IDirectDrawPalette> {
public:
	EmuPalette(LPPALETTEENTRY entries)
	{
		memset(Entries, 0, sizeof(Entries));
		if (entries) memcpy(Entries, entries, sizeof(Entries));
	}
	~EmuPalette() { if (DisplayPalette == this) DisplayPalette = 0; }

	HRESULT GetEntries(DWORD, DWORD start, DWORD count, LPPALETTEENTRY entries)
	{
		if (start + count > 256) return DDERR_INVALIDPARAMS;
		memcpy(entries, Entries + start, count * sizeof(PALETTEENTRY));
		return DD_OK;
	}
	HRESULT SetEntries(DWORD, DWORD start, DWORD count, LPPALETTEENTRY entries)
	{
		if (start + count > 256) return DDERR_INVALIDPARAMS;
		memcpy(Entries + start, entries, count * sizeof(PALETTEENTRY));
		if (DisplayPalette == this) Apply(start, count);
		return DD_OK;
	}
	/* DirectDraw entries are 8 bits per channel; the platform takes VGA's 6. */
	void Apply(DWORD start, DWORD count)
	{
		unsigned char rgb[256 * 3];
		for (DWORD i = 0; i < count; i++) {
			rgb[i * 3 + 0] = Entries[start + i].peRed >> 2;
			rgb[i * 3 + 1] = Entries[start + i].peGreen >> 2;
			rgb[i * 3 + 2] = Entries[start + i].peBlue >> 2;
		}
		Platform_Set_Palette(rgb, (int)start, (int)count);
	}

	PALETTEENTRY Entries[256];
};

class EmuSurface : public RefCounted<IDirectDrawSurface> {
public:
	EmuSurface(bool primary, int width, int height) :
		Primary(primary), Width(width), Height(height), Pixels(0), Palette(0)
	{
		if (!Primary) Pixels = (unsigned char *)calloc((size_t)width * height, 1);
	}
	~EmuSurface()
	{
		free(Pixels);
		if (Palette) Palette->Release();
	}

	unsigned char *Bits(void) { return Primary ? Platform_Framebuffer() : Pixels; }
	int W(void) { return Primary ? Platform_Screen_Width() : Width; }
	int H(void) { return Primary ? Platform_Screen_Height() : Height; }

	HRESULT AddAttachedSurface(IDirectDrawSurface *) { return DD_OK; }
	HRESULT Flip(IDirectDrawSurface *, DWORD) { return DD_OK; }
	HRESULT GetBltStatus(DWORD) { return DD_OK; }
	HRESULT IsLost(void) { return DD_OK; }
	HRESULT Restore(void) { return DD_OK; }

	HRESULT GetCaps(LPDDSCAPS caps)
	{
		if (!caps) return DDERR_INVALIDPARAMS;
		caps->dwCaps = Primary ? (DDSCAPS_PRIMARYSURFACE | DDSCAPS_VIDEOMEMORY | DDSCAPS_FRONTBUFFER)
		                       : (DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY);
		return DD_OK;
	}

	HRESULT GetSurfaceDesc(LPDDSURFACEDESC desc)
	{
		if (!desc) return DDERR_INVALIDPARAMS;
		desc->dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT;
		desc->dwWidth = W();
		desc->dwHeight = H();
		desc->lPitch = W();
		desc->lpSurface = 0;
		memset(&desc->ddpfPixelFormat, 0, sizeof(desc->ddpfPixelFormat));
		desc->ddpfPixelFormat.dwSize = sizeof(desc->ddpfPixelFormat);
		desc->ddpfPixelFormat.dwRGBBitCount = 8;
		GetCaps(&desc->ddsCaps);
		return DD_OK;
	}

	HRESULT Lock(LPRECT rect, LPDDSURFACEDESC desc, DWORD, HANDLE)
	{
		if (!desc || !Bits()) return DDERR_INVALIDPARAMS;
		GetSurfaceDesc(desc);
		unsigned char *p = Bits();
		if (rect) p += rect->top * W() + rect->left;
		desc->lpSurface = p;
		return DD_OK;
	}

	HRESULT Unlock(LPVOID) { return DD_OK; }

	HRESULT SetPalette(IDirectDrawPalette *palette)
	{
		if (palette) palette->AddRef();
		if (Palette) Palette->Release();
		Palette = static_cast<EmuPalette *>(palette);
		if (Primary) {
			DisplayPalette = Palette;
			if (Palette) Palette->Apply(0, 256);
		}
		return DD_OK;
	}

	HRESULT GetPalette(IDirectDrawPalette **palette)
	{
		if (!palette) return DDERR_INVALIDPARAMS;
		*palette = Palette;
		if (!Palette) return DDERR_NOPALETTEATTACHED;
		Palette->AddRef();
		return DD_OK;
	}

	HRESULT Blt(LPRECT dest, IDirectDrawSurface *src, LPRECT src_rect, DWORD flags, LPDDBLTFX fx)
	{
		RECT d = { 0, 0, W(), H() };
		if (dest) d = *dest;
		if (!Clip(d, W(), H())) return DD_OK;
		unsigned char *dbits = Bits();
		if (!dbits) return DDERR_GENERIC;

		if (flags & DDBLT_COLORFILL) {
			unsigned char c = fx ? (unsigned char)fx->dwFillColor : 0;
			for (LONG y = d.top; y < d.bottom; y++) memset(dbits + y * W() + d.left, c, d.right - d.left);
			return DD_OK;
		}

		EmuSurface *s = static_cast<EmuSurface *>(src);
		if (!s || !s->Bits()) return DDERR_INVALIDPARAMS;
		RECT r = { 0, 0, s->W(), s->H() };
		if (src_rect) r = *src_rect;
		int sw = r.right - r.left, sh = r.bottom - r.top;
		int dw = (dest ? dest->right - dest->left : W()), dh = (dest ? dest->bottom - dest->top : H());
		if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) return DD_OK;
		LONG dx0 = dest ? dest->left : 0, dy0 = dest ? dest->top : 0;
		bool key = (flags & DDBLT_KEYSRC) != 0;

		for (LONG y = d.top; y < d.bottom; y++) {
			int sy = r.top + (int)((long long)(y - dy0) * sh / dh);
			if (sy < 0 || sy >= s->H()) continue;
			unsigned char const *srow = s->Bits() + sy * s->W();
			unsigned char *drow = dbits + y * W();
			for (LONG x = d.left; x < d.right; x++) {
				int sx = r.left + (int)((long long)(x - dx0) * sw / dw);
				if (sx < 0 || sx >= s->W()) continue;
				unsigned char c = srow[sx];
				if (key && !c) continue;
				drow[x] = c;
			}
		}
		return DD_OK;
	}

private:
	static bool Clip(RECT &r, int w, int h)
	{
		if (r.left < 0) r.left = 0;
		if (r.top < 0) r.top = 0;
		if (r.right > w) r.right = w;
		if (r.bottom > h) r.bottom = h;
		return r.right > r.left && r.bottom > r.top;
	}

	bool Primary;
	int Width, Height;
	unsigned char *Pixels;
	EmuPalette *Palette;
};

class EmuDirectDraw : public RefCounted<IDirectDraw2> {
public:
	HRESULT QueryInterface(const IID &iid, void **object)
	{
		if (iid == IID_IUnknown || iid == IID_IDirectDraw2) { *object = this; AddRef(); return S_OK; }
		*object = 0;
		return E_NOTIMPL;
	}

	HRESULT CreatePalette(DWORD, LPPALETTEENTRY entries, IDirectDrawPalette **palette, IUnknown *)
	{
		if (!palette) return DDERR_INVALIDPARAMS;
		*palette = new EmuPalette(entries);
		return DD_OK;
	}

	HRESULT CreateSurface(LPDDSURFACEDESC desc, IDirectDrawSurface **surface, IUnknown *)
	{
		if (!desc || !surface) return DDERR_INVALIDPARAMS;
		bool primary = (desc->dwFlags & DDSD_CAPS) && (desc->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE);
		if (primary) {
			if (!Platform_Framebuffer()) return DDERR_NOEXCLUSIVEMODE;
			*surface = new EmuSurface(true, 0, 0);
			return DD_OK;
		}
		int w = (desc->dwFlags & DDSD_WIDTH) ? (int)desc->dwWidth : 0;
		int h = (desc->dwFlags & DDSD_HEIGHT) ? (int)desc->dwHeight : 0;
		if (w <= 0 || h <= 0) return DDERR_INVALIDPARAMS;
		*surface = new EmuSurface(false, w, h);
		return DD_OK;
	}

	/* No blitter, no video memory: the game then draws everything itself. */
	HRESULT GetCaps(LPDDCAPS driver, LPDDCAPS emulation)
	{
		if (driver) { DWORD size = driver->dwSize; memset(driver, 0, sizeof(*driver)); driver->dwSize = size; }
		if (emulation) { DWORD size = emulation->dwSize; memset(emulation, 0, sizeof(*emulation)); emulation->dwSize = size; }
		return DD_OK;
	}

	HRESULT GetAvailableVidMem(LPDDSCAPS, LPDWORD total, LPDWORD free)
	{
		if (total) *total = 0;
		if (free) *free = 0;
		return DD_OK;
	}

	HRESULT RestoreDisplayMode(void) { return DD_OK; }
	HRESULT SetCooperativeLevel(HWND, DWORD) { return DD_OK; }

	HRESULT SetDisplayMode(DWORD width, DWORD height, DWORD bpp)
	{
		if (bpp != 8) return DDERR_INVALIDMODE;
		return Platform_Set_Video_Mode((int)width, (int)height) ? DD_OK : DDERR_INVALIDMODE;
	}
	HRESULT SetDisplayMode(DWORD width, DWORD height, DWORD bpp, DWORD, DWORD)
	{
		return SetDisplayMode(width, height, bpp);
	}

	/* The display is shown from the event pump; waiting for "vertical blank"
	 * is the natural moment to show the latest picture. */
	HRESULT WaitForVerticalBlank(DWORD, HANDLE)
	{
		Platform_Present();
		return DD_OK;
	}
};

}	// namespace

HRESULT WINAPI DirectDrawCreate(GUID *, LPDIRECTDRAW *object, IUnknown *)
{
	if (!object) return DDERR_INVALIDPARAMS;
	*object = new EmuDirectDraw;
	return DD_OK;
}
