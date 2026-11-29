/* io.h - DOS/Windows low-level file I/O over POSIX (PORT_SDL2 builds).
 * Part of a modified version of the GPL v3 Westwood/EA source release. */
#ifndef PORT_WIN32EMU_IO_H
#define PORT_WIN32EMU_IO_H
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdint.h>
#include <time.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef O_TEXT
#define O_TEXT 0
#endif
#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_SUBDIR 0x10
#define _A_ARCH   0x20
struct _finddata_t {
	unsigned attrib;
	time_t time_create, time_access, time_write;
	unsigned long size;
	char name[260];
};
#ifdef __cplusplus
extern "C" {
#endif
intptr_t _findfirst(const char *pattern, struct _finddata_t *data);
int _findnext(intptr_t handle, struct _finddata_t *data);
int _findclose(intptr_t handle);
long filelength(int fd);
#ifdef __cplusplus
}
#endif
#define _filelength filelength
#define _open open
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _access access
#endif
