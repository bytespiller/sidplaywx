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

enum
{
    ID_VOICE_SOLO = wxID_HIGHEST + 1,
    ID_VOICE_SOLO_ALL_SIDS,
    ID_VOICES_ENABLE_ALL,
    ID_VOICES_DISABLE_ALL
};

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
	    wxBoxSizer* const sizerParent = new wxBoxSizer(wxVERTICAL);
	    wxStaticBoxSizer* const sizerChannels = new wxStaticBoxSizer(wxVERTICAL, &_parentPanel, Strings::PlaybackMods::SID_VOICES_TITLE);
	    sizerParent->Add(sizerChannels, 1, wxEXPAND, 0);

		// Scrolled container inside the outer SID Voices static box
		_sidScrollPanel = new ScrolledPanel(sizerChannels->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxHSCROLL);
		sizerChannels->Add(_sidScrollPanel, 1, wxEXPAND | wxALL, BOX_BORDER_SIZE);

		wxBoxSizer* const sizerScrollChips = new wxBoxSizer(wxHORIZONTAL);

		// Create OPL toggle block
		{
			oplToggle.mainSizer = new wxBoxSizer(wxVERTICAL);
			sizerScrollChips->Add(oplToggle.mainSizer, 1, wxEXPAND);

			// Column header
			wxStaticText* const lblTitle = new wxStaticText(_sidScrollPanel, wxID_ANY, "FM OPL");
			lblTitle->SetFont(lblTitle->GetFont().MakeBold());
			oplToggle.mainSizer->Add(lblTitle, 0, wxBOTTOM, BOX_BORDER_SIZE);

			oplToggle.chkOplChip = new wxCheckBox(_sidScrollPanel, wxID_ANY, "FM OPL");
	    	oplToggle.mainSizer->Add(oplToggle.chkOplChip, 0, wxEXPAND, 0);

			// Single vertical divider (right)
			oplToggle.rightDivider = new wxStaticLine(_sidScrollPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
			sizerScrollChips->Add(oplToggle.rightDivider, 0, wxEXPAND | wxLEFT | wxRIGHT, BOX_BORDER_SIZE);
		}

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

			// Column header
			toggles.caption = new wxStaticText(_sidScrollPanel, wxID_ANY, wxString::Format("%s %u", Strings::PlaybackMods::SID_TITLE, sidIndex + 1));
			toggles.caption->SetFont(toggles.caption->GetFont().MakeBold());
			toggles.mainSizer->Add(toggles.caption, 0, wxBOTTOM, BOX_BORDER_SIZE);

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

	void ElementsPlaybackMods::RefreshVisibleChips(bool oplUsed, unsigned int sidsUsed)
	{
		{
			oplToggle.mainSizer->ShowItems(oplUsed);
			oplToggle.rightDivider->Show(oplUsed);
		}

		for (std::size_t i = 0; i < sidChips.size(); ++i)
		{
			const bool isVisible = (i < sidsUsed);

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

		VoiceCheckBoxData* const activeData = dynamic_cast<VoiceCheckBoxData*>(targetCheckBox->GetRefData());
		assert(activeData != nullptr);

		wxMenu menu;
		menu.SetClientData(targetCheckBox);

		if (targetCheckBox)
		{
			const wxString label = targetCheckBox->GetLabelText();
			menu.Append(ID_VOICE_SOLO, wxString::Format("%s %s (SID %i)", Strings::PlaybackMods::VOICE_MENU_ITEM_SOLO, label, activeData->sidNum + 1));
			menu.Append(ID_VOICE_SOLO_ALL_SIDS, wxString::Format("%s %s (SID %i %s)", Strings::PlaybackMods::VOICE_MENU_ITEM_SOLO, label, activeData->sidNum + 1, Strings::PlaybackMods::ONLY_SUFFIX));
			menu.AppendSeparator();
		}

		menu.Append(ID_VOICES_ENABLE_ALL, Strings::PlaybackMods::VOICE_MENU_ITEM_ENABLE_ALL);
		menu.Append(ID_VOICES_DISABLE_ALL, Strings::PlaybackMods::VOICE_MENU_ITEM_DISABLE_ALL);

		#pragma region Disable inactionable actions

		bool anyOtherInSidEnabled = false;
		bool anyOtherGlobalEnabled = false;
		bool anyUnchecked = false;
		bool anyChecked = false;

		for (wxCheckBox* voice : GetVoiceCheckBoxes())
		{
			const bool checked = voice->IsChecked() && voice->IsShownOnScreen();
			anyUnchecked |= !checked;
			anyChecked |= checked;

			if (targetCheckBox && voice != targetCheckBox)
			{
				anyOtherGlobalEnabled |= checked;
				const auto* otherData = dynamic_cast<VoiceCheckBoxData*>(voice->GetRefData());
				if (activeData && otherData && activeData->sidNum == otherData->sidNum)
				{
					anyOtherInSidEnabled |= checked;
				}
			}
		}

		if (targetCheckBox)
		{
			const bool targetUnchecked = !targetCheckBox->IsChecked();
			menu.Enable(ID_VOICE_SOLO, targetUnchecked || anyOtherInSidEnabled);
			menu.Enable(ID_VOICE_SOLO_ALL_SIDS, targetUnchecked || anyOtherGlobalEnabled);
		}

		menu.Enable(ID_VOICES_ENABLE_ALL, anyUnchecked);
		menu.Enable(ID_VOICES_DISABLE_ALL, anyChecked);

		#pragma endregion

		menu.Bind(wxEVT_MENU, &ElementsPlaybackMods::OnVoicePopupMenuClick, this);
		targetCheckBox->PopupMenu(&menu); // Safe even when targetCheckBox is nullptr!
	}

	void ElementsPlaybackMods::OnVoicePopupMenuClick(wxCommandEvent& evt)
	{
		wxMenu* const menu = dynamic_cast<wxMenu*>(evt.GetEventObject());
		wxCheckBox* const targetCheckBox = menu ? static_cast<wxCheckBox*>(menu->GetClientData()) : nullptr;

		const VoiceCheckBoxData* activeData = nullptr;
		if (evt.GetId() == ID_VOICE_SOLO || evt.GetId() == ID_VOICE_SOLO_ALL_SIDS)
		{
			if (!targetCheckBox)
			{
				return;
			}
			activeData = dynamic_cast<VoiceCheckBoxData*>(targetCheckBox->GetRefData());
			assert(activeData != nullptr);
		}

		for (wxCheckBox* voice : GetVoiceCheckBoxes())
		{
			bool newState = voice->IsChecked();

			switch (evt.GetId())
			{
				case ID_VOICE_SOLO:
				{
					const VoiceCheckBoxData* const otherData = dynamic_cast<VoiceCheckBoxData*>(voice->GetRefData());
					assert(otherData != nullptr);
					if (activeData->sidNum != otherData->sidNum)
					{
						continue; // Leave other SIDs untouched
					}
					newState = (voice == targetCheckBox);
					break;
				}
				case ID_VOICE_SOLO_ALL_SIDS:
					newState = (voice == targetCheckBox);
					break;

				case ID_VOICES_ENABLE_ALL:
					newState = true;
					break;

				case ID_VOICES_DISABLE_ALL:
					newState = false;
					break;

				default:
					return;
			}

			if (voice->IsChecked() != newState)
			{
				wxCommandEvent evtNew(wxEVT_CHECKBOX, voice->GetId());
				evtNew.SetEventObject(voice);
				evtNew.SetInt(newState ? 1 : 0);
				voice->GetEventHandler()->AddPendingEvent(evtNew);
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
