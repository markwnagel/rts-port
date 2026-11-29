/*
 * port_sdl.h - include SDL from code compiled with the game's settings.
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * SDL2 builds define WIN32 (it selects the Win95 code paths of the original),
 * but SDL's headers take WIN32 to mean the target is Windows. Hide it while
 * SDL's headers are read.
 */
#ifndef PORT_SDL_H
#define PORT_SDL_H
#pragma push_macro("WIN32")
#undef WIN32
#define SDL_MAIN_HANDLED
#include <SDL.h>
#pragma pop_macro("WIN32")
#endif
