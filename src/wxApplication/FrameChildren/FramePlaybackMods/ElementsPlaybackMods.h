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

#include <array>

class wxStaticLine;

namespace FrameElements
{
	struct OplChipToggle
	{
		wxBoxSizer* mainSizer = nullptr;
		wxStaticLine* rightDivider = nullptr;
		wxCheckBox* chkOplChip = nullptr;
	};

	struct SidChipToggles
	{
		wxStaticText* caption = nullptr;
		wxBoxSizer* mainSizer = nullptr;
		wxStaticLine* leftDivider = nullptr;

		wxCheckBox* chkVoice1 = nullptr;
	    wxCheckBox* chkVoice2 = nullptr;
	    wxCheckBox* chkVoice3 = nullptr;
		wxCheckBox* chkDigi = nullptr;

		wxCheckBox* chkFilter = nullptr;
	};

	class ElementsPlaybackMods
	{
	public:
		struct VoiceCheckBoxData : wxObjectRefData
		{
			VoiceCheckBoxData() = delete;
			VoiceCheckBoxData(const VoiceCheckBoxData&) = delete;

			VoiceCheckBoxData(wxCheckBox& aCheckBox, unsigned int aSidNum, unsigned int aVoice) :
				checkBoxObject(aCheckBox),
				sidNum(aSidNum),
				voice(aVoice)
			{

			}

			std::reference_wrapper<wxCheckBox> checkBoxObject;
			const unsigned int sidNum = 0;
			const unsigned int voice = 0;
		};

	public:
		ElementsPlaybackMods() = delete;
		ElementsPlaybackMods(const ElementsPlaybackMods&) = delete;
		ElementsPlaybackMods& operator=(const ElementsPlaybackMods&) = delete;

	    explicit ElementsPlaybackMods(wxPanel& panel);

	public:
		std::vector<wxCheckBox*> GetVoiceCheckBoxes();
		std::vector<wxCheckBox*> GetDigiCheckBoxes();
		std::vector<wxCheckBox*> GetFilterCheckBoxes();

		void RefreshVisibleChips(bool oplUsed, unsigned int sidsUsed);

	private: // Event handlers
		void OnVoiceCheckboxContextMenuOpen(wxContextMenuEvent& evt);
		void OnVoicePopupMenuClick(wxCommandEvent& evt);

		void OnSliderPlaybackSpeedContextMenuOpen(wxContextMenuEvent& evt);
		void OnSliderPlaybackSpeedResetClick(wxCommandEvent& evt);

	public:
		OplChipToggle oplToggle;
		std::array<SidChipToggles, 15> sidChips{};
		wxStaticText* labelVoicesControlTip;
		wxStaticText* labelPreRenderActive;
	    wxSlider* sliderPlaybackSpeed;

	private:
		wxPanel& _parentPanel;
		wxScrolled<wxPanel>* _sidScrollPanel = nullptr;
	};
}
