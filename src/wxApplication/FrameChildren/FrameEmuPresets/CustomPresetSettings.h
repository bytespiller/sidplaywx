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
		}

	public:
		/// @brief Same as GetDefaultSettings()
		static std::vector<Option> GetDefaultSettingsStatic()
		{
			std::vector<Settings::Option> defaults = Settings::AppSettings::GetDefaultSettingsStatic();

			#pragma region Override defaults with reduced subset variants

			// DefaultC64Model
			if (auto it = std::find_if(defaults.begin(), defaults.end(), [](const Settings::Option& opt) { return opt.name == AppSettings::ID::DefaultC64Model; }); it != defaults.end())
			{
				it->UpdateValue(static_cast<int>(CustomPreset_DefaultC64Model::Force_PAL), true);
			}

			// Force_MOS6581
			if (auto it = std::find_if(defaults.begin(), defaults.end(), [](const Settings::Option& opt) { return opt.name == AppSettings::ID::DefaultSidModel; }); it != defaults.end())
			{
				it->UpdateValue(static_cast<int>(CustomPreset_DefaultSidModel::Force_MOS6581), true);
			}

			#pragma endregion

			return defaults;
		}

		std::vector<Option> GetDefaultSettings() const override
		{
			return GetDefaultSettingsStatic();
		}
	};
}
