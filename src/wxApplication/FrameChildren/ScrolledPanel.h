/*
 * This file is part of sidplaywx, a GUI player for Commodore 64 SID music files.
 * Copyright (C) 2021-2026 Jasmin Rutic (bytespiller@gmail.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see https://www.gnu.org/licenses/gpl-3.0.html
 */

#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
	#include <wx/wx.h>
#endif

//#include <wx/scrolwin.h>
//#include <wx/panel.h>

namespace FrameElements
{
	class ScrolledPanel : public wxScrolled<wxPanel>
	{
	public:
		explicit ScrolledPanel(wxWindow* parent,
							wxWindowID id = wxID_ANY,
							const wxPoint& pos = wxDefaultPosition,
							const wxSize& size = wxDefaultSize,
							long style = wxHSCROLL | wxVSCROLL) :
			wxScrolled<wxPanel>(parent, id, pos, size, style)
		{
			SetScrollRate((style & wxHSCROLL) ? GetCharWidth() : 0,
						  (style & wxVSCROLL) ? GetCharHeight() : 0);
		}

	protected:
		bool ShouldScrollToChildOnFocus(wxWindow* WXUNUSED(child)) override
		{
			const long style = GetWindowStyleFlag();
			return wxGetKeyState(WXK_TAB) ||
				((style & wxHSCROLL) && (wxGetKeyState(WXK_LEFT) || wxGetKeyState(WXK_RIGHT))) ||
				((style & wxVSCROLL) && (wxGetKeyState(WXK_UP) || wxGetKeyState(WXK_DOWN)));
		}
	};
}
