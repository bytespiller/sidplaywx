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

#include "IntegerSlider.h"

#include <wx/spinctrl.h>

namespace FrameElements
{
	IntegerSlider::IntegerSlider(const char* uid, const wxString& label, const wxString& tooltip, wxWindow* parent, int initialValue, int minValue, int maxValue) :
		FilterWidgetBase(uid, label, tooltip, parent)
	{
		// Widget sizer
		wxBoxSizer* sizerWidget = new wxBoxSizer(wxHORIZONTAL);
		parent->GetSizer()->Add(sizerWidget, 1, wxEXPAND | wxALL);

		// Slider
		_slider = static_cast<wxSlider*>(sizerWidget->Add(new wxSlider(parent, wxID_ANY, initialValue, minValue, maxValue, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL), 1, 0, 0)->GetWindow());
		BypassMouseWheel(_slider);

		_slider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& event)
		{
			_spinCtrl->SetValue(event.GetInt());
			FilterWidgetBase::NotifyOrganicValueChange();
		});

		// Spin ctrl
		_spinCtrl = static_cast<wxSpinCtrl*>(sizerWidget->Add(new wxSpinCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS | wxTE_PROCESS_ENTER, minValue, maxValue, initialValue))->GetWindow());
		BypassMouseWheel(_spinCtrl);

		_spinCtrl->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& event)
		{
			_slider->SetValue(event.GetValue());
			FilterWidgetBase::NotifyOrganicValueChange();
		});

		_spinCtrl->Bind(wxEVT_TEXT_ENTER, [this, minValue](wxCommandEvent&)
		{
			int val = minValue;
			if (_spinCtrl->GetTextValue().ToInt(&val)) // The spin control gets updated internally on focus loss only, so we have to use this workaround (or fake the focus loss).
			{
				SetValue(val); // Update both the spinCtrl internally and the slider.
				FilterWidgetBase::NotifyOrganicValueChange();
			}
		});

		// Initial state
		_chkEnabled->SetValue(initialValue);
		Enable(_chkEnabled->GetValue());
	}

	Settings::Option::Var IntegerSlider::GetValue() const
	{
		return _spinCtrl->GetValue();
	}

	void IntegerSlider::SetValue(Settings::Option::Var value)
	{
		SetValue(std::get<int>(value));
	}

	void IntegerSlider::SetValue(int value)
	{
		_spinCtrl->SetValue(value);
		_slider->SetValue(_spinCtrl->GetValue());
	}

	void IntegerSlider::Enable(bool enabled)
	{
		FilterWidgetBase::Enable(enabled);
		_spinCtrl->Enable(enabled);
		_slider->Enable(enabled);
	}
}
