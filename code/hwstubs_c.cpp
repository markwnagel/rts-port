/*
 * hwstubs_c.cpp - stand-ins for game routines that touched VGA hardware
 * directly, and for the proprietary MPEG movie DLL (mpgdll.lib).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <windows.h>
#include <ddraw.h>
#include "movie.h"

/* jshell.h / rgb.cpp: VGA DAC writes. Win32 sets the palette through DirectDraw. */
void outportb(int, unsigned char) {}
void outrgb(unsigned char, unsigned char, unsigned char) {}

extern "C" {

/* Debug aid that wrote a VGA palette register (vector.cpp, winstub.cpp). */
void Set_Palette_Register(int, int, int, int) {}

/* Mode X (planar 320x400) output, used only when that video mode is chosen. */
class GraphicBufferClass;
void ModeX_Blit(GraphicBufferClass *) {}

/*
 * mpgdll: MPEG movie playback for the DVD-era release. The DLL was never part
 * of the source release. With these stubs MPEG movies are simply skipped;
 * VQA movies are unaffected.
 */
void __stdcall MpgPlay(const char *, IDirectDraw *, IDirectDrawSurface *, RECT *) {}
void __stdcall MpgPause(void) {}
void __stdcall MpgResume(void) {}
void __stdcall MpgSetCallback(LPMPGCALLBACK, LPVOID) {}

}
