/*
 * win32emu_file.cpp - Win32 file handles over POSIX (PORT_SDL2 builds).
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Existing files are found case-insensitively (Platform_Resolve_Path), since
 * the game asks for names like "REDALERT.MIX". New files are created with the
 * name as given, in the directory found the same way.
 */
#include <windows.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "platform.h"

namespace {

enum { FILE_MAGIC = 0x46494C45, FIND_MAGIC = 0x46494E44 };

struct EmuFile { unsigned magic; int fd; };
struct EmuFind { unsigned magic; DIR *dir; char directory[1024]; char pattern[260]; };

EmuFile *As_File(HANDLE h)
{
	EmuFile *f = (EmuFile *)h;
	return (h && h != INVALID_HANDLE_VALUE && f->magic == FILE_MAGIC) ? f : 0;
}

/* Unix time <-> FILETIME (100 ns ticks since 1601). */
const unsigned long long EPOCH_DIFF = 116444736000000000ull;
FILETIME To_FileTime(time_t t)
{
	unsigned long long v = (unsigned long long)t * 10000000ull + EPOCH_DIFF;
	FILETIME ft;
	ft.dwLowDateTime = (DWORD)v;
	ft.dwHighDateTime = (DWORD)(v >> 32);
	return ft;
}
time_t From_FileTime(const FILETIME &ft)
{
	unsigned long long v = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
	return v < EPOCH_DIFF ? 0 : (time_t)((v - EPOCH_DIFF) / 10000000ull);
}

/* Path for a file that may not exist yet: resolve the directory part. */
bool New_File_Path(const char *name, char *out, size_t size)
{
	const char *slash = 0;
	for (const char *q = name; *q; q++) if (*q == '/' || *q == '\\') slash = q;
	if (!slash) {
		if (strlen(name) >= size) return false;
		strcpy(out, name);
		return true;
	}
	char dir[1024], real[1024];
	size_t n = (size_t)(slash - name);
	if (n >= sizeof(dir)) return false;
	memcpy(dir, name, n);
	dir[n] = 0;
	if (!n) strcpy(real, "");
	else if (!Platform_Resolve_Path(dir, real, sizeof(real))) return false;
	if ((size_t)snprintf(out, size, "%s/%s", real, slash + 1) >= size) return false;
	return true;
}

void Fill_Find_Data(const char *directory, const char *name, LPWIN32_FIND_DATA data)
{
	char full[1400];
	snprintf(full, sizeof(full), "%s/%s", directory, name);
	struct stat st;
	memset(data, 0, sizeof(*data));
	if (stat(full, &st) == 0) {
		data->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
		data->nFileSizeLow = (DWORD)st.st_size;
		data->ftLastWriteTime = data->ftCreationTime = data->ftLastAccessTime = To_FileTime(st.st_mtime);
	}
	strncpy(data->cFileName, name, sizeof(data->cFileName) - 1);
}

bool Find_Next(EmuFind *f, LPWIN32_FIND_DATA data)
{
	struct dirent *d;
	while ((d = readdir(f->dir)) != 0) {
		if (fnmatch(f->pattern, d->d_name, FNM_CASEFOLD) == 0) {
			Fill_Find_Data(f->directory, d->d_name, data);
			return true;
		}
	}
	return false;
}

}	// namespace

/* Called by CloseHandle (win32emu.cpp) for handles made here. */
bool Emu_Close_Handle(HANDLE h)
{
	EmuFile *f = As_File(h);
	if (f) {
		close(f->fd);
		f->magic = 0;
		delete f;
		return true;
	}
	EmuFind *fd = (EmuFind *)h;
	if (h && h != INVALID_HANDLE_VALUE && fd->magic == FIND_MAGIC) {
		closedir(fd->dir);
		fd->magic = 0;
		delete fd;
		return true;
	}
	return false;
}

HANDLE WINAPI CreateFile(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD, HANDLE)
{
	if (!name || !*name) { SetLastError(ERROR_FILE_NOT_FOUND); return INVALID_HANDLE_VALUE; }
	char path[1400];
	bool exists = Platform_Resolve_Path(name, path, sizeof(path)) != 0;

	int flags = 0;
	if ((access & GENERIC_READ) && (access & GENERIC_WRITE)) flags = O_RDWR;
	else if (access & GENERIC_WRITE) flags = O_WRONLY;
	else flags = O_RDONLY;

	switch (disposition) {
		case CREATE_NEW:
			if (exists) { SetLastError(80 /* ERROR_FILE_EXISTS */); return INVALID_HANDLE_VALUE; }
			flags |= O_CREAT | O_EXCL;
			break;
		case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
		case OPEN_ALWAYS: flags |= O_CREAT; break;
		case TRUNCATE_EXISTING:
			if (!exists) { SetLastError(ERROR_FILE_NOT_FOUND); return INVALID_HANDLE_VALUE; }
			flags |= O_TRUNC;
			break;
		default:	// OPEN_EXISTING
			if (!exists) { SetLastError(ERROR_FILE_NOT_FOUND); return INVALID_HANDLE_VALUE; }
			break;
	}
	if (!exists && !New_File_Path(name, path, sizeof(path))) {
		SetLastError(3 /* ERROR_PATH_NOT_FOUND */);
		return INVALID_HANDLE_VALUE;
	}
	int fd = open(path, flags, 0644);
	if (fd < 0) {
		SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_ACCESS_DENIED);
		return INVALID_HANDLE_VALUE;
	}
	EmuFile *f = new EmuFile;
	f->magic = FILE_MAGIC;
	f->fd = fd;
	SetLastError(0);
	return (HANDLE)f;
}

BOOL WINAPI ReadFile(HANDLE file, LPVOID buffer, DWORD bytes, LPDWORD read_bytes, LPOVERLAPPED)
{
	EmuFile *f = As_File(file);
	if (read_bytes) *read_bytes = 0;
	if (!f) { SetLastError(ERROR_INVALID_HANDLE); return FALSE; }
	DWORD total = 0;
	while (total < bytes) {
		ssize_t n = read(f->fd, (char *)buffer + total, bytes - total);
		if (n < 0) { if (errno == EINTR) continue; return FALSE; }
		if (n == 0) break;
		total += (DWORD)n;
	}
	if (read_bytes) *read_bytes = total;
	return TRUE;
}

BOOL WINAPI WriteFile(HANDLE file, LPCVOID buffer, DWORD bytes, LPDWORD written, LPOVERLAPPED)
{
	EmuFile *f = As_File(file);
	if (written) *written = 0;
	if (!f) { SetLastError(ERROR_INVALID_HANDLE); return FALSE; }
	DWORD total = 0;
	while (total < bytes) {
		ssize_t n = write(f->fd, (const char *)buffer + total, bytes - total);
		if (n < 0) { if (errno == EINTR) continue; return FALSE; }
		total += (DWORD)n;
	}
	if (written) *written = total;
	return TRUE;
}

DWORD WINAPI SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method)
{
	EmuFile *f = As_File(file);
	if (!f) { SetLastError(ERROR_INVALID_HANDLE); return INVALID_FILE_SIZE; }
	int whence = method == FILE_CURRENT ? SEEK_CUR : (method == FILE_END ? SEEK_END : SEEK_SET);
	off_t pos = lseek(f->fd, (off_t)distance, whence);
	if (high) *high = 0;
	if (pos < 0) return INVALID_FILE_SIZE;
	return (DWORD)pos;
}

DWORD WINAPI GetFileSize(HANDLE file, LPDWORD high)
{
	EmuFile *f = As_File(file);
	if (high) *high = 0;
	struct stat st;
	if (!f || fstat(f->fd, &st) != 0) return INVALID_FILE_SIZE;
	return (DWORD)st.st_size;
}

BOOL WINAPI GetFileTime(HANDLE file, LPFILETIME created, LPFILETIME accessed, LPFILETIME written)
{
	EmuFile *f = As_File(file);
	struct stat st;
	if (!f || fstat(f->fd, &st) != 0) return FALSE;
	FILETIME ft = To_FileTime(st.st_mtime);
	if (created) *created = ft;
	if (accessed) *accessed = ft;
	if (written) *written = ft;
	return TRUE;
}

BOOL WINAPI SetFileTime(HANDLE file, const FILETIME *, const FILETIME *, const FILETIME *written)
{
	EmuFile *f = As_File(file);
	if (!f) return FALSE;
	if (!written) return TRUE;
#ifdef __EMSCRIPTEN__
	return TRUE;	// the browser's file system keeps no settable times
#else
	struct timeval tv[2];
	tv[0].tv_sec = tv[1].tv_sec = From_FileTime(*written);
	tv[0].tv_usec = tv[1].tv_usec = 0;
	return futimes(f->fd, tv) == 0;
#endif
}

BOOL WINAPI GetFileInformationByHandle(HANDLE file, LPBY_HANDLE_FILE_INFORMATION info)
{
	EmuFile *f = As_File(file);
	struct stat st;
	if (!f || !info || fstat(f->fd, &st) != 0) return FALSE;
	memset(info, 0, sizeof(*info));
	info->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
	info->ftCreationTime = info->ftLastAccessTime = info->ftLastWriteTime = To_FileTime(st.st_mtime);
	info->nFileSizeLow = (DWORD)st.st_size;
	info->nNumberOfLinks = 1;
	return TRUE;
}

BOOL WINAPI DeleteFile(LPCSTR name)
{
	char path[1400];
	if (!name || !Platform_Resolve_Path(name, path, sizeof(path))) return FALSE;
	return unlink(path) == 0;
}

HANDLE WINAPI FindFirstFile(LPCSTR pattern, LPWIN32_FIND_DATA data)
{
	if (!pattern || !data) return INVALID_HANDLE_VALUE;
	EmuFind *f = new EmuFind;
	f->magic = FIND_MAGIC;
	const char *slash = 0;
	for (const char *q = pattern; *q; q++) if (*q == '/' || *q == '\\') slash = q;
	if (slash) {
		char dir[1024];
		size_t n = (size_t)(slash - pattern);
		if (n >= sizeof(dir)) n = sizeof(dir) - 1;
		memcpy(dir, pattern, n);
		dir[n] = 0;
		if (!Platform_Resolve_Path(dir, f->directory, sizeof(f->directory))) { delete f; return INVALID_HANDLE_VALUE; }
		strncpy(f->pattern, slash + 1, sizeof(f->pattern) - 1);
	} else {
		strcpy(f->directory, ".");
		strncpy(f->pattern, pattern, sizeof(f->pattern) - 1);
	}
	f->pattern[sizeof(f->pattern) - 1] = 0;
	if (!strcmp(f->pattern, "*.*")) strcpy(f->pattern, "*");
	f->dir = opendir(f->directory);
	if (!f->dir || !Find_Next(f, data)) {
		if (f->dir) closedir(f->dir);
		delete f;
		SetLastError(ERROR_FILE_NOT_FOUND);
		return INVALID_HANDLE_VALUE;
	}
	return (HANDLE)f;
}

BOOL WINAPI FindNextFile(HANDLE find, LPWIN32_FIND_DATA data)
{
	EmuFind *f = (EmuFind *)find;
	if (!find || find == INVALID_HANDLE_VALUE || f->magic != FIND_MAGIC) return FALSE;
	if (Find_Next(f, data)) return TRUE;
	SetLastError(ERROR_NO_MORE_ITEMS);
	return FALSE;
}

BOOL WINAPI FindClose(HANDLE find) { return Emu_Close_Handle(find); }

BOOL WINAPI FileTimeToDosDateTime(const FILETIME *ft, LPWORD date, LPWORD dtime)
{
	if (!ft) return FALSE;
	time_t t = From_FileTime(*ft);
	struct tm tmv;
	localtime_r(&t, &tmv);
	if (date) *date = (WORD)(((tmv.tm_year - 80) << 9) | ((tmv.tm_mon + 1) << 5) | tmv.tm_mday);
	if (dtime) *dtime = (WORD)((tmv.tm_hour << 11) | (tmv.tm_min << 5) | (tmv.tm_sec / 2));
	return TRUE;
}

BOOL WINAPI DosDateTimeToFileTime(WORD date, WORD dtime, LPFILETIME ft)
{
	if (!ft) return FALSE;
	struct tm tmv;
	memset(&tmv, 0, sizeof(tmv));
	tmv.tm_year = ((date >> 9) & 0x7F) + 80;
	tmv.tm_mon = ((date >> 5) & 0x0F) - 1;
	tmv.tm_mday = date & 0x1F;
	tmv.tm_hour = (dtime >> 11) & 0x1F;
	tmv.tm_min = (dtime >> 5) & 0x3F;
	tmv.tm_sec = (dtime & 0x1F) * 2;
	tmv.tm_isdst = -1;
	*ft = To_FileTime(mktime(&tmv));
	return TRUE;
}
