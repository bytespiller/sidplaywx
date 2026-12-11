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

#include "../../Settings/SettingsBase.h"
#include "../../Config/AppSettings.h"

namespace Settings
{
	/// @brief Reduced subset ("force" only)
	enum class CustomPreset_DefaultC64Model
	{
		Force_PAL,
		Force_NTSC,
		Force_Old_NTSC,
		Force_Drean,
		Force_PAL_M
	};

	/// @brief Reduced subset ("force" only)
	enum class CustomPreset_DefaultSidModel
	{
		Force_MOS6581,
		Force_MOS8580
	};

	class CustomPresetSettings : public SettingsBase
	{
	public:
		CustomPresetSettings(const wxString& filename) :
			SettingsBase(filename)
		{
			_settings.ResetTo(_settings.GetDefaultSettings());

			// Override defaults with reduced subset variants
			_settings.GetOption(AppSettings::ID::DefaultC64Model)->UpdateValue(static_cast<int>(CustomPreset_DefaultC64Model::Force_PAL));
			_settings.GetOption(AppSettings::ID::DefaultSidModel)->UpdateValue(static_cast<int>(CustomPreset_DefaultSidModel::Force_MOS6581));
		}

	public:
		std::vector<Option> GetDefaultSettings() const override
		{
			return _settings.GetDefaultSettings();
		}

	private:
		Settings::AppSettings _settings;
	};
}
