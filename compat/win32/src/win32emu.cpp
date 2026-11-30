/*
 * win32emu.cpp - emulated Windows API functions (PORT_SDL2 builds).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <windows.h>
#include <mmsystem.h>
#include <io.h>
#include <direct.h>
#include <dirent.h>
#include <fnmatch.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#ifndef PORT_WEB
#include "port_sdl.h"
#endif
#include "platform.h"

/* --- Time ----------------------------------------------------------------- */

DWORD WINAPI GetTickCount(void) { return (DWORD)Platform_Ticks_Ms(); }
DWORD WINAPI timeGetTime(void) { return (DWORD)Platform_Ticks_Ms(); }
void WINAPI Sleep(DWORD ms) { Platform_Sleep(ms); }
MMRESULT WINAPI timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
MMRESULT WINAPI timeEndPeriod(UINT) { return TIMERR_NOERROR; }
MMRESULT WINAPI timeGetDevCaps(LPTIMECAPS caps, UINT)
{
	if (caps) { caps->wPeriodMin = 1; caps->wPeriodMax = 1000000; }
	return TIMERR_NOERROR;
}

/*
 * timeSetEvent: Win32 ran the callback on a timer thread. There are no
 * threads in the browser, so callbacks run from Platform_Pump(), catching up
 * on missed periods (at most a few at a time).
 */
namespace {
struct EmuTimer {
	UINT id;
	UINT delay;
	unsigned long due;
	LPTIMECALLBACK callback;
	DWORD_PTR user;
	bool periodic;
};
enum { MAX_TIMERS = 16 };
EmuTimer Timers[MAX_TIMERS];
UINT NextTimerId = 1;
bool InTimers;

void Run_Timers(void)
{
	if (InTimers) return;
	InTimers = true;
	unsigned long now = Platform_Ticks_Ms();
	for (int i = 0; i < MAX_TIMERS; i++) {
		int catch_up = 0;
		while (Timers[i].id && (long)(now - Timers[i].due) >= 0 && catch_up++ < 4) {
			EmuTimer t = Timers[i];
			if (t.periodic) {
				Timers[i].due += t.delay ? t.delay : 1;
			} else {
				Timers[i].id = 0;
			}
			t.callback(t.id, 0, t.user, 0, 0);
		}
		if (Timers[i].id && (long)(now - Timers[i].due) >= 0) Timers[i].due = now;	// fell far behind
	}
	InTimers = false;
}
}

MMRESULT WINAPI timeSetEvent(UINT delay, UINT, LPTIMECALLBACK callback, DWORD_PTR user, UINT flags)
{
	if (!callback) return 0;
	for (int i = 0; i < MAX_TIMERS; i++) {
		if (!Timers[i].id) {
			EmuTimer &t = Timers[i];
			t.id = NextTimerId++;
			t.delay = delay;
			t.due = Platform_Ticks_Ms() + delay;
			t.callback = callback;
			t.user = user;
			t.periodic = (flags & TIME_PERIODIC) != 0;
			Platform_Set_Pump_Hook(Run_Timers);
			return t.id;
		}
	}
	return 0;
}

MMRESULT WINAPI timeKillEvent(UINT id)
{
	for (int i = 0; i < MAX_TIMERS; i++) {
		if (Timers[i].id == id) { Timers[i].id = 0; return TIMERR_NOERROR; }
	}
	return TIMERR_NOCANDO;
}

/* --- Process, threads, errors --------------------------------------------- */

static DWORD LastError;
DWORD WINAPI GetLastError(void) { return LastError; }
void WINAPI SetLastError(DWORD error) { LastError = error; }
void WINAPI OutputDebugString(LPCSTR text) { if (text && getenv("PORT_DEBUG")) fputs(text, stderr); }

int WINAPI MessageBox(HWND, LPCSTR text, LPCSTR caption, UINT type)
{
	Platform_Message_Box(caption, text);
	return (type & MB_YESNO) ? IDYES : IDOK;
}

void WINAPI GlobalMemoryStatus(LPMEMORYSTATUS status)
{
	if (!status) return;
	memset(status, 0, sizeof(*status));
	status->dwLength = sizeof(*status);
	status->dwTotalPhys = status->dwAvailPhys = 256ul << 20;
	status->dwTotalVirtual = status->dwAvailVirtual = 1024ul << 20;
	status->dwTotalPageFile = status->dwAvailPageFile = 256ul << 20;
}

HANDLE WINAPI GetCurrentProcess(void) { return (HANDLE)(LONG_PTR)-1; }
HANDLE WINAPI GetCurrentThread(void) { return (HANDLE)(LONG_PTR)-2; }
DWORD WINAPI GetCurrentThreadId(void) { return 1; }
BOOL WINAPI SetThreadPriority(HANDLE, int) { return TRUE; }
BOOL WINAPI SetPriorityClass(HANDLE, DWORD) { return TRUE; }
bool Emu_Close_Handle(HANDLE h);	// win32emu_file.cpp
BOOL WINAPI CloseHandle(HANDLE h) { Emu_Close_Handle(h); return TRUE; }
BOOL WINAPI DuplicateHandle(HANDLE, HANDLE src, HANDLE, LPHANDLE dst, DWORD, BOOL, DWORD) { if (dst) *dst = src; return TRUE; }
UINT WINAPI GetDriveType(LPCSTR root)
{
	if (root && (root[0] == 'c' || root[0] == 'C')) return DRIVE_FIXED;
	return DRIVE_NO_ROOT_DIR;
}
DWORD WINAPI GetLogicalDrives(void) { return 1u << 2; }	// C: only
BOOL WINAPI ResetEvent(HANDLE) { return TRUE; }
BOOL WINAPI SetEvent(HANDLE) { return TRUE; }

/* Critical sections guard state shared with the audio callback. */
#ifndef PORT_WEB
void WINAPI InitializeCriticalSection(LPCRITICAL_SECTION cs) { cs->impl = SDL_CreateMutex(); }
void WINAPI DeleteCriticalSection(LPCRITICAL_SECTION cs) { if (cs->impl) SDL_DestroyMutex((SDL_mutex *)cs->impl); cs->impl = 0; }
void WINAPI EnterCriticalSection(LPCRITICAL_SECTION cs) { if (cs->impl) SDL_LockMutex((SDL_mutex *)cs->impl); }
void WINAPI LeaveCriticalSection(LPCRITICAL_SECTION cs) { if (cs->impl) SDL_UnlockMutex((SDL_mutex *)cs->impl); }
#else	/* the browser build is single-threaded */
void WINAPI InitializeCriticalSection(LPCRITICAL_SECTION cs) { cs->impl = 0; }
void WINAPI DeleteCriticalSection(LPCRITICAL_SECTION) {}
void WINAPI EnterCriticalSection(LPCRITICAL_SECTION) {}
void WINAPI LeaveCriticalSection(LPCRITICAL_SECTION) {}
#endif

/* --- Registry ------------------------------------------------------------- */

LONG WINAPI RegOpenKeyEx(HKEY, LPCSTR, DWORD, REGSAM, PHKEY result) { if (result) *result = 0; return ERROR_FILE_NOT_FOUND; }
LONG WINAPI RegCreateKeyEx(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY result, LPDWORD)
{
	if (result) *result = 0;
	return ERROR_FILE_NOT_FOUND;
}
LONG WINAPI RegQueryValueEx(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD) { return ERROR_FILE_NOT_FOUND; }
LONG WINAPI RegSetValueEx(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD) { return ERROR_SUCCESS; }
LONG WINAPI RegEnumKeyEx(HKEY, DWORD, LPSTR, LPDWORD, LPDWORD, LPSTR, LPDWORD, LPFILETIME) { return ERROR_NO_MORE_ITEMS; }
LONG WINAPI RegQueryInfoKey(HKEY, LPSTR, LPDWORD, LPDWORD, LPDWORD subkeys, LPDWORD, LPDWORD, LPDWORD values, LPDWORD, LPDWORD, LPDWORD, LPFILETIME)
{
	if (subkeys) *subkeys = 0;
	if (values) *values = 0;
	return ERROR_SUCCESS;
}
LONG WINAPI RegCloseKey(HKEY) { return ERROR_SUCCESS; }

/* --- Mouse and keyboard state --------------------------------------------- */

BOOL WINAPI GetCursorPos(LPPOINT point)
{
	if (!point) return FALSE;
	int x, y;
	Platform_Get_Mouse(&x, &y);
	point->x = x;
	point->y = y;
	return TRUE;
}
BOOL WINAPI SetCursorPos(int, int) { return TRUE; }
BOOL WINAPI ClipCursor(const RECT *) { return TRUE; }
HCURSOR WINAPI SetCursor(HCURSOR) { return 0; }
int WINAPI ShowCursor(BOOL show) { Platform_Show_Cursor(show); return show ? 0 : -1; }

static int Mouse_VK_Down(int vk)
{
	int b = Platform_Mouse_Buttons();
	switch (vk) {
		case 0x01: return (b & PLATFORM_MOUSE_LEFT) != 0;	// VK_LBUTTON
		case 0x02: return (b & PLATFORM_MOUSE_RIGHT) != 0;	// VK_RBUTTON
		case 0x04: return (b & PLATFORM_MOUSE_MIDDLE) != 0;	// VK_MBUTTON
		default: return Platform_Key_Down(vk);
	}
}
SHORT WINAPI GetAsyncKeyState(int vk) { return Mouse_VK_Down(vk) ? (SHORT)0x8000 : 0; }
SHORT WINAPI GetKeyState(int vk) { return Mouse_VK_Down(vk) ? (SHORT)0x8000 : 0; }

/* --- DOS/Watcom C library extras ------------------------------------------ */

static char *Format_Unsigned(unsigned long v, char *buffer, int radix, bool negative)
{
	char tmp[40];
	int n = 0;
	if (radix < 2 || radix > 36) radix = 10;
	do { int d = (int)(v % radix); tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= radix; } while (v);
	char *p = buffer;
	if (negative) *p++ = '-';
	while (n) *p++ = tmp[--n];
	*p = 0;
	return buffer;
}
char *ltoa(long value, char *buffer, int radix)
{
	if (radix == 10 && value < 0) return Format_Unsigned(0ul - (unsigned long)value, buffer, radix, true);
	return Format_Unsigned((unsigned long)value, buffer, radix, false);
}
char *itoa(int value, char *buffer, int radix)
{
	if (radix != 10) return Format_Unsigned((unsigned int)value, buffer, radix, false);
	return ltoa(value, buffer, radix);
}
char *ultoa(unsigned long value, char *buffer, int radix) { return Format_Unsigned(value, buffer, radix, false); }
char *strupr(char *s) { for (char *p = s; p && *p; p++) *p = (char)toupper((unsigned char)*p); return s; }
char *strlwr(char *s) { for (char *p = s; p && *p; p++) *p = (char)tolower((unsigned char)*p); return s; }
char *strrev(char *s)
{
	if (!s) return s;
	for (size_t i = 0, j = strlen(s); i + 1 < j; i++, j--) { char t = s[i]; s[i] = s[j - 1]; s[j - 1] = t; }
	return s;
}

void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
	const char *p = path;
	if (drive) drive[0] = 0;
	if (p[0] && p[1] == ':') { if (drive) { drive[0] = p[0]; drive[1] = ':'; drive[2] = 0; } p += 2; }
	const char *slash = 0;
	for (const char *q = p; *q; q++) if (*q == '/' || *q == '\\') slash = q;
	const char *name = slash ? slash + 1 : p;
	if (dir) { size_t n = (size_t)(name - p); memcpy(dir, p, n); dir[n] = 0; }
	const char *dot = strrchr(name, '.');
	if (!dot) dot = name + strlen(name);
	if (fname) { size_t n = (size_t)(dot - name); memcpy(fname, name, n); fname[n] = 0; }
	if (ext) strcpy(ext, dot);
}

void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext)
{
	path[0] = 0;
	if (drive && *drive) strcat(path, drive);
	if (dir && *dir) {
		strcat(path, dir);
		char last = dir[strlen(dir) - 1];
		if (last != '/' && last != '\\') strcat(path, "/");
	}
	if (fname) strcat(path, fname);
	if (ext && *ext) { if (*ext != '.') strcat(path, "."); strcat(path, ext); }
}

/* --- io.h / direct.h ------------------------------------------------------ */

long filelength(int fd)
{
	struct stat st;
	return fstat(fd, &st) == 0 ? (long)st.st_size : -1;
}

int _getdrive(void) { return 3; }
int _chdrive(int) { return 0; }
unsigned _getdiskfree(unsigned, struct _diskfree_t *info)
{
	/* Report plenty of space: the game refuses to save on a "full disk". */
	info->total_clusters = 0x10000;
	info->avail_clusters = 0x8000;
	info->sectors_per_cluster = 64;
	info->bytes_per_sector = 512;
	return 0;
}

/* _findfirst/_findnext: one directory scan, matched case-insensitively. */
namespace {
struct FindState {
	DIR *dir;
	char directory[1024];
	char pattern[260];
};
}

static int Find_Next(FindState *st, struct _finddata_t *data)
{
	struct dirent *d;
	while ((d = readdir(st->dir)) != 0) {
		if (fnmatch(st->pattern, d->d_name, FNM_CASEFOLD) != 0) continue;
		char full[1400];
		snprintf(full, sizeof(full), "%s/%s", st->directory, d->d_name);
		struct stat sb;
		if (stat(full, &sb) != 0) continue;
		memset(data, 0, sizeof(*data));
		data->attrib = S_ISDIR(sb.st_mode) ? _A_SUBDIR : _A_NORMAL;
		data->time_write = sb.st_mtime;
		data->size = (unsigned long)sb.st_size;
		strncpy(data->name, d->d_name, sizeof(data->name) - 1);
		return 0;
	}
	return -1;
}

intptr_t _findfirst(const char *pattern, struct _finddata_t *data)
{
	FindState *st = new FindState;
	const char *slash = 0;
	for (const char *q = pattern; *q; q++) if (*q == '/' || *q == '\\') slash = q;
	if (slash) {
		char dir[1024];
		size_t n = (size_t)(slash - pattern);
		if (n >= sizeof(dir)) n = sizeof(dir) - 1;
		memcpy(dir, pattern, n);
		dir[n] = 0;
		if (!Platform_Resolve_Path(dir, st->directory, sizeof(st->directory))) { delete st; return -1; }
		strncpy(st->pattern, slash + 1, sizeof(st->pattern) - 1);
	} else {
		strcpy(st->directory, ".");
		strncpy(st->pattern, pattern, sizeof(st->pattern) - 1);
	}
	st->pattern[sizeof(st->pattern) - 1] = 0;
	if (!strcmp(st->pattern, "*.*")) strcpy(st->pattern, "*");
	st->dir = opendir(st->directory);
	if (!st->dir || Find_Next(st, data) != 0) {
		if (st->dir) closedir(st->dir);
		delete st;
		return -1;
	}
	return (intptr_t)st;
}

int _findnext(intptr_t handle, struct _finddata_t *data)
{
	if (handle == -1 || !handle) return -1;
	return Find_Next((FindState *)handle, data);
}

int _findclose(intptr_t handle)
{
	if (handle == -1 || !handle) return -1;
	FindState *st = (FindState *)handle;
	closedir(st->dir);
	delete st;
	return 0;
}
