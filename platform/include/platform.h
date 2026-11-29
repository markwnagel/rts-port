/*
 * platform.h - the operating-system interface the game needs, so it can run
 * on SDL2 (Linux, macOS, the browser) instead of Win32/DirectX.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Design notes:
 *  - The game draws into an 8-bit, 256-colour framebuffer owned here.
 *    Platform_Present() turns it into true colour through the palette.
 *  - Keys are reported as Windows virtual-key codes (VK_*), which is what
 *    the game's keyboard code (WWKeyboardClass) already understands.
 *  - There are no threads: time is read on demand, and all input arrives
 *    through Platform_Pump(), which the game calls where it used to pump
 *    Windows messages. In the browser that is also where it yields.
 *  - Plain C interface, usable from the library and the game alike.
 */
#ifndef PORT_PLATFORM_H
#define PORT_PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

/* --- Lifetime ------------------------------------------------------------ */

int  Platform_Init(const char *title);		/* 0 on failure */
void Platform_Shutdown(void);
void Platform_Message_Box(const char *title, const char *text);

/* --- Video --------------------------------------------------------------- */

/* (Re)create the game screen. The window may be any size; the picture is
 * scaled to fit with its aspect ratio kept. */
int  Platform_Set_Video_Mode(int width, int height);	/* 0 on failure */
int  Platform_Screen_Width(void);
int  Platform_Screen_Height(void);

/* The 8-bit framebuffer: Platform_Screen_Width() bytes per row, no padding. */
unsigned char *Platform_Framebuffer(void);

/* Palette entries are 6 bits per channel (VGA DAC values, 0..63), RGB order. */
void Platform_Set_Palette(const unsigned char *rgb, int first, int count);

/* Show the framebuffer now. */
void Platform_Present(void);

/* --- Time ---------------------------------------------------------------- */

unsigned long Platform_Ticks_Ms(void);
unsigned long Platform_Ticks_60Hz(void);	/* the game's "system tick" rate */
void Platform_Sleep(unsigned long ms);		/* also pumps events and presents */

/* --- Input --------------------------------------------------------------- */

enum {
	PLATFORM_MOUSE_LEFT = 1,
	PLATFORM_MOUSE_RIGHT = 2,
	PLATFORM_MOUSE_MIDDLE = 4
};

typedef struct PlatformInputHandler {
	void (*Key)(void *user, int vk, int down);
	void (*Mouse_Move)(void *user, int x, int y);	/* game screen coordinates */
	void (*Mouse_Button)(void *user, int button, int down, int x, int y);
	void (*Focus)(void *user, int has_focus);
	void (*Quit)(void *user);
	void *User;
} PlatformInputHandler;

void Platform_Set_Input_Handler(const PlatformInputHandler *handler);

/* Handle pending window and input events. Presents the framebuffer at most
 * about 60 times a second, so a game loop that calls this often is drawn. */
void Platform_Pump(void);

/* Called at the start of every Platform_Pump(), e.g. to run emulated timers.
 * Pass 0 to remove it. */
void Platform_Set_Pump_Hook(void (*hook)(void));

void Platform_Get_Mouse(int *x, int *y);		/* game screen coordinates */
int  Platform_Mouse_Buttons(void);				/* PLATFORM_MOUSE_* bits */
int  Platform_Key_Down(int vk);					/* current state of a key */
void Platform_Show_Cursor(int show);			/* the system cursor */

/* --- Audio --------------------------------------------------------------- */

/* Called on the audio thread (or, in the browser, between frames) to fill
 * 'len' bytes. Use Platform_Audio_Lock() to touch shared state. */
typedef void (*PlatformAudioCallback)(void *user, unsigned char *stream, int len);

int  Platform_Audio_Open(int rate, int channels, int bits, PlatformAudioCallback callback, void *user);
void Platform_Audio_Close(void);
void Platform_Audio_Pause(int pause);
void Platform_Audio_Lock(void);
void Platform_Audio_Unlock(void);

/* --- Files --------------------------------------------------------------- */

/* Find a file the way DOS and Windows did: case-insensitively, with '\'
 * accepted as a separator. Writes the real path to 'out'. 0 if not found. */
int Platform_Resolve_Path(const char *name, char *out, int out_size);

#ifdef __cplusplus
}
#endif

#endif
