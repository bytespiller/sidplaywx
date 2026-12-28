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

#include "FrameEmuPresets.h"
#include "../../MyApp.h"
#include "../../FramePlayer/FramePlayer.h"
#include "../../../Util/HelpersGeneral.h"
#include "../../../wxApplication/Helpers/HelpersWx.h"
#include <wx/dir.h>
#include <wx/filedlg.h>

namespace
{
    const wxString DIR_USER_PRESETS("UserPresets");

    wxFileName GetRootSavePath()
    {
        return Helpers::Wx::Files::GetConfigFilePath(wxEmptyString);
    }
}

FrameEmuPresets::FrameEmuPresets(wxWindow* parent, const wxString& title, const wxPoint& pos, const wxSize& size, MyApp& app, FramePlayer& framePlayer)
    : wxDialog(parent, wxID_ANY, title, pos, size, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxSTAY_ON_TOP),
    _app(app),
    _framePlayer(framePlayer)
{
    SetFont(wxFont(11, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

    _panel = new wxPanel(this, wxID_ANY);
    _ui = std::make_unique<FrameElements::ElementsEmuPresets>(*_panel);

    // *** Bindings ***
    _ui->btnPresetAdd->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*evt*/) { SaveAs(); });
    _ui->btnPresetRemove->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*evt*/) { RemovePreset(); });

    _ui->btnReset->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*evt*/) { ResetPreset(); });
    _ui->btnApply->Bind(wxEVT_BUTTON, [this](wxCommandEvent& /*evt*/)
    {
        Apply();
        _ui->btnApply->Enable(false);
    });

    _ui->presetsList->Bind(wxEVT_LISTBOX_DCLICK, [this](wxCommandEvent& evt) { LoadPreset(evt.GetString()); });
    _ui->presetsList->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& evt)
    {
        const int key = evt.GetKeyCode();
        if (key == WXK_RETURN || key == WXK_NUMPAD_ENTER)
        {
            LoadPreset(_ui->presetsList->GetStringSelection());
            return;
        }
        evt.Skip();
    });
    _ui->presetsList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& evt) { _ui->btnPresetRemove->Enable(!evt.GetString().IsEmpty()); });

    {
        Settings::AppSettings defaults;
        defaults.ResetTo(Settings::CustomPresetSettings::GetDefaultSettingsStatic());

        for (FrameElements::FilterWidgetBase* const widget : _ui->GetAllWidgets())
        {
            widget->Bind(FrameElements::wxEVT_FILTER_WIDGET_TOGGLED, [this](wxCommandEvent& event) { SetDirty(DirtyFlag::Unsaved); event.Skip(); });
            widget->Bind(FrameElements::wxEVT_FILTER_WIDGET_CHANGED, [this](wxCommandEvent& event) { SetDirty(DirtyFlag::Unsaved); event.Skip(); });

            // Reset controls' values to defaults.
            Settings::Option* defaultOption = defaults.GetOption(widget->GetUid());
            if (defaultOption == nullptr)
            {
                continue;
            }

#ifndef NDEBUG
            if (defaultOption->GetValueType() != Settings::Option::GetValueType(widget->GetValue()))
            {
                __builtin_trap(); // Break here (to prevent propagation to unrelated line, possibly due to wx swallowing things).
                throw std::runtime_error("Incompatible value type for this widget.");
            }
#endif
            widget->SetValue(defaultOption->GetValue());
        }
    }

    Bind(wxEVT_CHAR_HOOK, &OnCharHook, this);

    _app.CallAfter([this]() // Skip frames to allow widget events to fire (which call SetDirty themselves).
    {
        _app.CallAfter([this]()
        {
            SetDirty(DirtyFlag::Defaults);
            _ui->btnApply->Enable(false);
        });
    });
}

bool FrameEmuPresets::Show(bool show)
{
    const bool retval = wxDialog::Show(show);
    RefreshPresetsList();
    return retval;
}

void FrameEmuPresets::ExternalEnableApplyButton(PassKey<FramePlayer>)
{
    if (!_dirty && _activePresetName.IsEmpty())
    {
        return;
    }

    const auto& widgets = _ui->GetAllWidgets();
    if (_dirty || std::any_of(widgets.cbegin(), widgets.cend(), [](const FrameElements::FilterWidgetBase* const widget){ return widget->IsEnabled(); }))
    {
        _ui->btnApply->Enable();
    }
}

void FrameEmuPresets::ExternalResetPreset(PassKey<FramePrefs>)
{
    ResetPreset();
}

void FrameEmuPresets::OnCharHook(wxKeyEvent& evt)
{
    if (evt.GetKeyCode() == WXK_ESCAPE)
    {
        Close();
        return;
    }

    evt.Skip();
}

void FrameEmuPresets::RefreshPresetsList()
{
    _ui->presetsList->Clear();

    wxFileName filepath(GetRootSavePath());
    filepath.AppendDir(DIR_USER_PRESETS);

    wxArrayString filenames;
    wxDir dir(filepath.GetFullPath());

    if (dir.IsOpened())
    {
        {
            wxString filename;

            bool cont = dir.GetFirst(&filename, wxString::Format("*%s", Helpers::Wx::Files::FILE_EXTENSION_XML), wxDIR_FILES);
            while (cont)
            {
                filenames.Add(wxFileName(filename).GetName());
                cont = dir.GetNext(&filename);
            }
        }

        if (!filenames.IsEmpty())
        {
            _ui->presetsList->InsertItems(filenames, 0);
        }
    }
}

void FrameEmuPresets::SaveAs()
{
    wxTextEntryDialog dlg
    (
        this,
        Strings::EmuPresets::SAVE_PROMPT_TITLE,
        wxGetStockLabel(wxID_SAVEAS, wxSTOCK_NOFLAGS),
        Strings::EmuPresets::SAVE_PROMPT_DEFAULT_NAME
    );

    if (dlg.ShowModal() != wxID_OK)
    {
        return;
    }

    wxString filename = Helpers::Wx::Files::SanitizedFileName(dlg.GetValue());
    if (filename.IsEmpty()) // Completely invalid filename.
    {
        CallAfter([this](){ SaveAs(); });
        return;
    }

    if (!filename.EndsWith(Helpers::Wx::Files::FILE_EXTENSION_XML))
    {
        filename += Helpers::Wx::Files::FILE_EXTENSION_XML;
    }

    wxFileName filepath(GetRootSavePath());
    filepath.AppendDir(DIR_USER_PRESETS);
    filepath.SetFullName(filename);

    if (filepath.Exists())
    {
        const wxString prompt = wxString::Format(Strings::EmuPresets::SAVE_PROMPT_CONFIRM_OVERWRITE, filename.Mid(0, filename.Length() - Helpers::Wx::Files::FILE_EXTENSION_XML.length()));
        const int answer = wxMessageBox(prompt, wxGetStockLabel(wxID_SAVEAS, wxSTOCK_NOFLAGS), wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this);
        if (answer != wxYES)
        {
            CallAfter([this](){ SaveAs(); });
            return;
        }
    }

    // Save to disk
    Settings::CustomPresetSettings settings(wxFileName(DIR_USER_PRESETS, filename).GetFullPath());
    for (const FrameElements::FilterWidgetBase* const widget : _ui->GetAllWidgets())
    {
        if (widget->IsEnabled())
        {
            settings.AddOption(Settings::Option(widget->GetUid(), widget->GetValue()));
        }
    }

    settings.TrySave();
    RefreshPresetsList();
    SetDirty(DirtyFlag::Loaded);
}

void FrameEmuPresets::RemovePreset()
{
    wxString name = _ui->presetsList->GetStringSelection();
    if (name.IsEmpty())
    {
        return;
    }

    const wxString prompt = wxString::Format(Strings::EmuPresets::SAVE_PROMPT_CONFIRM_DELETE, name);
    const int answer = wxMessageBox(prompt, wxGetStockLabel(wxID_DELETE, wxSTOCK_NOFLAGS), wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this);
    if (answer != wxYES)
    {
        return;
    }

    wxFileName filepath(GetRootSavePath());
    filepath.AppendDir(DIR_USER_PRESETS);
    filepath.SetFullName(wxString::Format("%s%s", name, Helpers::Wx::Files::FILE_EXTENSION_XML));

    if (!filepath.Exists())
    {
        wxMessageBox(Strings::Common::GENERIC_NOT_FOUND, Strings::EmuPresets::WINDOW_TITLE, wxICON_ERROR);
        return;
    }

    if (wxRemoveFile(filepath.GetFullPath()))
    {
        _ui->btnPresetRemove->Enable(false);
        RefreshPresetsList();
    }

    SetDirty(DirtyFlag::Unsaved);
}

void FrameEmuPresets::Apply()
{
    const bool wasPlaying = _app.GetPlaybackInfo().GetState() == PlaybackController::State::Playing;

    Settings::AppSettings defaults;
    defaults.TryLoad(defaults.GetDefaultSettings());

    for (FrameElements::FilterWidgetBase* const widget : _ui->GetAllWidgets())
    {
        Settings::Option* defaultOption = defaults.GetOption(widget->GetUid());
        if (defaultOption == nullptr)
        {
            continue;
        }

        if (!widget->IsEnabled())
        {
            _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(*defaultOption);
            continue;
        }

        if (defaultOption->name.IsSameAs(Settings::AppSettings::ID::DefaultC64Model))
        {
            const Settings::CustomPreset_DefaultC64Model sel = static_cast<Settings::CustomPreset_DefaultC64Model>(std::get<int>(widget->GetValue()));
            switch (sel)
            {
                case Settings::CustomPreset_DefaultC64Model::Force_PAL:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultC64Model::Force_PAL));
                    break;
                case Settings::CustomPreset_DefaultC64Model::Force_NTSC:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultC64Model::Force_NTSC));
                    break;
                case Settings::CustomPreset_DefaultC64Model::Force_Old_NTSC:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultC64Model::Force_Old_NTSC));
                    break;
                case Settings::CustomPreset_DefaultC64Model::Force_Drean:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultC64Model::Force_Drean));
                    break;
                case Settings::CustomPreset_DefaultC64Model::Force_PAL_M:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultC64Model::Force_PAL_M));
                    break;
                default:
                    throw Strings::Internal::UNHANDLED_SWITCH_CASE;
            }
        }
        else if (defaultOption->name.IsSameAs(Settings::AppSettings::ID::DefaultSidModel))
        {
            const Settings::CustomPreset_DefaultSidModel sel = static_cast<Settings::CustomPreset_DefaultSidModel>(std::get<int>(widget->GetValue()));
            switch (sel)
            {
                case Settings::CustomPreset_DefaultSidModel::Force_MOS6581:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultSidModel::Force_MOS6581));
                    break;
                case Settings::CustomPreset_DefaultSidModel::Force_MOS8580:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultSidModel::Force_MOS8580));
                    break;
                default:
                    throw Strings::Internal::UNHANDLED_SWITCH_CASE;
            }
        }
        else if (defaultOption->name.IsSameAs(Settings::AppSettings::ID::DefaultOplModel))
        {
            const Settings::AppSettings::DefaultOplModel sel = static_cast<Settings::AppSettings::DefaultOplModel>(std::get<int>(widget->GetValue()));
            switch (sel)
            {
                case Settings::AppSettings::DefaultOplModel::OPL1:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultOplModel::OPL1));
                    break;
                case Settings::AppSettings::DefaultOplModel::OPL2:
                    _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(static_cast<int>(Settings::AppSettings::DefaultOplModel::OPL2));
                    break;
                default:
                    throw Strings::Internal::UNHANDLED_SWITCH_CASE;
            }
        }
        else
        {
            _app.currentSettings->GetOption(defaultOption->name)->UpdateValue(widget->GetValue());
        }
    }

    // Apply applicable settings
    _app.ReapplyPlaybackSettings();

    // Auto-restart playback if needed
    if (wasPlaying && _app.GetPlaybackInfo().GetState() != PlaybackController::State::Playing)
    {
        _framePlayer.TriggerPlayButton({});
    }

    // Restore defaults (but don't apply them) so that our preset values remain ephemeral
    _app.currentSettings->TryLoad(_app.currentSettings->GetDefaultSettings());
}

void FrameEmuPresets::LoadPreset(const wxString& name)
{
    Settings::CustomPresetSettings settings(wxFileName(DIR_USER_PRESETS, name + Helpers::Wx::Files::FILE_EXTENSION_XML).GetFullPath());
    const bool exists = settings.TryLoad(settings.GetDefaultSettings());

    _ui->btnPresetRemove->Enable(exists);

    if (!exists)
    {
        wxMessageBox(Strings::Common::GENERIC_NOT_FOUND, Strings::EmuPresets::WINDOW_TITLE, wxICON_ERROR);
        return;
    }

    for (FrameElements::FilterWidgetBase* const widget : _ui->GetAllWidgets())
    {
        Settings::Option* option = settings.GetOption(widget->GetUid());
        widget->Enable(option != nullptr && !option->IsUnchangedDefault());

        if (option != nullptr)
        {
            widget->SetValue(option->GetValue());
        }
    }

    _ui->AutoExpandOrCollapseWidgetsPanes();

    Apply();

    _activePresetName = name;
    _app.CallAfter([this]() // Skip frames to allow widget events to fire (which call SetDirty themselves).
    {
        _app.CallAfter([this]()
        {
            SetDirty(DirtyFlag::Loaded);
            _ui->btnApply->Enable(false); // Auto-applied on load
        });
    });
}

void FrameEmuPresets::ResetPreset()
{
    _ui->btnPresetRemove->Enable(false);

    for (FrameElements::FilterWidgetBase* const widget : _ui->GetAllWidgets())
    {
        widget->Enable(false);
    }

    Apply();

    _activePresetName = Strings::EmuPresets::SAVE_PROMPT_DEFAULT_NAME;
    _app.CallAfter([this]() // Skip frames to allow widget events to fire (which call SetDirty themselves).
    {
        _app.CallAfter([this]()
        {
            SetDirty(DirtyFlag::Defaults);
            _ui->btnApply->Enable(false);
        });
    });
}

void FrameEmuPresets::SetDirty(DirtyFlag flag)
{
    _dirty = flag == DirtyFlag::Unsaved;

    if (_dirty)
    {
        _ui->btnApply->Enable();
    }

    _ui->btnReset->Enable(flag != DirtyFlag::Defaults);

    switch (flag)
    {
        case DirtyFlag::Defaults:
            SetTitle(Strings::EmuPresets::WINDOW_TITLE);
            break;
        case DirtyFlag::Loaded:
           SetTitle(wxString::Format("%s - %s", Strings::EmuPresets::WINDOW_TITLE, _activePresetName));
            break;
        default:
            SetTitle(wxString::Format("%s - %s*", Strings::EmuPresets::WINDOW_TITLE, _activePresetName));
    }

    Refresh();
}
