/*
 * pal_c.cpp - C++ version of palette/pal.asm (Win32 path).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <string.h>

extern "C" {

void Set_DD_Palette(void *palette);	// misc/ddraw.cpp

/* The palette most recently sent to the display: 256 x RGB, 6 bits each. */
unsigned char CurrentPalette[768];

void __cdecl Set_Palette_Range(void *palette)
{
	memcpy(CurrentPalette, palette, sizeof(CurrentPalette));
	Set_DD_Palette(palette);
}

}
