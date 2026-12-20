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

#include "ElementsPlaybackMods.h"
#include "../ScrolledPanel.h"
#include "../../Config/UIStrings.h"
#include <wx/statline.h>
#include <algorithm>

namespace FrameElements // Static functions.
{
	static constexpr int BOX_BORDER_SIZE = 2;

	static wxCheckBox* NewVoiceCheckBox(wxWindow& parentWindow, wxBoxSizer& sizer, const wxString& label, unsigned int sidNum, unsigned int voice)
	{
	    wxCheckBox* chkBox = new wxCheckBox(&parentWindow, wxID_ANY, label);
		chkBox->SetRefData(new ElementsPlaybackMods::VoiceCheckBoxData(*chkBox, sidNum, voice));
	    sizer.Add(chkBox, 0, wxEXPAND, 0);
		return chkBox;
	}

	static wxStaticLine* NewHorizontalLine(wxWindow& parentWindow, wxBoxSizer& sizer)
	{
		sizer.Add(0, BOX_BORDER_SIZE * 2);
		wxStaticLine* line = new wxStaticLine(&parentWindow);
		sizer.Add(line, 0, wxEXPAND, 0);
		sizer.Add(0, BOX_BORDER_SIZE * 2);
		return line;
	}
}

namespace FrameElements
{
	namespace Toggle
	{
		static constexpr unsigned int VOICE1 = 0;
		static constexpr unsigned int VOICE2 = 1;
		static constexpr unsigned int VOICE3 = 2;
		static constexpr unsigned int DIGI = 3;
		static constexpr unsigned int FILTER = 4;
	}

	static constexpr int PLAYBACK_SPEED_NORMAL_PERCENTAGE = 100;

	ElementsPlaybackMods::ElementsPlaybackMods(wxPanel& panel) :
		_parentPanel(panel)
	{
	    wxBoxSizer* sizerParent = new wxBoxSizer(wxVERTICAL);
	    wxStaticBoxSizer* sizerChannels = new wxStaticBoxSizer(wxVERTICAL, &_parentPanel, Strings::PlaybackMods::SID_VOICES_TITLE);
	    sizerParent->Add(sizerChannels, 1, wxEXPAND, 0);

		// Scrolled container inside the outer SID Voices static box
		_sidScrollPanel = new ScrolledPanel(sizerChannels->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxHSCROLL);
		sizerChannels->Add(_sidScrollPanel, 1, wxEXPAND | wxALL, BOX_BORDER_SIZE);

		wxBoxSizer* sizerScrollChips = new wxBoxSizer(wxHORIZONTAL);

		// Create SIDs toggles blocks
		for (std::size_t i = 0; i < sidChips.size(); ++i)
		{
			FrameElements::SidChipToggles& toggles = sidChips.at(i);
			const unsigned int sidIndex = static_cast<unsigned int>(i);

			// Single vertical divider between SID blocks (SID 2..N)
			if (i > 0)
			{
				toggles.leftDivider = new wxStaticLine(_sidScrollPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
				sizerScrollChips->Add(toggles.leftDivider, 0, wxEXPAND | wxLEFT | wxRIGHT, BOX_BORDER_SIZE);
			}

			toggles.mainSizer = new wxBoxSizer(wxVERTICAL);
			sizerScrollChips->Add(toggles.mainSizer, 1, wxEXPAND);

			// Column header replacing the old wxStaticBoxSizer title
			wxStaticText* lblSidTitle = new wxStaticText(_sidScrollPanel, wxID_ANY, wxString::Format("%s %u", Strings::PlaybackMods::SID_TITLE, sidIndex + 1));
			lblSidTitle->SetFont(lblSidTitle->GetFont().MakeBold());
			toggles.mainSizer->Add(lblSidTitle, 0, wxBOTTOM, BOX_BORDER_SIZE);

			toggles.chkVoice1 = NewVoiceCheckBox(*_sidScrollPanel, *toggles.mainSizer, wxString::Format("%s %i", Strings::PlaybackMods::SID_VOICE, 1), sidIndex, Toggle::VOICE1);
			toggles.chkVoice2 = NewVoiceCheckBox(*_sidScrollPanel, *toggles.mainSizer, wxString::Format("%s %i", Strings::PlaybackMods::SID_VOICE, 2), sidIndex, Toggle::VOICE2);
			toggles.chkVoice3 = NewVoiceCheckBox(*_sidScrollPanel, *toggles.mainSizer, wxString::Format("%s %i", Strings::PlaybackMods::SID_VOICE, 3), sidIndex, Toggle::VOICE3);

			NewHorizontalLine(*_sidScrollPanel, *toggles.mainSizer);
			toggles.chkDigi = NewVoiceCheckBox(*_sidScrollPanel, *toggles.mainSizer, Strings::PlaybackMods::SID_DIGI, sidIndex, Toggle::DIGI);
			toggles.chkFilter = NewVoiceCheckBox(*_sidScrollPanel, *toggles.mainSizer, Strings::PlaybackMods::SID_FILTER, sidIndex, Toggle::FILTER);
		}

		_sidScrollPanel->SetSizer(sizerScrollChips);
		_sidScrollPanel->SetScrollRate(_sidScrollPanel->GetCharWidth(), 0);

		// Click-modifiers tip
		labelVoicesControlTip = new wxStaticText(sizerChannels->GetStaticBox(), wxID_ANY, Strings::PlaybackMods::VOICES_CONTROLS_TIP, wxDefaultPosition, wxDefaultSize, wxST_ELLIPSIZE_END);
		labelVoicesControlTip->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
		sizerChannels->Add(labelVoicesControlTip);

		// Pre-render active label
		labelPreRenderActive = new wxStaticText(&_parentPanel, wxID_ANY, Strings::PlaybackMods::VOICES_UNAVAILABLE_PRERENDER, wxDefaultPosition, wxDefaultSize, wxST_ELLIPSIZE_END);

		{
			wxFont font = labelPreRenderActive->GetFont().MakeBold();
			font.SetPointSize(10);
			labelPreRenderActive->SetFont(font);
			sizerParent->Add(labelPreRenderActive, 0, wxALIGN_CENTER_HORIZONTAL);
			sizerParent->AddSpacer(10);
		}

		// Playback speed
	    wxStaticBoxSizer* sizer_6 = new wxStaticBoxSizer(wxVERTICAL, &_parentPanel, Strings::PlaybackMods::SPEED_SLIDER);
	    sizerParent->Add(sizer_6, 0, wxEXPAND | wxTOP, BOX_BORDER_SIZE);
	    sliderPlaybackSpeed = new wxSlider(sizer_6->GetStaticBox(), wxID_ANY, 100, 50, 200, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_VALUE_LABEL);
		sliderPlaybackSpeed->SetPageSize(5);
	    sizer_6->Add(sliderPlaybackSpeed, 0, wxEXPAND, 0);

		// Setup
		wxBoxSizer* sizerPadding = new wxBoxSizer(wxVERTICAL);
		sizerPadding->Add(sizerParent, 1, wxEXPAND | wxALL, BOX_BORDER_SIZE);
	    _parentPanel.SetSizer(sizerPadding);
	    _parentPanel.Layout();

		// Simple UI bindings
		for (wxCheckBox* const chk : GetVoiceCheckBoxes())
		{
			chk->Bind(wxEVT_CONTEXT_MENU, &OnVoiceCheckboxContextMenuOpen, this);
		}

#ifdef __WXGTK__
		/*sliderPlaybackSpeed->Bind(wxEVT_RIGHT_UP, [&](wxMouseEvent& evt)
		{
			// wxGTK has a native right-click behavior above & beyond our control, so we have to inject a context menu event here. Note: this behavior is caused by the wxSL_LABELS flag in the wxSlider constructor.
			sliderPlaybackSpeed->WXSendContextMenuEvent(evt.GetPosition());
		});*/
#endif

		sliderPlaybackSpeed->Bind(wxEVT_CONTEXT_MENU, &OnSliderPlaybackSpeedContextMenuOpen, this);
	}

	void ElementsPlaybackMods::RefreshVisibleSids(unsigned int count)
	{
		for (std::size_t i = 0; i < sidChips.size(); ++i)
		{
			const bool isVisible = (i < count);

			if (sidChips[i].leftDivider != nullptr)
			{
				sidChips[i].leftDivider->Show(isVisible);
			}

			sidChips[i].mainSizer->Show(isVisible);
		}

		_sidScrollPanel->FitInside();
		_parentPanel.Layout();
	}

	std::vector<wxCheckBox*> ElementsPlaybackMods::GetVoiceCheckBoxes()
	{
		std::vector<wxCheckBox*> allVoices;
		allVoices.reserve(sidChips.size() * 3);

		for (const FrameElements::SidChipToggles& toggles : sidChips)
		{
			allVoices.emplace_back(toggles.chkVoice1);
			allVoices.emplace_back(toggles.chkVoice2);
			allVoices.emplace_back(toggles.chkVoice3);
		}

		return allVoices;
	}

	std::vector<wxCheckBox*> ElementsPlaybackMods::GetDigiCheckBoxes()
	{
		std::vector<wxCheckBox*> result(sidChips.size());
		std::transform(sidChips.cbegin(), sidChips.cend(), result.begin(), [](const FrameElements::SidChipToggles& toggles) { return toggles.chkDigi; });
		return result;
	}

	std::vector<wxCheckBox*> ElementsPlaybackMods::GetFilterCheckBoxes()
	{
		std::vector<wxCheckBox*> result(sidChips.size());
		std::transform(sidChips.cbegin(), sidChips.cend(), result.begin(), [](const FrameElements::SidChipToggles& toggles) { return toggles.chkFilter; });
		return result;
	}

	void ElementsPlaybackMods::OnVoiceCheckboxContextMenuOpen(wxContextMenuEvent& evt)
	{
		wxCheckBox* targetCheckBox = dynamic_cast<wxCheckBox*>(evt.GetEventObject());

		wxMenu* menu = new wxMenu();
		menu->SetRefData(targetCheckBox->GetRefData());

 		menu->Append(wxID_ANY, wxString::Format("%s %s", Strings::PlaybackMods::VOICE_MENU_ITEM_SOLO, targetCheckBox->GetLabelText()));

		menu->Bind(wxEVT_COMMAND_MENU_SELECTED, &OnVoiceCheckboxPopupMenuSoloClick, this);
		targetCheckBox->PopupMenu(menu);
	}

	void ElementsPlaybackMods::OnVoiceCheckboxPopupMenuSoloClick(wxCommandEvent& evt)
	{
		const VoiceCheckBoxData* const activeData = dynamic_cast<VoiceCheckBoxData*>(evt.GetEventObject()->GetRefData());
		assert(activeData != nullptr);

		for (wxCheckBox* chkBox : GetVoiceCheckBoxes())
		{
			const VoiceCheckBoxData* const otherData = dynamic_cast<VoiceCheckBoxData*>(chkBox->GetRefData());
			assert(otherData != nullptr);

			if (activeData->sidNum == otherData->sidNum)
			{
				otherData->checkBoxObject.get().SetValue(activeData->voice == otherData->voice); // This won't trigger an event.

				wxCommandEvent evtNew(wxEVT_CHECKBOX, evt.GetId());
				evtNew.SetEventObject(chkBox);
				evtNew.SetInt(chkBox->IsChecked()); // evt.IsChecked() uses the same int.
				chkBox->GetEventHandler()->AddPendingEvent(evtNew);
			}
		}
	}

	void ElementsPlaybackMods::OnSliderPlaybackSpeedContextMenuOpen(wxContextMenuEvent& /*evt*/)
	{
		wxMenu menu;
		menu.Append(wxID_ANY, Strings::PlaybackMods::SPEED_SLIDER_MENU_ITEM_RESET);

		menu.Bind(wxEVT_COMMAND_MENU_SELECTED, &OnSliderPlaybackSpeedResetClick, this);
		sliderPlaybackSpeed->PopupMenu(&menu);
	}

	void ElementsPlaybackMods::OnSliderPlaybackSpeedResetClick(wxCommandEvent& evt)
	{
		sliderPlaybackSpeed->SetValue(PLAYBACK_SPEED_NORMAL_PERCENTAGE); // This won't trigger an event.

		// Emit event
		wxCommandEvent evtNew(wxEVT_SCROLL_CHANGED, evt.GetId());
		evtNew.SetEventObject(sliderPlaybackSpeed);
		evtNew.SetInt(PLAYBACK_SPEED_NORMAL_PERCENTAGE);
		sliderPlaybackSpeed->GetEventHandler()->AddPendingEvent(evtNew);
	}
}
