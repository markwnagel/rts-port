/*
**	Command & Conquer Red Alert(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifdef WOLAPI_INTEGRATION

/*
** Added to this modified version: passedit.h/passedit.cpp are missing from the
** Red Alert source release. PassEditClass is reconstructed from its only user
** (wol_logn.cpp): a password edit box that shows '*' for each character, and
** that clears a remembered password the next time it gains focus.
*/
#ifndef PASSEDIT_H
#define PASSEDIT_H

#include "woledit.h"

class PassEditClass : public WOLEditClass
{
public:
	PassEditClass(int id, char * text, int max_len, TextPrintType flags, int x, int y, int w, int h, EditStyle style) :
		WOLEditClass( id, text, max_len, flags, x, y, w, h, style ), bClearOnNextSetFocus(false) {}

	virtual void Set_Focus(void);

	//	True while the box holds a remembered password; editing it starts over.
	bool bClearOnNextSetFocus;

protected:
	virtual void Draw_Text( char const * text );
};

#endif

#endif	// WOLAPI_INTEGRATION
