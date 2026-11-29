/*
 * shape_c.cpp - C++ version of the data and Set_Shape_Buffer from
 * shape/shape.asm and shape/setshape.asm.
 *
 * Part of a modified version of the GPL v3 Westwood/EA source release.
 * (The asm also exported these as ShapeBuffer/ShapeBufferSize; only the
 * underscore names are referenced from C++.)
 */
extern "C" {

char *_ShapeBuffer = 0;
long  _ShapeBufferSize = 0;

/* Scratch buffer used to decompress shapes (mouse cursors, for one). */
void __cdecl Set_Shape_Buffer(void const *buffer, int size)
{
	_ShapeBufferSize = size;
	_ShapeBuffer = (char *)buffer;
}

}
