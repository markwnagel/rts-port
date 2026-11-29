/* direct.h - drive and directory calls (PORT_SDL2 builds). There are no drive
 * letters: the current drive is always 3 (C:).
 * Part of a modified version of the GPL v3 Westwood/EA source release. */
#ifndef PORT_WIN32EMU_DIRECT_H
#define PORT_WIN32EMU_DIRECT_H
#include <unistd.h>
#include <sys/stat.h>
struct _diskfree_t { unsigned total_clusters, avail_clusters, sectors_per_cluster, bytes_per_sector; };
#define diskfree_t _diskfree_t
#ifdef __cplusplus
extern "C" {
#endif
int _getdrive(void);
int _chdrive(int drive);
unsigned _getdiskfree(unsigned drive, struct _diskfree_t *info);
#ifdef __cplusplus
}
#endif
#define _getcwd getcwd
#define _chdir chdir
#endif
