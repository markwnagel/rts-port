/*
 * windows.h - the part of the Windows API this code uses, for builds that do
 * not target Windows (PORT_SDL2). Functions are implemented over the
 * platform layer in compat/win32/src/.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Only what the code needs is here, and types keep their Win32 sizes (this
 * is a 32-bit build): DWORD and LONG are 4 bytes, like long on i686.
 */
#ifndef PORT_WIN32EMU_WINDOWS_H
#define PORT_WIN32EMU_WINDOWS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <wchar.h>

/* --- Calling conventions and keywords ------------------------------------ */

#if defined(__i386__)
#ifndef __cdecl
#define __cdecl __attribute__((cdecl))
#endif
#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
#endif
#else	/* e.g. WebAssembly: one calling convention */
#define __cdecl
#define __stdcall
#endif
#define _cdecl __cdecl
#define _stdcall __stdcall
#define __pascal
#define _pascal
#define pascal
#define PASCAL
#define WINAPI
#define APIENTRY
#define CALLBACK
#define STDMETHODCALLTYPE
#define FAR
#define NEAR
#define CONST const
#define VOID void
#define __declspec(x)
#define _export
#define __export
#define __forceinline inline
#define _inline inline

/* --- Basic types --------------------------------------------------------- */

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef unsigned int UINT;
typedef long LONG;
typedef unsigned long ULONG;
typedef short SHORT;
typedef unsigned short USHORT;
typedef char CHAR;
typedef unsigned char UCHAR;
typedef wchar_t WCHAR;
typedef int INT;
typedef float FLOAT;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG;
typedef long long __int64;
typedef unsigned int UINT_PTR;
typedef int INT_PTR;
typedef long LONG_PTR;
typedef unsigned long ULONG_PTR, DWORD_PTR;
typedef BYTE BOOLEAN;
typedef long HRESULT;
typedef UINT WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
typedef WORD ATOM;
typedef DWORD COLORREF;

typedef void *LPVOID, *PVOID;
typedef const void *LPCVOID;
typedef char *LPSTR, *PSTR, *LPTSTR;
typedef const char *LPCSTR, *PCSTR, *LPCTSTR;
typedef char TCHAR;
typedef BYTE *LPBYTE, *PBYTE;
typedef WORD *LPWORD;
typedef DWORD *LPDWORD, *PDWORD;
typedef LONG *LPLONG, *PLONG;
typedef BOOL *LPBOOL;
typedef int *LPINT;
typedef UINT *LPUINT;

typedef union _LARGE_INTEGER {
	struct { DWORD LowPart; LONG HighPart; } u;
	struct { DWORD LowPart; LONG HighPart; };
	LONGLONG QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;

/* Handles are opaque pointers, as in Win32. */
#define PORT_DECLARE_HANDLE(name) struct name##__ { int unused; }; typedef struct name##__ *name
typedef void *HANDLE;
typedef HANDLE *LPHANDLE;
PORT_DECLARE_HANDLE(HWND);
PORT_DECLARE_HANDLE(HINSTANCE);
PORT_DECLARE_HANDLE(HDC);
PORT_DECLARE_HANDLE(HMENU);
PORT_DECLARE_HANDLE(HICON);
PORT_DECLARE_HANDLE(HBRUSH);
PORT_DECLARE_HANDLE(HFONT);
PORT_DECLARE_HANDLE(HBITMAP);
PORT_DECLARE_HANDLE(HPALETTE);
PORT_DECLARE_HANDLE(HPEN);
PORT_DECLARE_HANDLE(HKEY);
PORT_DECLARE_HANDLE(HGLOBAL__);
PORT_DECLARE_HANDLE(HRGN);
PORT_DECLARE_HANDLE(HACCEL);
PORT_DECLARE_HANDLE(HMMIO__);
typedef HICON HCURSOR;
typedef HINSTANCE HMODULE;
typedef HANDLE HGLOBAL, HLOCAL, HGDIOBJ, HRSRC;
typedef HKEY *PHKEY;
typedef void *HTASK;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef NULL
#define NULL 0
#endif
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define MAX_PATH 260
#define _MAX_PATH 260
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256
#define INFINITE 0xFFFFFFFFul

#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xFFFF))
#define HIWORD(l) ((WORD)(((DWORD_PTR)(l) >> 16) & 0xFFFF))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 0xFF))
#define HIBYTE(w) ((BYTE)(((DWORD_PTR)(w) >> 8) & 0xFF))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))

#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)

/* --- Structures ---------------------------------------------------------- */

typedef struct tagRECT { LONG left, top, right, bottom; } RECT, *LPRECT, *PRECT;
typedef const RECT *LPCRECT;
typedef struct tagPOINT { LONG x, y; } POINT, *LPPOINT, *PPOINT;
typedef struct tagSIZE { LONG cx, cy; } SIZE, *LPSIZE;
typedef struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG, *LPMSG;
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME, *LPFILETIME;
typedef struct _SYSTEMTIME {
	WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, *LPSYSTEMTIME;
typedef struct tagPALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY, *LPPALETTEENTRY;
typedef struct _GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; } GUID, IID, CLSID;
typedef GUID *LPGUID;
#ifdef __cplusplus
typedef const GUID &REFGUID;
typedef const IID &REFIID;
typedef const CLSID &REFCLSID;
#else
typedef const GUID *REFGUID, *REFIID, *REFCLSID;
#endif
typedef struct _SECURITY_ATTRIBUTES { DWORD nLength; LPVOID lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES, *LPSECURITY_ATTRIBUTES;
typedef struct _OVERLAPPED { ULONG_PTR Internal, InternalHigh; DWORD Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED, *LPOVERLAPPED;
typedef struct _CRITICAL_SECTION { void *impl; } CRITICAL_SECTION, *LPCRITICAL_SECTION;
typedef struct _MEMORYSTATUS {
	DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual;
} MEMORYSTATUS, *LPMEMORYSTATUS;


/* --- Constants ------------------------------------------------------------ */

#define ERROR_SUCCESS 0L
#define ERROR_FILE_NOT_FOUND 2L
#define ERROR_NO_MORE_ITEMS 259L
#define ERROR_IO_PENDING 997L
#define ERROR_IO_INCOMPLETE 996L
#define NO_ERROR 0L

#define MB_OK 0x00000000L
#define MB_OKCANCEL 0x00000001L
#define MB_YESNO 0x00000004L
#define MB_ICONHAND 0x00000010L
#define MB_ICONSTOP MB_ICONHAND
#define MB_ICONERROR MB_ICONHAND
#define MB_ICONQUESTION 0x00000020L
#define MB_ICONEXCLAMATION 0x00000030L
#define MB_ICONWARNING MB_ICONEXCLAMATION
#define MB_ICONINFORMATION 0x00000040L
#define MB_ICONASTERISK MB_ICONINFORMATION
#define MB_SYSTEMMODAL 0x00001000L
#define MB_TASKMODAL 0x00002000L
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7

#define HKEY_CLASSES_ROOT ((HKEY)(ULONG_PTR)0x80000000ul)
#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)0x80000001ul)
#define HKEY_LOCAL_MACHINE ((HKEY)(ULONG_PTR)0x80000002ul)
#define KEY_READ 0x20019
#define KEY_WRITE 0x20006
#define KEY_ALL_ACCESS 0xF003F
#define KEY_QUERY_VALUE 0x0001
#define REG_NONE 0
#define REG_SZ 1
#define REG_BINARY 3
#define REG_DWORD 4
#define REG_OPTION_NON_VOLATILE 0
typedef DWORD REGSAM;

#define DUPLICATE_SAME_ACCESS 0x00000002
#define THREAD_ALL_ACCESS 0x001F03FF
#define DRIVE_UNKNOWN 0
#define DRIVE_NO_ROOT_DIR 1
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED 3
#define DRIVE_REMOTE 4
#define DRIVE_CDROM 5
#define DRIVE_RAMDISK 6
#define ERROR 0		/* wingdi.h region result */
#define THREAD_PRIORITY_NORMAL 0
#define THREAD_PRIORITY_ABOVE_NORMAL 1
#define THREAD_PRIORITY_HIGHEST 2
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define NORMAL_PRIORITY_CLASS 0x20
#define HIGH_PRIORITY_CLASS 0x80
#define REALTIME_PRIORITY_CLASS 0x100

/* --- Functions (win32emu.cpp) -------------------------------------------- */

#ifdef __cplusplus
extern "C" {
#endif

DWORD WINAPI GetTickCount(void);
void  WINAPI Sleep(DWORD ms);
DWORD WINAPI GetLastError(void);
void  WINAPI SetLastError(DWORD error);
void  WINAPI OutputDebugString(LPCSTR text);
int   WINAPI MessageBox(HWND window, LPCSTR text, LPCSTR caption, UINT type);
void  WINAPI GlobalMemoryStatus(LPMEMORYSTATUS status);
HANDLE WINAPI GetCurrentProcess(void);
HANDLE WINAPI GetCurrentThread(void);
DWORD WINAPI GetCurrentThreadId(void);
BOOL  WINAPI SetThreadPriority(HANDLE thread, int priority);
BOOL  WINAPI SetPriorityClass(HANDLE process, DWORD priority);
BOOL  WINAPI CloseHandle(HANDLE handle);
BOOL  WINAPI DuplicateHandle(HANDLE src_process, HANDLE src, HANDLE dst_process, LPHANDLE dst, DWORD access, BOOL inherit, DWORD options);
/* Drives: only C: exists, and it is a fixed disk (the game's folder). */
UINT  WINAPI GetDriveType(LPCSTR root);
DWORD WINAPI GetLogicalDrives(void);
BOOL  WINAPI ResetEvent(HANDLE event);
BOOL  WINAPI SetEvent(HANDLE event);

void WINAPI InitializeCriticalSection(LPCRITICAL_SECTION cs);
void WINAPI DeleteCriticalSection(LPCRITICAL_SECTION cs);
void WINAPI EnterCriticalSection(LPCRITICAL_SECTION cs);
void WINAPI LeaveCriticalSection(LPCRITICAL_SECTION cs);

/* The registry: always empty here, so the code falls back to its defaults. */
LONG WINAPI RegOpenKeyEx(HKEY key, LPCSTR subkey, DWORD options, REGSAM sam, PHKEY result);
LONG WINAPI RegCreateKeyEx(HKEY key, LPCSTR subkey, DWORD reserved, LPSTR cls, DWORD options, REGSAM sam, LPSECURITY_ATTRIBUTES sa, PHKEY result, LPDWORD disposition);
LONG WINAPI RegQueryValueEx(HKEY key, LPCSTR name, LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD size);
LONG WINAPI RegSetValueEx(HKEY key, LPCSTR name, DWORD reserved, DWORD type, const BYTE *data, DWORD size);
LONG WINAPI RegEnumKeyEx(HKEY key, DWORD index, LPSTR name, LPDWORD name_size, LPDWORD reserved, LPSTR cls, LPDWORD cls_size, LPFILETIME time);
LONG WINAPI RegQueryInfoKey(HKEY key, LPSTR cls, LPDWORD cls_size, LPDWORD reserved, LPDWORD subkeys, LPDWORD max_subkey, LPDWORD max_class, LPDWORD values, LPDWORD max_value_name, LPDWORD max_value, LPDWORD security, LPFILETIME time);
LONG WINAPI RegCloseKey(HKEY key);

/* The mouse, in game screen coordinates. */
BOOL WINAPI GetCursorPos(LPPOINT point);
BOOL WINAPI SetCursorPos(int x, int y);
BOOL WINAPI ClipCursor(const RECT *rect);
HCURSOR WINAPI SetCursor(HCURSOR cursor);
int  WINAPI ShowCursor(BOOL show);
SHORT WINAPI GetAsyncKeyState(int vk);
SHORT WINAPI GetKeyState(int vk);

/* DOS/Watcom C library extras. */
char *itoa(int value, char *buffer, int radix);
char *ltoa(long value, char *buffer, int radix);
char *ultoa(unsigned long value, char *buffer, int radix);
char *strupr(char *s);
char *strlwr(char *s);
char *strrev(char *s);
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext);

#ifdef __cplusplus
}
#endif

/* Watcom/MSVC rotate intrinsics (32-bit). */
static inline unsigned long _lrotl(unsigned long v, int n) { n &= 31; return n ? ((v << n) | (v >> (32 - n))) & 0xFFFFFFFFul : v; }
static inline unsigned long _lrotr(unsigned long v, int n) { n &= 31; return n ? ((v >> n) | (v << (32 - n))) & 0xFFFFFFFFul : v; }

#define stricmp strcasecmp
#define strcmpi strcasecmp
#define _stricmp strcasecmp
#define strnicmp strncasecmp
#define _strnicmp strncasecmp
#define memicmp(a, b, n) strncasecmp((const char *)(a), (const char *)(b), (n))
#define _itoa itoa
#define _ltoa ltoa
#define _strupr strupr
#define _strlwr strlwr
#define _splitpath _splitpath
#define wsprintf sprintf
#define lstrcpy strcpy
#define lstrcat strcat
#define lstrlen strlen
#define lstrcmpi strcasecmp
#define ZeroMemory(p, n) memset((p), 0, (n))
#define CopyMemory(d, s, n) memcpy((d), (s), (n))
#define MoveMemory(d, s, n) memmove((d), (s), (n))
#define FillMemory(d, n, c) memset((d), (c), (n))


/* --- Windows and messages (win32emu_ui.cpp) ------------------------------ */

typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (CALLBACK *DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef struct tagWNDCLASS {
	UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance;
	HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName;
} WNDCLASS, *LPWNDCLASS;
typedef WNDCLASS WNDCLASSA;
#define MAKEINTRESOURCE(i) ((LPSTR)(ULONG_PTR)((WORD)(i)))
#define IDI_APPLICATION MAKEINTRESOURCE(32512)
#define IDC_ARROW MAKEINTRESOURCE(32512)

#define WM_NULL 0x0000
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_KEYFIRST 0x0100
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_KEYLAST 0x0108
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_MOUSEFIRST 0x0200
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MBUTTONDBLCLK 0x0209
#define WM_MOUSELAST 0x0209
#define WM_USER 0x0400
#define WA_INACTIVE 0
#define WA_ACTIVE 1
#define SC_SIZE 0xF000
#define SC_MOVE 0xF010
#define SC_MINIMIZE 0xF020
#define SC_MAXIMIZE 0xF030
#define SC_CLOSE 0xF060
#define SC_KEYMENU 0xF100
#define SC_SCREENSAVE 0xF140
#define MK_LBUTTON 0x0001
#define MK_RBUTTON 0x0002
#define MK_SHIFT 0x0004
#define MK_CONTROL 0x0008
#define MK_MBUTTON 0x0010
#define PM_NOREMOVE 0x0000
#define PM_REMOVE 0x0001
#define PM_NOYIELD 0x0002
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOW 5
#define SW_RESTORE 9
#define SW_SHOWMAXIMIZED 3
#define SW_MINIMIZE 6
#define CS_VREDRAW 0x0001
#define CS_HREDRAW 0x0002
#define CS_OWNDC 0x0020
#define WS_POPUP 0x80000000L
#define WS_VISIBLE 0x10000000L
#define WS_OVERLAPPEDWINDOW 0x00CF0000L
#define WS_EX_TOPMOST 0x00000008L
#define WS_EX_APPWINDOW 0x00040000L
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SEM_FAILCRITICALERRORS 0x0001
#define SEM_NOGPFAULTERRORBOX 0x0002
#define SEM_NOOPENFILEERRORBOX 0x8000
#define BLACK_BRUSH 4
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SELECT 0x29
#define VK_PRINT 0x2A
#define VK_EXECUTE 0x2B
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_HELP 0x2F
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SEPARATOR 0x6C
#define VK_SUBTRACT 0x6D
#define VK_DECIMAL 0x6E
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU 0xA4
#define VK_RMENU 0xA5

/* DDE handles (the DDE code itself is not in these builds). */
PORT_DECLARE_HANDLE(HSZ);
PORT_DECLARE_HANDLE(HCONV);
PORT_DECLARE_HANDLE(HDDEDATA);

/* --- Files (win32emu_file.cpp) ------------------------------------------- */

#define GENERIC_READ 0x80000000ul
#define GENERIC_WRITE 0x40000000ul
#define FILE_SHARE_READ 0x00000001
#define FILE_SHARE_WRITE 0x00000002
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define TRUNCATE_EXISTING 5
#define FILE_ATTRIBUTE_READONLY 0x00000001
#define FILE_ATTRIBUTE_HIDDEN 0x00000002
#define FILE_ATTRIBUTE_SYSTEM 0x00000004
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#define FILE_ATTRIBUTE_ARCHIVE 0x00000020
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#define FILE_ATTRIBUTE_TEMPORARY 0x00000100
#define FILE_FLAG_RANDOM_ACCESS 0x10000000
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_SIZE 0xFFFFFFFFul
#define ERROR_ACCESS_DENIED 5L
#define ERROR_INVALID_HANDLE 6L
#define ERROR_HANDLE_EOF 38L
typedef struct _WIN32_FIND_DATA {
	DWORD dwFileAttributes;
	FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
	CHAR cFileName[MAX_PATH];
	CHAR cAlternateFileName[14];
} WIN32_FIND_DATA, *LPWIN32_FIND_DATA, WIN32_FIND_DATAA;
typedef struct _BY_HANDLE_FILE_INFORMATION {
	DWORD dwFileAttributes;
	FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD dwVolumeSerialNumber, nFileSizeHigh, nFileSizeLow, nNumberOfLinks, nFileIndexHigh, nFileIndexLow;
} BY_HANDLE_FILE_INFORMATION, *LPBY_HANDLE_FILE_INFORMATION;

#ifdef __cplusplus
extern "C" {
#endif
ATOM    WINAPI RegisterClass(const WNDCLASS *wc);
HWND    WINAPI CreateWindowEx(DWORD ex_style, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param);
LRESULT WINAPI DefWindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
BOOL    WINAPI ShowWindow(HWND hwnd, int show);
BOOL    WINAPI UpdateWindow(HWND hwnd);
HWND    WINAPI SetFocus(HWND hwnd);
BOOL    WINAPI SetForegroundWindow(HWND hwnd);
HWND    WINAPI FindWindow(LPCSTR cls, LPCSTR title);
HICON   WINAPI LoadIcon(HINSTANCE instance, LPCSTR name);
HCURSOR WINAPI LoadCursor(HINSTANCE instance, LPCSTR name);
HGDIOBJ WINAPI GetStockObject(int object);
int     WINAPI GetSystemMetrics(int index);
UINT    WINAPI RegisterWindowMessage(LPCSTR name);
BOOL    WINAPI PeekMessage(LPMSG msg, HWND hwnd, UINT min, UINT max, UINT remove);
BOOL    WINAPI GetMessage(LPMSG msg, HWND hwnd, UINT min, UINT max);
BOOL    WINAPI TranslateMessage(const MSG *msg);
LRESULT WINAPI DispatchMessage(const MSG *msg);
BOOL    WINAPI PostMessage(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT WINAPI SendMessage(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);
void    WINAPI PostQuitMessage(int code);
INT_PTR WINAPI DialogBox(HINSTANCE instance, LPCSTR tmpl, HWND parent, DLGPROC proc);
void    WINAPI ExitProcess(UINT code);
UINT    WINAPI SetErrorMode(UINT mode);
DWORD   WINAPI GetVersion(void);
DWORD   WINAPI GetPriorityClass(HANDLE process);
DWORD   WINAPI GetModuleFileName(HMODULE module, LPSTR name, DWORD size);
void    WINAPI GetSystemTime(LPSYSTEMTIME time);
void    WINAPI GetLocalTime(LPSYSTEMTIME time);
BOOL    WINAPI GetVolumeInformation(LPCSTR root, LPSTR name, DWORD name_size, LPDWORD serial, LPDWORD max_component, LPDWORD flags, LPSTR fs_name, DWORD fs_size);

/* Serial ports: modem play is not part of these builds. */
#define SETDTR 5
#define CLRDTR 6
static inline BOOL SetCommBreak(HANDLE) { return FALSE; }
static inline BOOL ClearCommBreak(HANDLE) { return FALSE; }
static inline BOOL EscapeCommFunction(HANDLE, DWORD) { return FALSE; }

/* Keyboard translation, US layout. */
UINT    WINAPI MapVirtualKey(UINT code, UINT type);
int     WINAPI ToAscii(UINT vk, UINT scan, const BYTE *state, LPWORD out, UINT flags);
SHORT   WINAPI VkKeyScan(CHAR c);
BOOL    WINAPI GetKeyboardState(PBYTE state);

HANDLE  WINAPI CreateFile(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disposition, DWORD flags, HANDLE templ);
BOOL    WINAPI ReadFile(HANDLE file, LPVOID buffer, DWORD bytes, LPDWORD read, LPOVERLAPPED ov);
BOOL    WINAPI WriteFile(HANDLE file, LPCVOID buffer, DWORD bytes, LPDWORD written, LPOVERLAPPED ov);
DWORD   WINAPI SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method);
DWORD   WINAPI GetFileSize(HANDLE file, LPDWORD high);
BOOL    WINAPI GetFileTime(HANDLE file, LPFILETIME created, LPFILETIME accessed, LPFILETIME written);
BOOL    WINAPI SetFileTime(HANDLE file, const FILETIME *created, const FILETIME *accessed, const FILETIME *written);
BOOL    WINAPI GetFileInformationByHandle(HANDLE file, LPBY_HANDLE_FILE_INFORMATION info);
BOOL    WINAPI DeleteFile(LPCSTR name);
HANDLE  WINAPI FindFirstFile(LPCSTR pattern, LPWIN32_FIND_DATA data);
BOOL    WINAPI FindNextFile(HANDLE find, LPWIN32_FIND_DATA data);
BOOL    WINAPI FindClose(HANDLE find);
BOOL    WINAPI FileTimeToDosDateTime(const FILETIME *ft, LPWORD date, LPWORD time);
BOOL    WINAPI DosDateTimeToFileTime(WORD date, WORD time, LPFILETIME ft);
#ifdef __cplusplus
}
#endif
#define RegisterClassA RegisterClass

#define PORT_WIN32EMU_INCLUDED 1

#endif
