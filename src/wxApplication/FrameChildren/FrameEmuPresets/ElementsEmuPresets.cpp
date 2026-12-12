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

#include "ElementsEmuPresets.h"

#include "CollapsiblePane.h"
#include "Widgets/Checkbox.h"
#include "Widgets/DoubleSlider.h"
#include "Widgets/Dropdown.h"
#include "Widgets/IntegerSlider.h"
#include "../../Config/AppSettings.h"
#include "../../Config/UIStrings.h"

#include <wx/artprov.h>
#include <wx/splitter.h>
#include <wx/statline.h>

static constexpr int BORDER = 10;
static constexpr int VERTICAL_SPACER = 10;

namespace FrameElements
{
	class ScrolledPanel : public wxScrolled<wxPanel>
	{
	public:
		using wxScrolled<wxPanel>::wxScrolled;

	protected:
		bool ShouldScrollToChildOnFocus(wxWindow* WXUNUSED(child)) override
		{
			// Only auto-scroll if Tab or arrow keys are actively navigating
			return wxGetKeyState(WXK_TAB) || wxGetKeyState(WXK_UP) || wxGetKeyState(WXK_DOWN);
		}
	};

	ElementsEmuPresets::ElementsEmuPresets(wxPanel& panel) :
		_parentPanel(panel)
	{
	    wxBoxSizer* sizerParent = new wxBoxSizer(wxHORIZONTAL);

		wxSplitterWindow* splitter = new wxSplitterWindow(&_parentPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
		sizerParent->Add(splitter, 1, wxEXPAND | wxALL);

		// Presets (left)
        wxPanel* leftPane = new wxPanel(splitter, wxID_ANY);
		wxBoxSizer* sizerLeftPane = new wxBoxSizer(wxVERTICAL);
		presetsList = new wxListBox(leftPane, wxID_ANY, wxDefaultPosition, wxDefaultSize, {}, wxLB_SINGLE | wxWANTS_CHARS);
		sizerLeftPane->Add(presetsList, 1, wxEXPAND | wxALL, 0);
		leftPane->SetSizer(sizerLeftPane);

		// Controls (right)
        wxPanel* rightPane = new wxPanel(splitter, wxID_ANY);
		wxBoxSizer* sizerRightPane = new wxBoxSizer(wxVERTICAL);
		rightPane->SetSizer(sizerRightPane);

		ScrolledPanel* scrollPanel = new ScrolledPanel(rightPane, wxID_ANY);
		scrollPanel->SetBackgroundColour(scrollPanel->GetParent()->GetBackgroundColour());
		sizerRightPane->Add(scrollPanel, 1, wxEXPAND);

		wxBoxSizer* sizerControls = new wxBoxSizer(wxVERTICAL);
		scrollPanel->SetSizer(sizerControls);

		#pragma region Filter settings

		// Common
		CollapsiblePane* const collpaneCommon = RememberCollapsiblePane(new CollapsiblePane(Strings::EmuPresets::CAT_COMMON, sizerControls, scrollPanel), rightPane);
		{
			wxPanel* const parent = collpaneCommon->GetContentPanel();
			std::vector<std::unique_ptr<FilterWidgetBase>> widgets;

			widgets.emplace_back(std::make_unique<Dropdown>(Settings::AppSettings::ID::DefaultC64Model, Strings::Preferences::OPT_DEFAULT_C64_MODEL, wxEmptyString, parent,
				wxArrayString
				{
					Strings::Preferences::ITEM_DEFAULT_C64_MODEL_FORCE_PAL,
					Strings::Preferences::ITEM_DEFAULT_C64_MODEL_FORCE_NTSC,
					Strings::Preferences::ITEM_DEFAULT_C64_MODEL_FORCE_OLD_NTSC,
					Strings::Preferences::ITEM_DEFAULT_C64_MODEL_FORCE_DREAN,
					Strings::Preferences::ITEM_DEFAULT_C64_MODEL_FORCE_PAL_M
				}
			));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<Dropdown>(Settings::AppSettings::ID::DefaultSidModel, Strings::Preferences::OPT_DEFAULT_SID_MODEL, wxEmptyString, parent,
				wxArrayString
				{
					Strings::Preferences::ITEM_DEFAULT_SID_MODEL_FORCE_6581,
					Strings::Preferences::ITEM_DEFAULT_SID_MODEL_FORCE_8580,
				}
			));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<Dropdown>(Settings::AppSettings::ID::CombinedWaveformsStrength, Strings::Preferences::OPT_COMBINED_WAVEFORMS_STRENGTH, Strings::Preferences::DESC_COMBINED_WAVEFORMS_STRENGTH, parent,
				wxArrayString
				{
					Strings::Preferences::ITEM_COMBINED_WAVEFORMS_STRENGTH_AVERAGE,
					Strings::Preferences::ITEM_COMBINED_WAVEFORMS_STRENGTH_WEAK,
					Strings::Preferences::ITEM_COMBINED_WAVEFORMS_STRENGTH_STRONG,
				}
			));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<IntegerSlider>(Settings::AppSettings::ID::NoiseLevel, Strings::Preferences::OPT_NOISE_LEVEL, Strings::Preferences::DESC_NOISE_LEVEL, parent, 0, Settings::AppSettings::NOISE_LEVEL_MIN, Settings::AppSettings::NOISE_LEVEL_MAX));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			collpaneCommon->AdoptWidgets(widgets);
		}

		// 6581
		CollapsiblePane* const collpane6581 = RememberCollapsiblePane(new CollapsiblePane(Strings::EmuPresets::CAT_6581, sizerControls, scrollPanel), rightPane);
		{
			wxPanel* const parent = collpane6581->GetContentPanel();
			std::vector<std::unique_ptr<FilterWidgetBase>> widgets;

			widgets.emplace_back(std::make_unique<Checkbox>(Settings::AppSettings::ID::StrongPS, Strings::Preferences::OPT_STRONG_PS, Strings::Preferences::DESC_STRONG_PS, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<Dropdown>(Settings::AppSettings::ID::Old6581caps, Strings::Preferences::OPT_6581_CAPS, Strings::Preferences::DESC_6581_CAPS, parent,
				wxArrayString
				{
					Strings::Preferences::ITEM_6581_CAPS_NEW,
					Strings::Preferences::ITEM_6581_CAPS_OLD,
					Strings::Preferences::ITEM_6581_CAPS_GALWAY
				}
			));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<DoubleSlider>(Settings::AppSettings::ID::FilterCurve6581, Strings::Preferences::OPT_FILTER_CURVE_6581, Strings::Preferences::DESC_FILTER_CURVE, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<DoubleSlider>(Settings::AppSettings::ID::FilterRange6581, Strings::Preferences::OPT_FILTER_RANGE_6581, Strings::Preferences::DESC_FILTER_RANGE, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<DoubleSlider>(Settings::AppSettings::ID::WaveOffset6581, Strings::Preferences::OPT_WAVE_OFFSET_6581, Strings::Preferences::DESC_WAVE_OFFSET_6581, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			collpane6581->AdoptWidgets(widgets);
		}

		// 8580
		CollapsiblePane* const collpane8580 = RememberCollapsiblePane(new CollapsiblePane(Strings::EmuPresets::CAT_8580, sizerControls, scrollPanel), rightPane);
		{
			wxPanel* const parent = collpane8580->GetContentPanel();
			std::vector<std::unique_ptr<FilterWidgetBase>> widgets;

			widgets.emplace_back(std::make_unique<DoubleSlider>(Settings::AppSettings::ID::FilterCurve8580, Strings::Preferences::OPT_FILTER_CURVE_8580, Strings::Preferences::DESC_FILTER_CURVE, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			widgets.emplace_back(std::make_unique<Checkbox>(Settings::AppSettings::ID::DigiBoost, Strings::Preferences::OPT_DIGIBOOST, Strings::Preferences::DESC_DIGIBOOST, parent));
			parent->GetSizer()->AddSpacer(VERTICAL_SPACER);

			collpane8580->AdoptWidgets(widgets);
		}

		#pragma endregion

		scrollPanel->SetScrollRate(0, scrollPanel->GetCharHeight()); // Enable vertical scrolling.

		// Init splitter
        splitter->SetMinimumPaneSize(50);
        splitter->SplitVertically(leftPane, rightPane, 150);

		// Setup
		wxBoxSizer* sizerPadding = new wxBoxSizer(wxVERTICAL);
		sizerPadding->Add(sizerParent, 1, wxEXPAND);

		// Buttons
    	{
			sizerPadding->Add(new wxStaticLine(&_parentPanel), 0, wxEXPAND | wxLEFT | wxRIGHT);
			wxBoxSizer* sizerButtons = new wxBoxSizer(wxHORIZONTAL);
			sizerPadding->Add(sizerButtons, 0, wxEXPAND | wxALL, BORDER);

			// Preset buttons
			btnPresetAdd = new wxBitmapButton(&_parentPanel, wxID_ANY, wxArtProvider::GetBitmap(wxART_PLUS, wxART_BUTTON));
			btnPresetAdd->SetToolTip(Strings::EmuPresets::TOOLTIP_BTN_PRESET_ADD);
			sizerButtons->Add(btnPresetAdd, wxSizerFlags().Center().Border(wxRIGHT));

			btnPresetRemove = new wxBitmapButton(&_parentPanel, wxID_ANY, wxArtProvider::GetBitmap(wxART_MINUS, wxART_BUTTON));
			btnPresetRemove->SetToolTip(Strings::EmuPresets::TOOLTIP_BTN_PRESET_REMOVE);
			btnPresetRemove->Disable();
			sizerButtons->Add(btnPresetRemove, wxSizerFlags().Center());

			sizerButtons->AddStretchSpacer(1);

			// Dialog buttons
			btnReset = new wxButton(&_parentPanel, wxID_RESET, Strings::EmuPresets::BTN_DISABLE);
			btnReset->SetToolTip(Strings::EmuPresets::TOOLTIP_BTN_DISABLE);
			sizerButtons->Add(btnReset, wxSizerFlags().Center().Border(wxRIGHT));

			btnApply = new wxButton(&_parentPanel, wxID_APPLY);
			btnApply->SetToolTip(Strings::EmuPresets::TOOLTIP_BTN_APPLY);
			sizerButtons->Add(btnApply, wxSizerFlags().Center());
    	}

	    _parentPanel.SetSizer(sizerPadding);
	    _parentPanel.Layout();
	}

	FilterWidgetBase* ElementsEmuPresets::TryGetWidget(const char* uid)
	{
		for (FrameElements::CollapsiblePane* pane : _widgetHolders)
		{
			if (FrameElements::FilterWidgetBase* widget = pane->TryGetWidget(uid))
			{
				return widget;
			}
		}
		return nullptr;
	}

	std::vector<FrameElements::FilterWidgetBase*> ElementsEmuPresets::GetAllWidgets()
	{
		std::vector<FrameElements::FilterWidgetBase*> widgets;
		for (FrameElements::CollapsiblePane* const pane : _widgetHolders)
		{
			const std::vector<FrameElements::FilterWidgetBase*>& paneWidgets = pane->GetAllWidgets();
			widgets.insert(widgets.cend(), paneWidgets.cbegin(), paneWidgets.cend());
		}
		return widgets;
	}

	void ElementsEmuPresets::AutoExpandOrCollapseWidgetsPanes()
	{
		for (FrameElements::CollapsiblePane* const pane : _widgetHolders)
		{
			pane->AutoExpandOrCollapse();
		}
	}

	CollapsiblePane* ElementsEmuPresets::RememberCollapsiblePane(CollapsiblePane* newPanePtr, wxPanel* rightPane)
	{
		_widgetHolders.push_back(newPanePtr);
		newPanePtr->GetProxy()->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED, [rightPane](wxCollapsiblePaneEvent&) { rightPane->Layout(); }); // Update scroll area on collapse/expand
		return newPanePtr;
	}
}
