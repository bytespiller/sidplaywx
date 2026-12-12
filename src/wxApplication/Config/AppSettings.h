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

#include "../Settings/SettingsBase.h"
#include "../UIElements/CompositeSeekBar.h"
#include "../UIElements/RepeatModeButton.h"

namespace Settings
{
	static constexpr bool DEFAULT = true;

	class AppSettings : public SettingsBase
	{
	public:
		struct ID
		{
			// Prefs
			static constexpr const char* const AudioOutputDevice = "AudioOutputDevice";
			static constexpr const char* const LowLatency = "LowLatency";
			static constexpr const char* const OutChannels = "OutChannels";
			static constexpr const char* const VirtualStereoSpeakerDistance = "VirtualStereoSpeakerDistance";
			static constexpr const char* const VirtualStereoSideVolumeFactor = "VirtualStereoSideVolumeFactor";
			static constexpr const char* const VirtualStereoMultiSid = "VirtualStereoMultiSid";

			static constexpr const char* const PanMatrix_2Sid_FirstLeft = "PanMatrix_2Sid_FirstLeft";
			static constexpr const char* const PanMatrix_2Sid_FirstRight = "PanMatrix_2Sid_FirstRight";
			static constexpr const char* const PanMatrix_2Sid_SecondLeft = "PanMatrix_2Sid_SecondLeft";
			static constexpr const char* const PanMatrix_2Sid_SecondRight = "PanMatrix_2Sid_SecondRight";

			static constexpr const char* const PanMatrix_3Sid_FirstLeft = "PanMatrix_3Sid_FirstLeft";
			static constexpr const char* const PanMatrix_3Sid_FirstRight = "PanMatrix_3Sid_FirstRight";
			static constexpr const char* const PanMatrix_3Sid_SecondLeft = "PanMatrix_3Sid_SecondLeft";
			static constexpr const char* const PanMatrix_3Sid_SecondRight = "PanMatrix_3Sid_SecondRight";
			static constexpr const char* const PanMatrix_3Sid_ThirdLeft = "PanMatrix_3Sid_ThirdLeft";
			static constexpr const char* const PanMatrix_3Sid_ThirdRight = "PanMatrix_3Sid_ThirdRight";

			static constexpr const char* const PreRenderEnabled = "PreRenderEnabled";
			static constexpr const char* const AutoPlay = "AutoPlay";
			static constexpr const char* const SongFallbackDuration = "SongFallbackDuration";
			static constexpr const char* const SkipShorter = "SkipShorter";
			static constexpr const char* const PopSilencer = "PopSilencer";
			static constexpr const char* const DragDropMode = "DragDropMode";

			static constexpr const char* const RepeatMode = "RepeatMode";
			static constexpr const char* const RepeatModeIncludeSubsongs = "RepeatModeIncludeSubsongs";
			static constexpr const char* const RepeatModeDefaultSubsong = "RepeatModeDefaultSubsong";

			static constexpr const char* const SystemTheme = "SystemTheme";
			static constexpr const char* const SelectionFollowsPlayback = "SelectionFollowsPlayback";
			static constexpr const char* const AutoExpandSubsongs = "AutoExpandSubsongs";
			static constexpr const char* const TaskbarProgress = "TaskbarProgress";

			static constexpr const char* const SonglengthsPath = "SonglengthsPath";
			static constexpr const char* const SonglengthsTrim = "SonglengthsTrim";
			static constexpr const char* const StilPath = "StilPath";

			static constexpr const char* const DefaultC64Model = "DefaultC64Model";
			static constexpr const char* const DefaultSidModel = "DefaultSidModel";
			static constexpr const char* const UseNtscForMus = "UseNtscForMus";
			static constexpr const char* const NoiseLevel = "NoiseLevel";

			static constexpr const char* const FilterCurve6581 = "FilterCurve6581";
			static constexpr const char* const FilterRange6581 = "FilterRange6581";
			static constexpr const char* const FilterCurve8580 = "FilterCurve8580";

			static constexpr const char* const CombinedWaveformsStrength = "CombinedWaveformsStrength";
			static constexpr const char* const WaveOffset6581 = "WaveOffset6581";

			static constexpr const char* const Old6581caps = "Old6581caps";
			static constexpr const char* const StrongPS = "StrongPS";
			static constexpr const char* const DigiBoost = "DigiBoost";

			static constexpr const char* const RomKernalPath = "RomKernalPath";
			static constexpr const char* const RomBasicPath = "RomBasicPath";
			static constexpr const char* const RomChargenPath = "RomChargenPath";

			static constexpr const char* const RememberPlaylist = "RememberPlaylist";
			static constexpr const char* const MediaKeys = "MediaKeys";
			static constexpr const char* const SingleInstance = "SingleInstance";
			static constexpr const char* const RestoreDefaults = "RestoreDefaults";

			// Menu
			static constexpr const char* const StayTopmost = "StayTopmost";
			static constexpr const char* const VisualizationEnabled = "VisualizationEnabled";
			static constexpr const char* const StilInfoEnabled = "StilInfoEnabled";

			// Internal
			static constexpr const char* const Volume = "Volume";
			static constexpr const char* const VolumeControlEnabled = "VolumeControlEnabled";

			static constexpr const char* const LastSongPosition = "LastSongPosition";
			static constexpr const char* const LastSubsongIndex = "LastSubsongIndex";

			static constexpr const char* const MainWindowPosition = "MainWindowPosition";
			static constexpr const char* const MainWindowSize = "MainWindowSize";
			static constexpr const char* const MainWindowMaximized = "MainWindowMaximized";
		};

		enum class OutChannels
		{
			ForceMono,
			Default,
			VirtualStereo
		};

		enum class SystemTheme
		{
			Auto = 0,
			ForceLight = 1,
			ForceDark = 2,
		};

		enum class DragDropMode
		{
			Dual = 0,
			Replace,
			Enqueue,
			Disabled
		};

		enum class DefaultC64Model
		{
			Prefer_PAL = 0,
			Prefer_NTSC,
			Prefer_Old_NTSC,
			Prefer_Drean,
			Prefer_PAL_M,
			Force_PAL,
			Force_NTSC,
			Force_Old_NTSC,
			Force_Drean,
			Force_PAL_M
		};

		enum class DefaultSidModel
		{
			Prefer_MOS6581 = 0,
			Prefer_MOS8580,
			Force_MOS6581,
			Force_MOS8580
		};

		enum class CombinedWaveformsStrength
		{
			AVERAGE,
			WEAK,
			STRONG
		};

		/// @note Don't reinterpret as SidConfig::sid_caps_t, default here is swapped so that the old version's settings.xml remains at library default.
		enum class SidCaps
		{
			New_C470PF,  ///< New 440pF (default)
			Old_C2200PF, ///< Old 2200pF
			Galway_C330PF   ///< "Galway" 330pF
		};

	public:
		AppSettings() :
			SettingsBase("settings.xml")
		{
		}

	public:
#if __WXGTK__
		static constexpr char PREFERRED_DEFAULT_AUDIO_DEVICE_NAME[] = "PulseAudio: Default Sink";
#else
		static constexpr char PREFERRED_DEFAULT_AUDIO_DEVICE_NAME[] = "";
#endif

		static constexpr int NOISE_LEVEL_MIN = 0;
		static constexpr int NOISE_LEVEL_MAX = 8;

		/// @brief Same as GetDefaultSettings()
		static std::vector<Option> GetDefaultSettingsStatic()
		{
			return
			{
				// Prefs
				DefaultOption(ID::AudioOutputDevice, PREFERRED_DEFAULT_AUDIO_DEVICE_NAME),
				DefaultOption(ID::LowLatency, true),
				DefaultOption(ID::OutChannels, static_cast<int>(OutChannels::Default)),
				DefaultOption(ID::VirtualStereoSpeakerDistance, 7),
				DefaultOption(ID::VirtualStereoSideVolumeFactor, 0.18),
				DefaultOption(ID::VirtualStereoMultiSid, false),

				DefaultOption(ID::PanMatrix_2Sid_FirstLeft, 1.0),
				DefaultOption(ID::PanMatrix_2Sid_FirstRight, 0.5),
				DefaultOption(ID::PanMatrix_2Sid_SecondLeft, 0.5),
				DefaultOption(ID::PanMatrix_2Sid_SecondRight, 1.0),

				DefaultOption(ID::PanMatrix_3Sid_FirstLeft, 1.0),
				DefaultOption(ID::PanMatrix_3Sid_FirstRight, 0.5),
				DefaultOption(ID::PanMatrix_3Sid_SecondLeft, 1.0),
				DefaultOption(ID::PanMatrix_3Sid_SecondRight, 1.0),
				DefaultOption(ID::PanMatrix_3Sid_ThirdLeft, 0.5),
				DefaultOption(ID::PanMatrix_3Sid_ThirdRight, 1.0),

				DefaultOption(ID::PreRenderEnabled, false),
				DefaultOption(ID::AutoPlay, true),
				DefaultOption(ID::RepeatMode, static_cast<int>(UIElements::RepeatModeButton::RepeatMode::Normal)),
				DefaultOption(ID::RepeatModeIncludeSubsongs, false),
				DefaultOption(ID::RepeatModeDefaultSubsong, true),
				DefaultOption(ID::SongFallbackDuration, 180),
				DefaultOption(ID::SkipShorter, 0),
				DefaultOption(ID::PopSilencer, 100),
				DefaultOption(ID::DragDropMode, static_cast<int>(DragDropMode::Dual)),

				DefaultOption(ID::SystemTheme, static_cast<int>(SystemTheme::Auto)),
				DefaultOption(ID::SelectionFollowsPlayback, true),
				DefaultOption(ID::AutoExpandSubsongs, true),
				DefaultOption(ID::TaskbarProgress, static_cast<int>(UIElements::CompositeSeekBar::TaskbarProgressOption::Enabled)),

				DefaultOption(ID::SonglengthsPath, ""),
				DefaultOption(ID::SonglengthsTrim, 0),
				DefaultOption(ID::StilPath, ""),

				DefaultOption(ID::DefaultC64Model, static_cast<int>(DefaultC64Model::Prefer_PAL)),
				DefaultOption(ID::DefaultSidModel, static_cast<int>(DefaultSidModel::Prefer_MOS6581)),
				DefaultOption(ID::CombinedWaveformsStrength, static_cast<int>(CombinedWaveformsStrength::AVERAGE)),
				DefaultOption(ID::UseNtscForMus, true),
				DefaultOption(ID::NoiseLevel, 5),

				DefaultOption(ID::FilterCurve6581, 0.5),
				DefaultOption(ID::FilterRange6581, 0.5),
				DefaultOption(ID::FilterCurve8580, 0.5),

				DefaultOption(ID::WaveOffset6581, 0.0),

				DefaultOption(ID::Old6581caps, static_cast<int>(SidCaps::New_C470PF)),
				DefaultOption(ID::StrongPS, false),
				DefaultOption(ID::DigiBoost, false),

				DefaultOption(ID::RomKernalPath, ""),
				DefaultOption(ID::RomBasicPath, ""),
				DefaultOption(ID::RomChargenPath, ""),

				DefaultOption(ID::RememberPlaylist, true),
				DefaultOption(ID::MediaKeys, true),
				DefaultOption(ID::SingleInstance, 1),
				RuntimeOption(ID::RestoreDefaults, false, DEFAULT), // RuntimeOption

				// Menu
				DefaultOption(ID::StayTopmost, false),
				DefaultOption(ID::VisualizationEnabled, true),
				DefaultOption(ID::StilInfoEnabled, true),

				// Internal
				DefaultOption(ID::Volume, 100),
				DefaultOption(ID::VolumeControlEnabled, true),
				DefaultOption(ID::LastSongPosition, 0),
				DefaultOption(ID::LastSubsongIndex, 0),

				DefaultOption(ID::MainWindowPosition, ""),
				DefaultOption(ID::MainWindowSize, ""),
				DefaultOption(ID::MainWindowMaximized, false),
			};
		}

		std::vector<Option> GetDefaultSettings() const override
		{
			return GetDefaultSettingsStatic();
		}
	};
}
