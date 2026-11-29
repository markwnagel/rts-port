/*
 * port_layout_check.cpp - compile-time checks that structure layouts match
 * what the original code and its data files expect.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 *
 * Project structures must be byte packed (Watcom /zp1), while Windows API
 * structures must keep the system's layout. Both depend on the include order
 * set up in compat/include/watcom_compat.h; if that breaks, this file stops
 * compiling instead of the game silently misreading files.
 */
#include "function.h"

#define PORT_CHECK(name, cond) typedef char port_check_##name[(cond) ? 1 : -1]

/* Windows API: system (natural) layout. */
PORT_CHECK(rect,       sizeof(RECT) == 16);
PORT_CHECK(msg,        sizeof(MSG) == 28);
PORT_CHECK(wsadata,    sizeof(WSADATA) == 400);
PORT_CHECK(find_data,  sizeof(WIN32_FIND_DATAA) == 320);
PORT_CHECK(bmih,       sizeof(BITMAPINFOHEADER) == 40);
PORT_CHECK(ddsd,       sizeof(DDSURFACEDESC) == 108);

/* File formats: byte packed. */
struct PortProbe { short a; long b; };
PORT_CHECK(packing,    sizeof(PortProbe) == 6);
PORT_CHECK(aud_header, sizeof(AUDHeaderType) == 12);	// .AUD file header
PORT_CHECK(pcx_header, sizeof(PCX_HEADER) == 128);
