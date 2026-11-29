/*
** Added to this modified version: pcx.h is missing from the Red Alert source
** release. Reconstructed from its users (writepcx.cpp, winstub.cpp, and the
** screen-capture code in conquer.cpp, gadget.cpp and debug.cpp).
** PCX_HEADER and Read_PCX_File come from the library's filepcx.h.
*/
#ifndef GAME_PCX_H
#define GAME_PCX_H

#include "filepcx.h"

class FileClass;
class GraphicBufferClass;
class PaletteClass;

int Write_PCX_File(FileClass & file, GraphicBufferClass & pic, PaletteClass * palette);

#endif
