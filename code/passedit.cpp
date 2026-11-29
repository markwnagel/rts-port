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
** Added to this modified version; see passedit.h.
*/
#include "passedit.h"

//***********************************************************************************************
void PassEditClass::Set_Focus(void)
{
	if (bClearOnNextSetFocus) {
		bClearOnNextSetFocus = false;
		if (String) {
			String[0] = 0;
		}
		Flag_To_Redraw();
	}
	WOLEditClass::Set_Focus();
}

//***********************************************************************************************
void PassEditClass::Draw_Text( char const * text )
{
	char masked[256];
	int len = text ? (int)strlen(text) : 0;
	if (len > (int)sizeof(masked) - 1) {
		len = sizeof(masked) - 1;
	}
	memset(masked, '*', len);
	masked[len] = 0;
	WOLEditClass::Draw_Text(masked);
}

#endif	// WOLAPI_INTEGRATION
