/* objbase.h - COM start-up calls (PORT_SDL2 builds); there is no COM here.
 * Part of a modified version of the GPL v3 Westwood/EA source release. */
#pragma once
#include <windows.h>
#include "unknwn.h"
#define COINIT_APARTMENTTHREADED 0x2
#define COINIT_MULTITHREADED 0x0
static inline HRESULT CoInitialize(LPVOID) { return S_OK; }
static inline HRESULT CoInitializeEx(LPVOID, DWORD) { return S_OK; }
static inline void CoUninitialize(void) {}
