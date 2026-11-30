/*
 * platform_web.cpp - the platform interface (platform.h) in the browser,
 * on Emscripten's HTML5 APIs: a canvas for video, DOM events for input and
 * Web Audio for sound. No SDL.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Built with Asyncify: the game's loops never return to the browser, so
 * Platform_Pump() yields (emscripten_sleep) about 60 times a second. Event
 * callbacks only queue events; Platform_Pump() delivers them to the game.
 * The page (web/loader.js) owns the canvas element, Module.canvas.
 */
#include "platform.h"

#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

unsigned char *Framebuffer;
unsigned int *Rgba;			// R,G,B,A bytes for ImageData
int ScreenWidth, ScreenHeight;
unsigned int Palette[256];
double LastPresent, LastYield;

PlatformInputHandler Handler;
void (*PumpHook)(void);
bool InPump;
unsigned char KeyState[256];
int MouseX, MouseY, MouseButtons;

PlatformAudioCallback AudioCallback;
void *AudioUser;
int AudioChannels, AudioBits;
bool AudioPaused;

enum EventType { EV_KEY, EV_MOVE, EV_BUTTON, EV_FOCUS };
struct Event { EventType type; int a, b, c, d; };
enum { QUEUE_SIZE = 1024 };
Event Queue[QUEUE_SIZE];
int QueueHead, QueueCount;

void Push(EventType type, int a, int b = 0, int c = 0, int d = 0)
{
	if (QueueCount == QUEUE_SIZE) return;
	Event &e = Queue[(QueueHead + QueueCount) % QUEUE_SIZE];
	e.type = type; e.a = a; e.b = b; e.c = c; e.d = d;
	QueueCount++;
}

/* Canvas pixel coordinates from a mouse event (the canvas may be scaled by CSS). */
EM_JS(void, Web_Canvas_Point, (int client_x, int client_y, int *out), {
	var c = Module['canvas'];
	var r = c.getBoundingClientRect();
	var x = r.width ? Math.floor((client_x - r.left) * c.width / r.width) : 0;
	var y = r.height ? Math.floor((client_y - r.top) * c.height / r.height) : 0;
	HEAP32[out >> 2] = x;
	HEAP32[(out >> 2) + 1] = y;
});

EM_JS(void, Web_Set_Canvas_Size, (int w, int h), {
	var c = Module['canvas'];
	c.width = w;
	c.height = h;
	Module.webContext = c.getContext('2d');
	Module.webImage = Module.webContext.createImageData(w, h);
});

EM_JS(void, Web_Put_Image, (const void *rgba, int w, int h), {
	if (!Module.webImage) return;
	Module.webImage.data.set(HEAPU8.subarray(rgba, rgba + w * h * 4));
	Module.webContext.putImageData(Module.webImage, 0, 0);
});

EM_JS(void, Web_Show_Cursor, (int show), {
	Module['canvas'].style.cursor = show ? 'default' : 'none';
});

EM_JS(void, Web_Message, (const char *title, const char *text), {
	var t = UTF8ToString(title), m = UTF8ToString(text);
	if (Module.onMessageBox) Module.onMessageBox(t, m); else alert(t + "\n\n" + m);
});

/*
 * Web Audio: a ScriptProcessorNode pulls from the mixer callback. It is
 * deprecated but runs everywhere, needs no worker, and suits a single-threaded
 * program. Browsers only start audio after a user gesture, so the context is
 * resumed on the first key or click.
 */
EM_JS(int, Web_Audio_Open, (int rate, int channels), {
	var AC = window.AudioContext || window.webkitAudioContext;
	if (!AC) return 0;
	try {
		var ctx = new AC({ sampleRate: rate });
	} catch (e) {
		var ctx = new AC();
	}
	var frames = 2048;
	var node = ctx.createScriptProcessor(frames, 0, 2);
	/* The context may not run at the game's rate. Resample (nearest sample),
	   asking the mixer for exactly the frames played so it never runs ahead. */
	var step = rate / ctx.sampleRate;
	var buf = _malloc((Math.ceil(frames * step) + 2) * channels * 2);
	var carry = 0;
	node.onaudioprocess = function (ev) {
		var l = ev.outputBuffer.getChannelData(0), r = ev.outputBuffer.getChannelData(1);
		var n = l.length, c = channels - 1;
		var total = carry + n * step;
		var need = Math.max(1, Math.floor(total));
		_Platform_Web_Mix(buf, need * channels * 2);
		var s = HEAP16.subarray(buf >> 1, (buf >> 1) + need * channels);
		for (var i = 0; i < n; i++) {
			var k = Math.min(need - 1, Math.floor(carry + i * step));
			l[i] = s[k * channels] / 32768;
			r[i] = s[k * channels + c] / 32768;
		}
		carry = total - need;
	};
	node.connect(ctx.destination);
	Module.webAudio = { ctx: ctx, node: node, buf: buf };
	var resume = function () { if (ctx.state !== 'running') ctx.resume(); };
	document.addEventListener('keydown', resume);
	document.addEventListener('mousedown', resume);
	document.addEventListener('touchstart', resume);
	resume();
	return 1;
});

EM_JS(void, Web_Audio_Close, (void), {
	var a = Module.webAudio;
	if (!a) return;
	a.node.disconnect();
	a.ctx.close();
	_free(a.buf);
	Module.webAudio = null;
});

EM_BOOL On_Key(int type, const EmscriptenKeyboardEvent *e, void *)
{
	int vk = (int)e->keyCode;
	if (vk <= 0 || vk >= 256) return EM_FALSE;
	/* Let the browser keep a few of its own shortcuts. */
	if (vk == 0x7A /* F11: full screen */ || (e->ctrlKey && (vk == 'R' || vk == 'W'))) return EM_FALSE;
	Push(EV_KEY, vk, type == EMSCRIPTEN_EVENT_KEYDOWN);
	return EM_TRUE;		// keep F-keys, Tab, Backspace etc. from acting on the page
}

int To_Button(unsigned short b)
{
	return b == 0 ? PLATFORM_MOUSE_LEFT : (b == 2 ? PLATFORM_MOUSE_RIGHT : PLATFORM_MOUSE_MIDDLE);
}

EM_BOOL On_Mouse(int type, const EmscriptenMouseEvent *e, void *)
{
	int p[2];
	Web_Canvas_Point(e->clientX, e->clientY, p);
	if (type == EMSCRIPTEN_EVENT_MOUSEMOVE) {
		Push(EV_MOVE, p[0], p[1]);
	} else if (type == EMSCRIPTEN_EVENT_MOUSEDOWN || type == EMSCRIPTEN_EVENT_MOUSEUP) {
		Push(EV_BUTTON, To_Button(e->button), type == EMSCRIPTEN_EVENT_MOUSEDOWN, p[0], p[1]);
	}
	return EM_TRUE;
}

EM_BOOL On_Focus(int type, const EmscriptenFocusEvent *, void *)
{
	Push(EV_FOCUS, type == EMSCRIPTEN_EVENT_FOCUS);
	return EM_FALSE;
}

EM_BOOL No_Context_Menu(int, const EmscriptenMouseEvent *, void *) { return EM_TRUE; }

void Clamp_Mouse(int &x, int &y)
{
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (ScreenWidth && x >= ScreenWidth) x = ScreenWidth - 1;
	if (ScreenHeight && y >= ScreenHeight) y = ScreenHeight - 1;
}

}	// namespace

extern "C" {

/* Called from the Web Audio callback (exported). */
EMSCRIPTEN_KEEPALIVE void Platform_Web_Mix(unsigned char *stream, int len)
{
	if (AudioCallback && !AudioPaused) {
		AudioCallback(AudioUser, stream, len);
	} else {
		memset(stream, 0, len);
	}
}

int Platform_Init(const char *)
{
	const char *window = EMSCRIPTEN_EVENT_TARGET_WINDOW;
	emscripten_set_keydown_callback(window, 0, EM_TRUE, On_Key);
	emscripten_set_keyup_callback(window, 0, EM_TRUE, On_Key);
	emscripten_set_mousemove_callback("#canvas", 0, EM_TRUE, On_Mouse);
	emscripten_set_mousedown_callback("#canvas", 0, EM_TRUE, On_Mouse);
	emscripten_set_mouseup_callback(window, 0, EM_TRUE, On_Mouse);
	emscripten_set_focus_callback(window, 0, EM_TRUE, On_Focus);
	emscripten_set_blur_callback(window, 0, EM_TRUE, On_Focus);
	EM_ASM({ Module['canvas'].addEventListener('contextmenu', function (e) { e.preventDefault(); }); });
	for (int i = 0; i < 256; i++) Palette[i] = 0xFF000000u;
	LastYield = emscripten_get_now();
	return 1;
}

void Platform_Shutdown(void)
{
	Platform_Audio_Close();
	free(Framebuffer);
	free(Rgba);
	Framebuffer = 0;
	Rgba = 0;
	ScreenWidth = ScreenHeight = 0;
}

void Platform_Message_Box(const char *title, const char *text)
{
	fprintf(stderr, "%s: %s\n", title ? title : "", text ? text : "");
	Web_Message(title ? title : "", text ? text : "");
}

int Platform_Set_Video_Mode(int width, int height)
{
	if (width <= 0 || height <= 0) return 0;
	if (width == ScreenWidth && height == ScreenHeight && Framebuffer) return 1;
	free(Framebuffer);
	free(Rgba);
	Framebuffer = (unsigned char *)calloc((size_t)width * height, 1);
	Rgba = (unsigned int *)calloc((size_t)width * height, 4);
	if (!Framebuffer || !Rgba) return 0;
	ScreenWidth = width;
	ScreenHeight = height;
	Web_Set_Canvas_Size(width, height);
	return 1;
}

int Platform_Screen_Width(void) { return ScreenWidth; }
int Platform_Screen_Height(void) { return ScreenHeight; }
unsigned char *Platform_Framebuffer(void) { return Framebuffer; }

void Platform_Set_Palette(const unsigned char *rgb, int first, int count)
{
	for (int i = 0; i < count && first + i < 256; i++) {
		unsigned r = rgb[i * 3] & 0x3F, g = rgb[i * 3 + 1] & 0x3F, b = rgb[i * 3 + 2] & 0x3F;
		r = (r << 2) | (r >> 4); g = (g << 2) | (g >> 4); b = (b << 2) | (b >> 4);
		Palette[first + i] = 0xFF000000u | (b << 16) | (g << 8) | r;	// bytes R,G,B,A
	}
}

void Platform_Present(void)
{
	if (!Framebuffer) return;
	size_t n = (size_t)ScreenWidth * ScreenHeight;
	for (size_t i = 0; i < n; i++) Rgba[i] = Palette[Framebuffer[i]];
	Web_Put_Image(Rgba, ScreenWidth, ScreenHeight);
	LastPresent = emscripten_get_now();
}

unsigned long Platform_Ticks_Ms(void) { return (unsigned long)emscripten_get_now(); }
unsigned long Platform_Ticks_60Hz(void) { return (unsigned long)(emscripten_get_now() * 60.0 / 1000.0); }

void Platform_Sleep(unsigned long ms)
{
	double until = emscripten_get_now() + ms;
	do {
		Platform_Pump();
		emscripten_sleep(ms ? 1 : 0);
		LastYield = emscripten_get_now();
	} while (emscripten_get_now() < until);
}

void Platform_Set_Input_Handler(const PlatformInputHandler *handler)
{
	if (handler) Handler = *handler; else memset(&Handler, 0, sizeof(Handler));
}

void Platform_Set_Pump_Hook(void (*hook)(void)) { PumpHook = hook; }

void Platform_Pump(void)
{
	if (InPump) return;
	InPump = true;

	/* Let the browser run (paint, deliver input, play audio). */
	double now = emscripten_get_now();
	if (now - LastYield >= 16) {
		emscripten_sleep(0);
		LastYield = emscripten_get_now();
	}

	if (PumpHook) PumpHook();
	while (QueueCount) {
		Event e = Queue[QueueHead];
		QueueHead = (QueueHead + 1) % QUEUE_SIZE;
		QueueCount--;
		switch (e.type) {
			case EV_KEY:
				KeyState[e.a] = (unsigned char)e.b;
				if (Handler.Key) Handler.Key(Handler.User, e.a, e.b);
				break;
			case EV_MOVE:
				MouseX = e.a; MouseY = e.b;
				Clamp_Mouse(MouseX, MouseY);
				if (Handler.Mouse_Move) Handler.Mouse_Move(Handler.User, MouseX, MouseY);
				break;
			case EV_BUTTON:
				MouseX = e.c; MouseY = e.d;
				Clamp_Mouse(MouseX, MouseY);
				if (e.b) MouseButtons |= e.a; else MouseButtons &= ~e.a;
				if (Handler.Mouse_Button) Handler.Mouse_Button(Handler.User, e.a, e.b, MouseX, MouseY);
				break;
			case EV_FOCUS:
				if (!e.a) { memset(KeyState, 0, sizeof(KeyState)); MouseButtons = 0; }
				if (Handler.Focus) Handler.Focus(Handler.User, e.a);
				break;
		}
	}
	if (emscripten_get_now() - LastPresent >= 16) Platform_Present();
	InPump = false;
}

void Platform_Get_Mouse(int *x, int *y)
{
	if (x) *x = MouseX;
	if (y) *y = MouseY;
}

int Platform_Mouse_Buttons(void) { return MouseButtons; }
int Platform_Key_Down(int vk) { return (vk >= 0 && vk < 256) ? KeyState[vk] : 0; }
void Platform_Show_Cursor(int show) { Web_Show_Cursor(show); }

int Platform_Audio_Open(int rate, int channels, int bits, PlatformAudioCallback callback, void *user)
{
	Platform_Audio_Close();
	if (bits != 16 || (channels != 1 && channels != 2)) return 0;	// the mixer always asks for 16-bit
	AudioCallback = callback;
	AudioUser = user;
	AudioChannels = channels;
	AudioBits = bits;
	AudioPaused = false;
	if (!Web_Audio_Open(rate, channels)) { AudioCallback = 0; return 0; }
	return 1;
}

void Platform_Audio_Close(void)
{
	if (AudioCallback) Web_Audio_Close();
	AudioCallback = 0;
}

void Platform_Audio_Pause(int pause) { AudioPaused = pause != 0; }
void Platform_Audio_Lock(void) {}		// single-threaded: the audio callback never runs
void Platform_Audio_Unlock(void) {}	// while the game is running

}	// extern "C"
