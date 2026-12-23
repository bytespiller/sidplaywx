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

#include "ElementsEmuPresets.h"
#include "CustomPresetSettings.h"
#include "../../Config/UIStrings.h"

#include <memory>

class MyApp;
class FramePlayer;
class FramePrefs;

enum class DirtyFlag
{
    /// @brief Defaults loaded (nothing to reset or apply).
    Defaults,

    /// @brief Custom preset loaded (nothing to apply).
    Loaded,

    /// @brief Has unsaved modified changes (for apply or reset).
    Unsaved
};


class FrameEmuPresets : public wxDialog
{
public:
    template <typename T>
    class PassKey { friend T; PassKey() {} PassKey(PassKey const&) {} };

public:
    FrameEmuPresets() = delete;
    FrameEmuPresets(wxWindow* parent, const wxString& title, const wxPoint& pos, const wxSize& size, MyApp& app, FramePlayer& framePlayer);

public:
    bool Show(bool show = true) override;
    void ExternalEnableApplyButton(PassKey<FramePlayer>);
    void ExternalResetPreset(PassKey<FramePrefs>);

private:
	void OnCharHook(wxKeyEvent& evt);

    void RefreshPresetsList();
    void SaveAs();
    void RemovePreset();

    void Apply();
    void LoadPreset(const wxString& name);
    void ResetPreset();

    void SetDirty(DirtyFlag flag);

    bool ConfirmDiscard();

private:
    MyApp& _app;
    FramePlayer& _framePlayer;
    wxPanel* _panel;
    std::unique_ptr<FrameElements::ElementsEmuPresets> _ui;

    bool _dirty = false;
    wxString _activePresetName{Strings::EmuPresets::SAVE_PROMPT_DEFAULT_NAME};
};