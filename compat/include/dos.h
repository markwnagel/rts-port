/*
 * dos.h - Watcom's <dos.h> additions on top of the MinGW header.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * Only the calls the Win32 build reaches are provided (see dos_compat.cpp).
 */
#ifndef PORT_COMPAT_DOS_H
#define PORT_COMPAT_DOS_H

#ifndef PORT_SDL2
#include_next <dos.h>
#endif
#include <io.h>

#ifndef _A_NORMAL
#define _A_NORMAL 0x00
#endif
#ifndef _A_RDONLY
#define _A_RDONLY 0x01
#endif
#ifndef _A_HIDDEN
#define _A_HIDDEN 0x02
#endif
#ifndef _A_SYSTEM
#define _A_SYSTEM 0x04
#endif
#ifndef _A_VOLID
#define _A_VOLID  0x08
#endif
#ifndef _A_SUBDIR
#define _A_SUBDIR 0x10
#endif
#ifndef _A_ARCH
#define _A_ARCH   0x20
#endif

/* Return codes for a DOS critical-error (_harderr) handler. */
#define _HARDERR_IGNORE 0
#define _HARDERR_RETRY  1
#define _HARDERR_ABORT  2
#define _HARDERR_FAIL   3

#ifdef __cplusplus
extern "C" {
#endif

/* Watcom's Win32 find_t. 'reserved' holds the _findfirst handle. */
struct find_t {
	char           reserved[21];
	char           attrib;
	unsigned short wr_time;
	unsigned short wr_date;
	unsigned long  size;
	char           name[260];
};

/* struct diskfree_t comes from MinGW <dos.h>, with the same fields. */

unsigned _dos_findfirst(const char *path, unsigned attributes, struct find_t *buffer);
unsigned _dos_findnext(struct find_t *buffer);
unsigned _dos_findclose(struct find_t *buffer);
void     _dos_getdrive(unsigned *drive);
void     _dos_setdrive(unsigned drive, unsigned *total);
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *diskspace);

#ifdef __cplusplus
}
#endif

#endif
