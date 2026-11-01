/*
 * This file is part of sidplaywx, a GUI player for Commodore 64 SID music files.
 * Copyright (C) 2026 Jasmin Rutic (bytespiller@gmail.com)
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

#include "../../../Settings/Option.h"
#include <wx/event.h>

namespace FrameElements
{
	wxDECLARE_EVENT(wxEVT_FILTER_WIDGET_TOGGLED, wxCommandEvent);
	wxDECLARE_EVENT(wxEVT_FILTER_WIDGET_CHANGED, wxCommandEvent);

	class FilterWidgetBase : public wxEvtHandler
	{
	public:
		FilterWidgetBase() = delete;
		FilterWidgetBase(const char* uid, const wxString& label, const wxString& tooltip, wxWindow* parent);

	public:
		bool IsEnabled() const;
		const char* GetUid() const;

		/// @brief Prevents the control from capturing mouse wheel events and forwards them to the nearest scrollable parent.
		/// @note Doesn't do anything on wxGTK.
		static void BypassMouseWheel(wxControl* ctrl);

	public:
		virtual void Enable(bool enabled = true);

	public:
		virtual Settings::Option::Var GetValue() const = 0;
		virtual void SetValue(Settings::Option::Var /*value*/) = 0;

	protected:
		void NotifyOrganicValueChange();

	protected:
		wxCheckBox* _chkEnabled;

	private:
		const char* const _uid;
		wxWindow* _parent;
	};
}
