/*
 * win32emu_ui.cpp - windows, the message queue, keyboard translation and
 * other user-interface calls, emulated on the platform layer (PORT_SDL2).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * There is one window (the platform's). Input from Platform_Pump() is turned
 * into the Windows messages the game's window procedure already handles
 * (WM_KEYDOWN, WM_LBUTTONDOWN, WM_ACTIVATEAPP, ...), with the same wParam and
 * lParam encodings, and DispatchMessage() calls that procedure. The game's
 * input code therefore runs unchanged.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "platform.h"

namespace {

struct EmuWindow { int unused; };
EmuWindow TheWindow;
HWND const MainHwnd = (HWND)&TheWindow;
WNDPROC WindowProc;
char ClassName[64];

enum { QUEUE_SIZE = 512 };
MSG Queue[QUEUE_SIZE];
int QueueHead, QueueCount;
bool QuitPosted;
int QuitCode;
UINT NextMessageId = 0xC000;

void Enqueue(UINT message, WPARAM wparam, LPARAM lparam)
{
	if (QueueCount == QUEUE_SIZE) return;	// full: drop, as Windows would
	MSG &m = Queue[(QueueHead + QueueCount) % QUEUE_SIZE];
	m.hwnd = MainHwnd;
	m.message = message;
	m.wParam = wparam;
	m.lParam = lparam;
	m.time = (DWORD)Platform_Ticks_Ms();
	int x, y;
	Platform_Get_Mouse(&x, &y);
	m.pt.x = x;
	m.pt.y = y;
	QueueCount++;
}

/* Set-1 scan codes for the virtual keys we report (bits 16-23 of lParam). */
UINT Scan_From_VK(UINT vk)
{
	static const unsigned char letters[26] = {
		0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
		0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C };
	static const unsigned char digits[10] = { 0x0B,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A };
	if (vk >= 'A' && vk <= 'Z') return letters[vk - 'A'];
	if (vk >= '0' && vk <= '9') return digits[vk - '0'];
	if (vk >= VK_F1 && vk <= VK_F10) return 0x3B + (vk - VK_F1);
	switch (vk) {
		case VK_F11: return 0x57;
		case VK_F12: return 0x58;
		case VK_ESCAPE: return 0x01;
		case VK_BACK: return 0x0E;
		case VK_TAB: return 0x0F;
		case VK_RETURN: return 0x1C;
		case VK_CONTROL: return 0x1D;
		case VK_SHIFT: return 0x2A;
		case VK_MENU: return 0x38;
		case VK_SPACE: return 0x39;
		case VK_CAPITAL: return 0x3A;
		case VK_NUMLOCK: return 0x45;
		case VK_SCROLL: return 0x46;
		case VK_HOME: return 0x47;
		case VK_UP: return 0x48;
		case VK_PRIOR: return 0x49;
		case VK_LEFT: return 0x4B;
		case VK_RIGHT: return 0x4D;
		case VK_END: return 0x4F;
		case VK_DOWN: return 0x50;
		case VK_NEXT: return 0x51;
		case VK_INSERT: return 0x52;
		case VK_DELETE: return 0x53;
		case 0xBA: return 0x27;	// ;
		case 0xBB: return 0x0D;	// =
		case 0xBC: return 0x33;	// ,
		case 0xBD: return 0x0C;	// -
		case 0xBE: return 0x34;	// .
		case 0xBF: return 0x35;	// /
		case 0xC0: return 0x29;	// `
		case 0xDB: return 0x1A;	// [
		case 0xDC: return 0x2B;	// backslash
		case 0xDD: return 0x1B;	// ]
		case 0xDE: return 0x28;	// '
		default: return 0;
	}
}

bool Extended_VK(UINT vk)
{
	switch (vk) {
		case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
		case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN: case VK_DIVIDE: case VK_NUMLOCK:
			return true;
		default:
			return false;
	}
}

WPARAM Mouse_Flags(void)
{
	int b = Platform_Mouse_Buttons();
	WPARAM w = 0;
	if (b & PLATFORM_MOUSE_LEFT) w |= MK_LBUTTON;
	if (b & PLATFORM_MOUSE_RIGHT) w |= MK_RBUTTON;
	if (b & PLATFORM_MOUSE_MIDDLE) w |= MK_MBUTTON;
	if (Platform_Key_Down(VK_SHIFT)) w |= MK_SHIFT;
	if (Platform_Key_Down(VK_CONTROL)) w |= MK_CONTROL;
	return w;
}

void On_Key(void *, int vk, int down)
{
	bool alt = Platform_Key_Down(VK_MENU) || vk == VK_MENU || vk == VK_F10;
	UINT message = down ? (alt ? WM_SYSKEYDOWN : WM_KEYDOWN) : (alt ? WM_SYSKEYUP : WM_KEYUP);
	LPARAM lparam = 1 | (Scan_From_VK(vk) << 16) | (Extended_VK(vk) ? (1 << 24) : 0);
	if (alt && vk != VK_F10) lparam |= 1 << 29;
	if (!down) lparam |= (LPARAM)0xC0000000ul;
	Enqueue(message, (WPARAM)vk, lparam);
}

void On_Mouse_Move(void *, int x, int y)
{
	Enqueue(WM_MOUSEMOVE, Mouse_Flags(), MAKELONG(x, y));
}

void On_Mouse_Button(void *, int button, int down, int x, int y)
{
	UINT message;
	switch (button) {
		case PLATFORM_MOUSE_LEFT: message = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
		case PLATFORM_MOUSE_RIGHT: message = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
		default: message = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
	}
	Enqueue(message, Mouse_Flags(), MAKELONG(x, y));
}

void On_Focus(void *, int has_focus)
{
	Enqueue(WM_ACTIVATEAPP, has_focus ? TRUE : FALSE, 0);
	Enqueue(WM_ACTIVATE, has_focus ? WA_ACTIVE : WA_INACTIVE, 0);
}

/* Closing the window ends the game the way Windows' WM_DESTROY did. */
void On_Quit(void *)
{
	Enqueue(WM_DESTROY, 0, 0);
}

void Install_Input(void)
{
	static bool installed = false;
	if (installed) return;
	installed = true;
	PlatformInputHandler h;
	memset(&h, 0, sizeof(h));
	h.Key = On_Key;
	h.Mouse_Move = On_Mouse_Move;
	h.Mouse_Button = On_Mouse_Button;
	h.Focus = On_Focus;
	h.Quit = On_Quit;
	Platform_Set_Input_Handler(&h);
}

}	// namespace

ATOM WINAPI RegisterClass(const WNDCLASS *wc)
{
	if (!wc) return 0;
	WindowProc = wc->lpfnWndProc;
	if (wc->lpszClassName) {
		strncpy(ClassName, wc->lpszClassName, sizeof(ClassName) - 1);
	}
	Install_Input();
	return 1;
}

HWND WINAPI CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID)
{
	Install_Input();
	if (WindowProc) WindowProc(MainHwnd, WM_CREATE, 0, 0);
	return MainHwnd;
}

LRESULT WINAPI DefWindowProc(HWND, UINT, WPARAM, LPARAM) { return 0; }
/* Showing the window activates it, so Windows sent the activation messages
 * then; the game waits for them before it starts. */
BOOL WINAPI ShowWindow(HWND, int show)
{
	static bool activated = false;
	if (show != SW_HIDE && show != SW_MINIMIZE && !activated) {
		activated = true;
		On_Focus(0, 1);
	}
	return TRUE;
}
BOOL WINAPI UpdateWindow(HWND) { return TRUE; }
HWND WINAPI SetFocus(HWND hwnd) { return hwnd; }
BOOL WINAPI SetForegroundWindow(HWND) { return TRUE; }
HWND WINAPI FindWindow(LPCSTR, LPCSTR) { return 0; }	// never "already running"
HICON WINAPI LoadIcon(HINSTANCE, LPCSTR) { return 0; }
HCURSOR WINAPI LoadCursor(HINSTANCE, LPCSTR) { return 0; }
HGDIOBJ WINAPI GetStockObject(int) { return 0; }
int WINAPI GetSystemMetrics(int index)
{
	if (index == SM_CXSCREEN) return Platform_Screen_Width() ? Platform_Screen_Width() : 640;
	if (index == SM_CYSCREEN) return Platform_Screen_Height() ? Platform_Screen_Height() : 480;
	return 0;
}
UINT WINAPI RegisterWindowMessage(LPCSTR) { return NextMessageId++; }

BOOL WINAPI PeekMessage(LPMSG msg, HWND, UINT, UINT, UINT remove)
{
	Platform_Pump();
	if (!QueueCount) {
		if (!QuitPosted) return FALSE;
		if (msg) { memset(msg, 0, sizeof(*msg)); msg->message = WM_QUIT; msg->wParam = (WPARAM)QuitCode; }
		return TRUE;
	}
	if (msg) *msg = Queue[QueueHead];
	if (remove & PM_REMOVE) {
		QueueHead = (QueueHead + 1) % QUEUE_SIZE;
		QueueCount--;
	}
	return TRUE;
}

BOOL WINAPI GetMessage(LPMSG msg, HWND, UINT, UINT)
{
	while (!QueueCount && !QuitPosted) Platform_Sleep(1);
	if (!QueueCount) {
		if (msg) { memset(msg, 0, sizeof(*msg)); msg->message = WM_QUIT; msg->wParam = (WPARAM)QuitCode; }
		return FALSE;
	}
	MSG m = Queue[QueueHead];
	QueueHead = (QueueHead + 1) % QUEUE_SIZE;
	QueueCount--;
	if (msg) *msg = m;
	return m.message != WM_QUIT;
}

BOOL WINAPI TranslateMessage(const MSG *) { return FALSE; }	// the game translates keys itself

LRESULT WINAPI DispatchMessage(const MSG *msg)
{
	if (!msg || !WindowProc) return 0;
	return WindowProc(msg->hwnd, msg->message, msg->wParam, msg->lParam);
}

BOOL WINAPI PostMessage(HWND, UINT message, WPARAM wparam, LPARAM lparam)
{
	Enqueue(message, wparam, lparam);
	return TRUE;
}

LRESULT WINAPI SendMessage(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
	return WindowProc ? WindowProc(hwnd ? hwnd : MainHwnd, message, wparam, lparam) : 0;
}

void WINAPI PostQuitMessage(int code)
{
	QuitPosted = true;
	QuitCode = code;
}

INT_PTR WINAPI DialogBox(HINSTANCE, LPCSTR, HWND, DLGPROC) { return -1; }

void WINAPI ExitProcess(UINT code)
{
	Platform_Shutdown();
	exit((int)code);
}

UINT WINAPI SetErrorMode(UINT) { return 0; }
DWORD WINAPI GetVersion(void) { return 0x0004; }	// "Windows 95": no NT-only paths
DWORD WINAPI GetPriorityClass(HANDLE) { return NORMAL_PRIORITY_CLASS; }

DWORD WINAPI GetModuleFileName(HMODULE, LPSTR name, DWORD size)
{
	if (!name || !size) return 0;
	char cwd[MAX_PATH];
	if (!getcwd(cwd, sizeof(cwd))) strcpy(cwd, ".");
	snprintf(name, size, "%s/game", cwd);
	return (DWORD)strlen(name);
}

static void Fill_Time(LPSYSTEMTIME st, bool local)
{
	time_t now = time(0);
	struct tm tmv;
	if (local) localtime_r(&now, &tmv); else gmtime_r(&now, &tmv);
	st->wYear = (WORD)(tmv.tm_year + 1900);
	st->wMonth = (WORD)(tmv.tm_mon + 1);
	st->wDayOfWeek = (WORD)tmv.tm_wday;
	st->wDay = (WORD)tmv.tm_mday;
	st->wHour = (WORD)tmv.tm_hour;
	st->wMinute = (WORD)tmv.tm_min;
	st->wSecond = (WORD)tmv.tm_sec;
	st->wMilliseconds = (WORD)(Platform_Ticks_Ms() % 1000);
}
void WINAPI GetSystemTime(LPSYSTEMTIME st) { if (st) Fill_Time(st, false); }
void WINAPI GetLocalTime(LPSYSTEMTIME st) { if (st) Fill_Time(st, true); }

/* There are no CD drives, so no volume has a label. */
BOOL WINAPI GetVolumeInformation(LPCSTR, LPSTR name, DWORD name_size, LPDWORD serial, LPDWORD max_component, LPDWORD flags, LPSTR fs_name, DWORD fs_size)
{
	if (name && name_size) name[0] = 0;
	if (serial) *serial = 0;
	if (max_component) *max_component = 255;
	if (flags) *flags = 0;
	if (fs_name && fs_size) fs_name[0] = 0;
	return FALSE;
}

/* --- Keyboard translation (US layout) ------------------------------------ */

UINT WINAPI MapVirtualKey(UINT code, UINT type)
{
	if (type == 0) return Scan_From_VK(code);		// MAPVK_VK_TO_VSC
	if (type == 1 || type == 3) {					// MAPVK_VSC_TO_VK(_EX)
		for (UINT vk = 1; vk < 256; vk++) if (Scan_From_VK(vk) == code) return vk;
		return 0;
	}
	if (type == 2) {								// MAPVK_VK_TO_CHAR
		BYTE state[256] = { 0 };
		WORD ch = 0;
		return ToAscii(code, 0, state, &ch, 0) == 1 ? (UINT)(ch & 0xFF) : 0;
	}
	return 0;
}

int WINAPI ToAscii(UINT vk, UINT, const BYTE *state, LPWORD out, UINT)
{
	bool shift = state && ((state[VK_SHIFT] | state[VK_LSHIFT] | state[VK_RSHIFT]) & 0x80);
	bool caps = state && (state[VK_CAPITAL] & 0x01);
	bool ctrl = state && ((state[VK_CONTROL] | state[VK_LCONTROL] | state[VK_RCONTROL]) & 0x80);
	int c = 0;
	if (vk >= 'A' && vk <= 'Z') {
		c = (shift != caps) ? (int)vk : (int)vk + 32;
		if (ctrl) c = (int)vk - 'A' + 1;
	} else if (vk >= '0' && vk <= '9') {
		static const char shifted[] = ")!@#$%^&*(";
		c = shift ? shifted[vk - '0'] : (int)vk;
	} else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
		c = '0' + (int)(vk - VK_NUMPAD0);
	} else {
		switch (vk) {
			case VK_SPACE: c = ' '; break;
			case VK_RETURN: c = '\r'; break;
			case VK_BACK: c = '\b'; break;
			case VK_TAB: c = '\t'; break;
			case VK_ESCAPE: c = 27; break;
			case VK_MULTIPLY: c = '*'; break;
			case VK_ADD: c = '+'; break;
			case VK_SUBTRACT: c = '-'; break;
			case VK_DECIMAL: c = '.'; break;
			case VK_DIVIDE: c = '/'; break;
			case 0xBA: c = shift ? ':' : ';'; break;
			case 0xBB: c = shift ? '+' : '='; break;
			case 0xBC: c = shift ? '<' : ','; break;
			case 0xBD: c = shift ? '_' : '-'; break;
			case 0xBE: c = shift ? '>' : '.'; break;
			case 0xBF: c = shift ? '?' : '/'; break;
			case 0xC0: c = shift ? '~' : '`'; break;
			case 0xDB: c = shift ? '{' : '['; break;
			case 0xDC: c = shift ? '|' : '\\'; break;
			case 0xDD: c = shift ? '}' : ']'; break;
			case 0xDE: c = shift ? '"' : '\''; break;
			default: c = 0; break;
		}
	}
	if (!c) return 0;
	if (out) *out = (WORD)c;
	return 1;
}

SHORT WINAPI VkKeyScan(CHAR ch)
{
	unsigned char c = (unsigned char)ch;
	if (c >= 'a' && c <= 'z') return (SHORT)(c - 32);
	if (c >= 'A' && c <= 'Z') return (SHORT)(c | 0x100);	// shift
	if (c >= '0' && c <= '9') return (SHORT)c;
	if (c == ' ') return VK_SPACE;
	for (UINT vk = 0xBA; vk <= 0xDE; vk++) {
		BYTE state[256] = { 0 };
		WORD out = 0;
		if (ToAscii(vk, 0, state, &out, 0) == 1 && out == c) return (SHORT)vk;
		state[VK_SHIFT] = 0x80;
		if (ToAscii(vk, 0, state, &out, 0) == 1 && out == c) return (SHORT)(vk | 0x100);
	}
	return -1;
}

BOOL WINAPI GetKeyboardState(PBYTE state)
{
	if (!state) return FALSE;
	for (int i = 0; i < 256; i++) state[i] = Platform_Key_Down(i) ? 0x80 : 0;
	return TRUE;
}
