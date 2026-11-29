/*
 * platform_sdl2.cpp - the platform interface (platform.h) on SDL2.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include "platform.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#if !defined(_WIN32)
#include <dirent.h>
#include <sys/stat.h>
#endif

namespace {

SDL_Window   *Window;
SDL_Renderer *Renderer;
SDL_Texture  *Texture;
unsigned char *Framebuffer;
Uint32 *Converted;			// true-colour copy for the texture
int ScreenWidth, ScreenHeight;
Uint32 Palette[256];
unsigned long LastPresent;

PlatformInputHandler Handler;
void (*PumpHook)(void);
bool InPump;
unsigned char KeyState[256];
int MouseX, MouseY, MouseButtons;

SDL_AudioDeviceID AudioDevice;
PlatformAudioCallback AudioCallback;
void *AudioUser;

/* Windows virtual-key codes (winuser.h); defined here to avoid windows.h. */
enum {
	VK_BACK = 0x08, VK_TAB = 0x09, VK_CLEAR = 0x0C, VK_RETURN = 0x0D,
	VK_SHIFT = 0x10, VK_CONTROL = 0x11, VK_MENU = 0x12, VK_PAUSE = 0x13, VK_CAPITAL = 0x14,
	VK_ESCAPE = 0x1B, VK_SPACE = 0x20, VK_PRIOR = 0x21, VK_NEXT = 0x22, VK_END = 0x23,
	VK_HOME = 0x24, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28,
	VK_SNAPSHOT = 0x2C, VK_INSERT = 0x2D, VK_DELETE = 0x2E,
	VK_NUMPAD0 = 0x60, VK_MULTIPLY = 0x6A, VK_ADD = 0x6B, VK_SUBTRACT = 0x6D,
	VK_DECIMAL = 0x6E, VK_DIVIDE = 0x6F, VK_F1 = 0x70, VK_NUMLOCK = 0x90, VK_SCROLL = 0x91,
	VK_OEM_1 = 0xBA, VK_OEM_PLUS = 0xBB, VK_OEM_COMMA = 0xBC, VK_OEM_MINUS = 0xBD,
	VK_OEM_PERIOD = 0xBE, VK_OEM_2 = 0xBF, VK_OEM_3 = 0xC0, VK_OEM_4 = 0xDB,
	VK_OEM_5 = 0xDC, VK_OEM_6 = 0xDD, VK_OEM_7 = 0xDE
};

/* SDL key to Windows virtual key; 0 if the game has no use for it. */
int To_VK(SDL_Keycode key)
{
	if (key >= SDLK_a && key <= SDLK_z) return 'A' + (key - SDLK_a);
	if (key >= SDLK_0 && key <= SDLK_9) return '0' + (key - SDLK_0);
	if (key >= SDLK_F1 && key <= SDLK_F12) return VK_F1 + (key - SDLK_F1);
	if (key >= SDLK_KP_1 && key <= SDLK_KP_9) return VK_NUMPAD0 + 1 + (key - SDLK_KP_1);
	switch (key) {
		case SDLK_BACKSPACE: return VK_BACK;
		case SDLK_TAB: return VK_TAB;
		case SDLK_CLEAR: return VK_CLEAR;
		case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
		case SDLK_LSHIFT: case SDLK_RSHIFT: return VK_SHIFT;
		case SDLK_LCTRL: case SDLK_RCTRL: return VK_CONTROL;
		case SDLK_LALT: case SDLK_RALT: return VK_MENU;
		case SDLK_PAUSE: return VK_PAUSE;
		case SDLK_CAPSLOCK: return VK_CAPITAL;
		case SDLK_ESCAPE: return VK_ESCAPE;
		case SDLK_SPACE: return VK_SPACE;
		case SDLK_PAGEUP: return VK_PRIOR;
		case SDLK_PAGEDOWN: return VK_NEXT;
		case SDLK_END: return VK_END;
		case SDLK_HOME: return VK_HOME;
		case SDLK_LEFT: return VK_LEFT;
		case SDLK_UP: return VK_UP;
		case SDLK_RIGHT: return VK_RIGHT;
		case SDLK_DOWN: return VK_DOWN;
		case SDLK_PRINTSCREEN: return VK_SNAPSHOT;
		case SDLK_INSERT: return VK_INSERT;
		case SDLK_DELETE: return VK_DELETE;
		case SDLK_KP_0: return VK_NUMPAD0;
		case SDLK_KP_MULTIPLY: return VK_MULTIPLY;
		case SDLK_KP_PLUS: return VK_ADD;
		case SDLK_KP_MINUS: return VK_SUBTRACT;
		case SDLK_KP_PERIOD: return VK_DECIMAL;
		case SDLK_KP_DIVIDE: return VK_DIVIDE;
		case SDLK_NUMLOCKCLEAR: return VK_NUMLOCK;
		case SDLK_SCROLLLOCK: return VK_SCROLL;
		case SDLK_SEMICOLON: return VK_OEM_1;
		case SDLK_EQUALS: return VK_OEM_PLUS;
		case SDLK_COMMA: return VK_OEM_COMMA;
		case SDLK_MINUS: return VK_OEM_MINUS;
		case SDLK_PERIOD: return VK_OEM_PERIOD;
		case SDLK_SLASH: return VK_OEM_2;
		case SDLK_BACKQUOTE: return VK_OEM_3;
		case SDLK_LEFTBRACKET: return VK_OEM_4;
		case SDLK_BACKSLASH: return VK_OEM_5;
		case SDLK_RIGHTBRACKET: return VK_OEM_6;
		case SDLK_QUOTE: return VK_OEM_7;
		default: return 0;
	}
}

int To_Button(Uint8 b)
{
	switch (b) {
		case SDL_BUTTON_LEFT: return PLATFORM_MOUSE_LEFT;
		case SDL_BUTTON_RIGHT: return PLATFORM_MOUSE_RIGHT;
		case SDL_BUTTON_MIDDLE: return PLATFORM_MOUSE_MIDDLE;
		default: return 0;
	}
}

void Clamp_Mouse(int &x, int &y)
{
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (ScreenWidth && x >= ScreenWidth) x = ScreenWidth - 1;
	if (ScreenHeight && y >= ScreenHeight) y = ScreenHeight - 1;
}

void SDLCALL Audio_Trampoline(void *, Uint8 *stream, int len)
{
	if (AudioCallback) {
		AudioCallback(AudioUser, stream, len);
	} else {
		memset(stream, 0, len);
	}
}

}	// namespace

extern "C" {

int Platform_Init(const char *title)
{
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS) != 0) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 0;
	}
	Window = SDL_CreateWindow(title ? title : "", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		640, 480, SDL_WINDOW_RESIZABLE);
	if (!Window) {
		fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
		return 0;
	}
	Renderer = SDL_CreateRenderer(Window, -1, 0);
	if (!Renderer) {
		fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
		return 0;
	}
	for (int i = 0; i < 256; i++) Palette[i] = 0xFF000000u;
	return 1;
}

void Platform_Shutdown(void)
{
	Platform_Audio_Close();
	if (Texture) SDL_DestroyTexture(Texture);
	if (Renderer) SDL_DestroyRenderer(Renderer);
	if (Window) SDL_DestroyWindow(Window);
	free(Framebuffer);
	free(Converted);
	Texture = 0; Renderer = 0; Window = 0; Framebuffer = 0; Converted = 0;
	ScreenWidth = ScreenHeight = 0;
	SDL_Quit();
}

void Platform_Message_Box(const char *title, const char *text)
{
	fprintf(stderr, "%s: %s\n", title ? title : "", text ? text : "");
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title ? title : "", text ? text : "", Window);
}

int Platform_Set_Video_Mode(int width, int height)
{
	if (!Renderer || width <= 0 || height <= 0) return 0;
	if (width == ScreenWidth && height == ScreenHeight && Framebuffer) return 1;

	if (Texture) SDL_DestroyTexture(Texture);
	Texture = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
	if (!Texture) {
		fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError());
		return 0;
	}
	free(Framebuffer);
	free(Converted);
	Framebuffer = (unsigned char *)calloc((size_t)width * height, 1);
	Converted = (Uint32 *)calloc((size_t)width * height, sizeof(Uint32));
	if (!Framebuffer || !Converted) return 0;
	ScreenWidth = width;
	ScreenHeight = height;
	SDL_RenderSetLogicalSize(Renderer, width, height);	// scales and maps mouse coordinates
	return 1;
}

int Platform_Screen_Width(void) { return ScreenWidth; }
int Platform_Screen_Height(void) { return ScreenHeight; }
unsigned char *Platform_Framebuffer(void) { return Framebuffer; }

void Platform_Set_Palette(const unsigned char *rgb, int first, int count)
{
	for (int i = 0; i < count && first + i < 256; i++) {
		/* 6-bit to 8-bit, filling the low bits so 63 becomes 255. */
		unsigned r = rgb[i * 3] & 0x3F, g = rgb[i * 3 + 1] & 0x3F, b = rgb[i * 3 + 2] & 0x3F;
		r = (r << 2) | (r >> 4); g = (g << 2) | (g >> 4); b = (b << 2) | (b >> 4);
		Palette[first + i] = 0xFF000000u | (r << 16) | (g << 8) | b;
	}
}

void Platform_Present(void)
{
	if (!Texture || !Framebuffer) return;
	size_t n = (size_t)ScreenWidth * ScreenHeight;
	for (size_t i = 0; i < n; i++) Converted[i] = Palette[Framebuffer[i]];
	SDL_UpdateTexture(Texture, 0, Converted, ScreenWidth * (int)sizeof(Uint32));
	SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 255);
	SDL_RenderClear(Renderer);
	SDL_RenderCopy(Renderer, Texture, 0, 0);
	SDL_RenderPresent(Renderer);
	LastPresent = Platform_Ticks_Ms();
}

unsigned long Platform_Ticks_Ms(void)
{
	return (unsigned long)SDL_GetTicks();
}

unsigned long Platform_Ticks_60Hz(void)
{
	return (unsigned long)(SDL_GetTicks64() * 60 / 1000);
}

void Platform_Sleep(unsigned long ms)
{
	unsigned long until = Platform_Ticks_Ms() + ms;
	do {
		Platform_Pump();
#ifdef __EMSCRIPTEN__
		emscripten_sleep(ms ? 1 : 0);
#else
		if (ms) SDL_Delay(1);
#endif
	} while (Platform_Ticks_Ms() < until);
}

void Platform_Set_Input_Handler(const PlatformInputHandler *handler)
{
	if (handler) Handler = *handler; else memset(&Handler, 0, sizeof(Handler));
}

void Platform_Set_Pump_Hook(void (*hook)(void))
{
	PumpHook = hook;
}

void Platform_Pump(void)
{
	/* Input handlers and hooks may call back into code that pumps. */
	if (InPump) return;
	InPump = true;
	if (PumpHook) PumpHook();
	SDL_Event e;
	while (SDL_PollEvent(&e)) {
		switch (e.type) {
			case SDL_QUIT:
				if (Handler.Quit) Handler.Quit(Handler.User);
				break;

			case SDL_KEYDOWN:
			case SDL_KEYUP: {
				int vk = To_VK(e.key.keysym.sym);
				if (!vk) break;
				int down = e.type == SDL_KEYDOWN;
				KeyState[vk] = (unsigned char)down;
				if (Handler.Key) Handler.Key(Handler.User, vk, down);
				break;
			}

			case SDL_MOUSEMOTION:
				MouseX = e.motion.x; MouseY = e.motion.y;
				Clamp_Mouse(MouseX, MouseY);
				if (Handler.Mouse_Move) Handler.Mouse_Move(Handler.User, MouseX, MouseY);
				break;

			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP: {
				int b = To_Button(e.button.button);
				if (!b) break;
				int down = e.type == SDL_MOUSEBUTTONDOWN;
				MouseX = e.button.x; MouseY = e.button.y;
				Clamp_Mouse(MouseX, MouseY);
				if (down) MouseButtons |= b; else MouseButtons &= ~b;
				if (Handler.Mouse_Button) Handler.Mouse_Button(Handler.User, b, down, MouseX, MouseY);
				break;
			}

			case SDL_WINDOWEVENT:
				if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED || e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
					int focus = e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED;
					if (!focus) {
						memset(KeyState, 0, sizeof(KeyState));	// keys released while away
						MouseButtons = 0;
					}
					if (Handler.Focus) Handler.Focus(Handler.User, focus);
				}
				break;
		}
	}
	if (Platform_Ticks_Ms() - LastPresent >= 16) Platform_Present();
	InPump = false;
}

void Platform_Get_Mouse(int *x, int *y)
{
	if (x) *x = MouseX;
	if (y) *y = MouseY;
}

int Platform_Mouse_Buttons(void) { return MouseButtons; }
int Platform_Key_Down(int vk) { return (vk >= 0 && vk < 256) ? KeyState[vk] : 0; }
void Platform_Show_Cursor(int show) { SDL_ShowCursor(show ? SDL_ENABLE : SDL_DISABLE); }

int Platform_Audio_Open(int rate, int channels, int bits, PlatformAudioCallback callback, void *user)
{
	Platform_Audio_Close();
	if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
		fprintf(stderr, "SDL audio: %s\n", SDL_GetError());
		return 0;
	}
	SDL_AudioSpec want, have;
	memset(&want, 0, sizeof(want));
	want.freq = rate;
	want.format = bits == 8 ? AUDIO_U8 : AUDIO_S16SYS;
	want.channels = (Uint8)channels;
	want.samples = 1024;
	want.callback = Audio_Trampoline;
	AudioCallback = callback;
	AudioUser = user;
	AudioDevice = SDL_OpenAudioDevice(0, 0, &want, &have, 0);	// exact format, SDL converts
	if (!AudioDevice) {
		fprintf(stderr, "SDL_OpenAudioDevice: %s\n", SDL_GetError());
		AudioCallback = 0;
		return 0;
	}
	SDL_PauseAudioDevice(AudioDevice, 0);
	return 1;
}

void Platform_Audio_Close(void)
{
	if (AudioDevice) SDL_CloseAudioDevice(AudioDevice);
	AudioDevice = 0;
	AudioCallback = 0;
}

void Platform_Audio_Pause(int pause) { if (AudioDevice) SDL_PauseAudioDevice(AudioDevice, pause ? 1 : 0); }
void Platform_Audio_Lock(void) { if (AudioDevice) SDL_LockAudioDevice(AudioDevice); }
void Platform_Audio_Unlock(void) { if (AudioDevice) SDL_UnlockAudioDevice(AudioDevice); }

int Platform_Resolve_Path(const char *name, char *out, int out_size)
{
	if (!name || !out || out_size <= 0) return 0;
#if defined(_WIN32)
	/* Windows file systems are already case-insensitive. */
	if ((int)strlen(name) >= out_size) return 0;
	strcpy(out, name);
	FILE *f = fopen(out, "rb");
	if (!f) return 0;
	fclose(f);
	return 1;
#else
	/* Walk the path one component at a time, matching names without case. */
	char path[4096];
	const char *p = name;
	if (*p == '/' || *p == '\\') {
		strcpy(path, "/");
		while (*p == '/' || *p == '\\') p++;
	} else {
		strcpy(path, ".");
	}
	while (*p) {
		char part[256];
		int n = 0;
		while (*p && *p != '/' && *p != '\\' && n < (int)sizeof(part) - 1) part[n++] = *p++;
		part[n] = 0;
		while (*p == '/' || *p == '\\') p++;
		if (!n || !strcmp(part, ".")) continue;

		char found[256] = "";
		DIR *dir = opendir(path);
		if (dir) {
			struct dirent *d;
			while ((d = readdir(dir)) != 0) {
				if (!strcmp(d->d_name, part)) { strcpy(found, d->d_name); break; }
				if (!found[0] && !strcasecmp(d->d_name, part)) strcpy(found, d->d_name);
			}
			closedir(dir);
		}
		if (!found[0]) return 0;
		size_t len = strlen(path);
		if (len + 1 + strlen(found) + 1 > sizeof(path)) return 0;
		if (path[len - 1] != '/') strcat(path, "/");
		strcat(path, found);
	}
	const char *result = (path[0] == '.' && path[1] == '/') ? path + 2 : path;
	if ((int)strlen(result) >= out_size) return 0;
	strcpy(out, result);
	return 1;
#endif
}

}	// extern "C"
