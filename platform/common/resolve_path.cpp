/*
 * resolve_path.cpp - Platform_Resolve_Path, shared by the platform backends.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 */
#include "platform.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

#if !defined(_WIN32)
#include <dirent.h>
#include <sys/stat.h>
#endif

extern "C" int Platform_Resolve_Path(const char *name, char *out, int out_size)
{
	if (!name || !out || out_size <= 0) return 0;
#if defined(_WIN32)
	/* Windows file systems are already case-insensitive. */
	if ((int)strlen(name) >= out_size) return 0;
	strcpy(out, name);
	FILE *f = fopen(out, "rb");
	if (!f) return 0;
	fclose(f);
	return 1;
#else
	/* Walk the path one component at a time, matching names without case. */
	char path[4096];
	const char *p = name;
	if (*p == '/' || *p == '\\') {
		strcpy(path, "/");
		while (*p == '/' || *p == '\\') p++;
	} else {
		strcpy(path, ".");
	}
	while (*p) {
		char part[256];
		int n = 0;
		while (*p && *p != '/' && *p != '\\' && n < (int)sizeof(part) - 1) part[n++] = *p++;
		part[n] = 0;
		while (*p == '/' || *p == '\\') p++;
		if (!n || !strcmp(part, ".")) continue;

		char found[256] = "";
		DIR *dir = opendir(path);
		if (dir) {
			struct dirent *d;
			while ((d = readdir(dir)) != 0) {
				if (!strcmp(d->d_name, part)) { strcpy(found, d->d_name); break; }
				if (!found[0] && !strcasecmp(d->d_name, part)) strcpy(found, d->d_name);
			}
			closedir(dir);
		}
		if (!found[0]) return 0;
		size_t len = strlen(path);
		if (len + 1 + strlen(found) + 1 > sizeof(path)) return 0;
		if (path[len - 1] != '/') strcat(path, "/");
		strcat(path, found);
	}
	const char *result = (path[0] == '.' && path[1] == '/') ? path + 2 : path;
	if ((int)strlen(result) >= out_size) return 0;
	strcpy(out, result);
	return 1;
#endif
}
