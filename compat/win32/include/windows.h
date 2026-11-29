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

#ifndef __cdecl
#define __cdecl __attribute__((cdecl))
#endif
#ifndef __stdcall
#define __stdcall __attribute__((stdcall))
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

#define PORT_WIN32EMU_INCLUDED 1

#endif
