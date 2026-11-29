/*
 * platform_selftest.cpp - headless checks of the SDL2 platform layer.
 * Runs with SDL's dummy video and audio drivers (set below), so it works in
 * CI without a display or sound card.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "platform.h"
#include "port_gvp.h"

extern "C" void Buffer_Fill_Rect(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color);

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

struct Recorder {
	int last_vk, last_down, keys;
	int mx, my, moves;
	int button, button_down, buttons;
	int quit;
};

static void on_key(void *u, int vk, int down) { Recorder *r = (Recorder *)u; r->last_vk = vk; r->last_down = down; r->keys++; }
static void on_move(void *u, int x, int y) { Recorder *r = (Recorder *)u; r->mx = x; r->my = y; r->moves++; }
static void on_button(void *u, int b, int down, int, int) { Recorder *r = (Recorder *)u; r->button = b; r->button_down = down; r->buttons++; }
static void on_quit(void *u) { ((Recorder *)u)->quit++; }

static volatile int audio_calls = 0;
static void on_audio(void *, unsigned char *stream, int len) { memset(stream, 0, len); audio_calls++; }

/* Read back the presented pixel at game-screen position (x, y). The picture
 * is letterboxed in the window, so map to window coordinates first. */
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

int main(int, char **)
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);

	CHECK(Platform_Init("selftest"));
	CHECK(Platform_Set_Video_Mode(640, 400));
	CHECK(Platform_Screen_Width() == 640 && Platform_Screen_Height() == 400);
	unsigned char *fb = Platform_Framebuffer();
	CHECK(fb != 0);

	/* Draw through the ported library routine into the platform framebuffer. */
	PortViewPort vp;
	memset(&vp, 0, sizeof(vp));
	vp.Offset = (long)fb;
	vp.Width = 640;
	vp.Height = 400;
	unsigned char pal[256 * 3];
	memset(pal, 0, sizeof(pal));
	pal[5 * 3 + 0] = 63;				// colour 5: full red
	pal[9 * 3 + 1] = 32;				// colour 9: half green
	Platform_Set_Palette(pal, 0, 256);
	Buffer_Fill_Rect(&vp, 0, 0, 639, 399, 5);
	Buffer_Fill_Rect(&vp, 0, 0, 9, 9, 9);
	Platform_Present();
	CHECK(read_pixel(320, 200) == 0xFFFF0000u);
	CHECK(read_pixel(5, 5) == 0xFF008200u);	// 32 -> 130 (6-bit to 8-bit)

	/* Palette updates take effect on the next present. */
	pal[5 * 3 + 2] = 63;
	Platform_Set_Palette(pal + 5 * 3, 5, 1);
	Platform_Present();
	CHECK(read_pixel(320, 200) == 0xFFFF00FFu);

	/* Input arrives as Windows virtual keys through Platform_Pump(). */
	Recorder rec;
	memset(&rec, 0, sizeof(rec));
	PlatformInputHandler h;
	memset(&h, 0, sizeof(h));
	h.Key = on_key; h.Mouse_Move = on_move; h.Mouse_Button = on_button; h.Quit = on_quit; h.User = &rec;
	Platform_Set_Input_Handler(&h);

	SDL_Event e;
	memset(&e, 0, sizeof(e));
	e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_a;
	SDL_PushEvent(&e);
	Platform_Pump();
	CHECK(rec.keys == 1 && rec.last_vk == 'A' && rec.last_down == 1);
	CHECK(Platform_Key_Down('A'));
	e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_ESCAPE;
	SDL_PushEvent(&e);
	e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RSHIFT;
	SDL_PushEvent(&e);
	Platform_Pump();
	CHECK(rec.keys == 3 && rec.last_vk == 0x10);	// VK_SHIFT for either shift key

	memset(&e, 0, sizeof(e));
	e.type = SDL_MOUSEMOTION; e.motion.x = 100; e.motion.y = 50;
	SDL_PushEvent(&e);
	e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_RIGHT; e.button.x = 100; e.button.y = 50;
	SDL_PushEvent(&e);
	Platform_Pump();
	CHECK(rec.moves >= 1 && rec.buttons == 1 && rec.button == PLATFORM_MOUSE_RIGHT && rec.button_down);
	CHECK(Platform_Mouse_Buttons() == PLATFORM_MOUSE_RIGHT);
	int mx, my;
	Platform_Get_Mouse(&mx, &my);
	CHECK(mx >= 0 && mx < 640 && my >= 0 && my < 400);

	e.type = SDL_QUIT;
	SDL_PushEvent(&e);
	Platform_Pump();
	CHECK(rec.quit == 1);

	/* Time. */
	unsigned long t0 = Platform_Ticks_Ms(), s0 = Platform_Ticks_60Hz();
	Platform_Sleep(50);
	unsigned long t1 = Platform_Ticks_Ms(), s1 = Platform_Ticks_60Hz();
	CHECK(t1 - t0 >= 50);
	CHECK(s1 - s0 >= 2);

	/* Audio: the callback runs once the device is open. */
	CHECK(Platform_Audio_Open(22050, 1, 16, on_audio, 0));
	Platform_Sleep(300);
	CHECK(audio_calls > 0);
	Platform_Audio_Close();

	/* Files are found regardless of case, with '\' as a separator. */
	char dir[] = "/tmp/platform_selftest_XXXXXX";
	CHECK(mkdtemp(dir) != 0);
	char sub[512], file[512], query[512], out[512];
	snprintf(sub, sizeof(sub), "%s/Data", dir);
	mkdir(sub, 0755);
	snprintf(file, sizeof(file), "%s/Data/REDALERT.MIX", dir);
	FILE *f = fopen(file, "wb");
	if (f) { fputs("x", f); fclose(f); }
	snprintf(query, sizeof(query), "%s\\data\\redalert.mix", dir);
	CHECK(Platform_Resolve_Path(query, out, sizeof(out)) && !strcmp(out, file));
	snprintf(query, sizeof(query), "%s/data/missing.mix", dir);
	CHECK(!Platform_Resolve_Path(query, out, sizeof(out)));
	remove(file); rmdir(sub); rmdir(dir);

	Platform_Shutdown();
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
