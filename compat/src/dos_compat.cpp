/*
 * dos_compat.cpp - Watcom DOS-style file calls implemented with the Win32 CRT.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include <dos.h>
#include <direct.h>
#include <io.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

static intptr_t &find_handle(struct find_t *buffer)
{
	return *reinterpret_cast<intptr_t *>(buffer->reserved);
}

static void fill(struct find_t *buffer, const struct _finddata_t &data)
{
	buffer->attrib = (char)data.attrib;
	buffer->size = data.size;
	strncpy(buffer->name, data.name, sizeof(buffer->name) - 1);
	buffer->name[sizeof(buffer->name) - 1] = 0;
	/* Convert the time stamp to packed DOS date/time. */
	struct tm *t = localtime(&data.time_write);
	if (t) {
		buffer->wr_time = (unsigned short)((t->tm_hour << 11) | (t->tm_min << 5) | (t->tm_sec / 2));
		buffer->wr_date = (unsigned short)(((t->tm_year - 80) << 9) | ((t->tm_mon + 1) << 5) | t->tm_mday);
	} else {
		buffer->wr_time = buffer->wr_date = 0;
	}
}

/* DOS semantics: plain files are always returned; hidden, system and
 * directory entries only when asked for. */
static bool wanted(unsigned attributes, unsigned attrib)
{
	unsigned special = attrib & (_A_HIDDEN | _A_SYSTEM | _A_SUBDIR);
	return (special & ~attributes) == 0;
}

extern "C" unsigned _dos_findnext(struct find_t *buffer)
{
	struct _finddata_t data;
	unsigned attributes = (unsigned char)buffer->reserved[sizeof(intptr_t)];
	while (_findnext(find_handle(buffer), &data) == 0) {
		if (wanted(attributes, data.attrib)) {
			fill(buffer, data);
			return 0;
		}
	}
	return 18;	/* DOS "no more files" */
}

extern "C" unsigned _dos_findfirst(const char *path, unsigned attributes, struct find_t *buffer)
{
	struct _finddata_t data;
	memset(buffer, 0, sizeof(*buffer));
	intptr_t h = _findfirst(path, &data);
	if (h == -1) return 2;	/* DOS "file not found" */
	find_handle(buffer) = h;
	buffer->reserved[sizeof(intptr_t)] = (char)attributes;
	if (wanted(attributes, data.attrib)) {
		fill(buffer, data);
		return 0;
	}
	return _dos_findnext(buffer);
}

extern "C" unsigned _dos_findclose(struct find_t *buffer)
{
	intptr_t &h = find_handle(buffer);
	if (h && h != -1) _findclose(h);
	h = 0;
	return 0;
}

extern "C" void _dos_getdrive(unsigned *drive)
{
	*drive = (unsigned)_getdrive();	/* 1 = A: */
}

extern "C" void _dos_setdrive(unsigned drive, unsigned *total)
{
	_chdrive((int)drive);
	if (total) *total = 26;
}

extern "C" unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *diskspace)
{
	return _getdiskfree(drive, diskspace);
}
