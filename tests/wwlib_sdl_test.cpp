/*
 * wwlib_sdl_test.cpp - the Win32 support library running on the SDL2
 * platform layer through the emulated Windows/DirectX API (PORT_SDL2).
 * Headless: uses SDL's dummy video and audio drivers.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#define WWFILE_H		// keep the library's file classes out, as the game does
#define RAWFILE_H
#include <wwlib32.h>
#include <mmsystem.h>
#include <dsound.h>
#include "port_sdl.h"
#include "platform.h"

extern HWND MainWindow;

/* Globals the game normally provides to the library. */
int ScreenWidth = 640;
int ScreenHeight = 400;
BOOL GameInFocus = TRUE;
WinTimerClass *WindowsTimer = 0;
BOOL Set_Video_Mode(HWND hwnd, int w, int h, int bits_per_pixel);
void Set_DD_Palette(void *palette);

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static Uint32 read_pixel(int x, int y)
{
	SDL_Renderer *r = SDL_GetRenderer(SDL_GetWindowFromID(1));
	int wx, wy;
	SDL_RenderLogicalToWindow(r, (float)x + 0.5f, (float)y + 0.5f, &wx, &wy);
	Uint32 px = 0;
	SDL_Rect rect = { wx, wy, 1, 1 };
	SDL_RenderReadPixels(r, &rect, SDL_PIXELFORMAT_ARGB8888, &px, 4);
	return px;
}

static int timer_hits = 0;
static void CALLBACK on_timer(UINT, UINT, DWORD_PTR user, DWORD_PTR, DWORD_PTR) { timer_hits += (int)user; }

int main(int, char **)
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
	CHECK(Platform_Init("wwlib test"));

	/* The library's own DirectDraw start-up, on the emulation. */
	CHECK(Set_Video_Mode(MainWindow, 640, 400, 8));
	CHECK(Platform_Screen_Width() == 640 && Platform_Screen_Height() == 400);

	GraphicBufferClass visible(640, 400, (GBC_Enum)(GBC_VISIBLE | GBC_VIDEOMEM));
	CHECK(visible.Get_IsDirectDraw());
	DDSCAPS caps;
	visible.Get_DD_Surface()->GetCaps(&caps);
	CHECK(!(caps.dwCaps & DDSCAPS_SYSTEMMEMORY));	// start-up treats this as fatal

	/* Drawing through the library's view-port classes. */
	CHECK(visible.Lock());
	visible.Clear(5);
	visible.Fill_Rect(10, 10, 19, 19, 9);
	visible.Draw_Line(0, 399, 639, 399, 9);
	visible.Unlock();

	/* A system-memory page blitted to the screen, as the game does. */
	GraphicBufferClass hidden(640, 400, (void *)0);
	CHECK(!hidden.Get_IsDirectDraw());
	hidden.Clear(0);
	hidden.Fill_Rect(100, 100, 109, 109, 12);
	hidden.Blit(visible, 100, 100, 200, 200, 10, 10);

	unsigned char pal[768];
	memset(pal, 0, sizeof(pal));
	pal[5 * 3 + 2] = 63;		// 5: blue
	pal[9 * 3 + 1] = 63;		// 9: green
	pal[12 * 3 + 0] = 63;		// 12: red
	Set_DD_Palette(pal);
	Platform_Present();
	CHECK(read_pixel(320, 200) == 0xFF0000FFu);
	CHECK(read_pixel(15, 15) == 0xFF00FF00u);
	CHECK(read_pixel(320, 399) == 0xFF00FF00u);
	CHECK(read_pixel(205, 205) == 0xFFFF0000u);

	/* Emulated timers fire from the event pump. */
	UINT id = timeSetEvent(10, 1, on_timer, 1, TIME_PERIODIC);
	CHECK(id != 0);
	Platform_Sleep(100);
	CHECK(timer_hits >= 5);
	timeKillEvent(id);
	int after = timer_hits;
	Platform_Sleep(50);
	CHECK(timer_hits == after);

	/* The tick counter follows the clock, even when nothing pumps events. */
	WinTimerClass timer(60, FALSE);
	unsigned t0 = WindowsTimer->Get_System_Tick_Count();
	unsigned long until = Platform_Ticks_Ms() + 100;
	while (Platform_Ticks_Ms() < until) {}		// busy-wait, no pumping
	unsigned t1 = WindowsTimer->Get_System_Tick_Count();
	CHECK(t1 - t0 >= 5 && t1 - t0 <= 8);

	/* DirectSound: a looping 8-bit buffer's play cursor advances. */
	LPDIRECTSOUND ds = 0;
	CHECK(DirectSoundCreate(0, &ds, 0) == DS_OK && ds);
	WAVEFORMATEX fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.wFormatTag = WAVE_FORMAT_PCM; fmt.nChannels = 1; fmt.nSamplesPerSec = 22050;
	fmt.wBitsPerSample = 8; fmt.nBlockAlign = 1; fmt.nAvgBytesPerSec = 22050;
	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc); desc.dwFlags = DSBCAPS_CTRLVOLUME; desc.dwBufferBytes = 22050; desc.lpwfxFormat = &fmt;
	LPDIRECTSOUNDBUFFER buf = 0;
	CHECK(ds->CreateSoundBuffer(&desc, &buf, 0) == DS_OK && buf);
	void *p1, *p2; DWORD n1, n2;
	CHECK(buf->Lock(22000, 100, &p1, &n1, &p2, &n2, 0) == DS_OK);
	CHECK(n1 == 50 && n2 == 50 && p2 != 0);		// wraps at the end
	buf->Unlock(p1, n1, p2, n2);
	CHECK(buf->Play(0, 0, DSBPLAY_LOOPING) == DS_OK);
	Platform_Sleep(300);
	DWORD play = 0, write = 0, status = 0;
	buf->GetCurrentPosition(&play, &write);
	buf->GetStatus(&status);
	CHECK(play > 0);
	CHECK(status & DSBSTATUS_PLAYING);
	buf->Stop();
	buf->Release();
	ds->Release();

	Platform_Shutdown();
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
