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

#include "SidMixer.h"
#include "TuneUtil.h"
#include "../../IBufferWriter.h"
#include "../../../Util/RomUtil.h"

#include <sidplayfp/SidInfo.h>
#include <sidplayfp/sidplayfp.h>
#include <sidplayfp/SidTune.h>
#include <sidplayfp/builders/residfp.h>

#include <filesystem>
#include <memory>
#include <vector>

struct SidTuneEx
{
    SidTuneEx() = delete;

    /// @brief Deprecated libsidplayfp-native loading constructor (no unicode paths supported).
    [[deprecated]]
    SidTuneEx(const std::filesystem::path& filePath) :
        filepath(filePath), // Full path here rather than just a file name.
        instance(filePath.generic_string().c_str())
    {}

    /// @brief Data-from-buffer constructor.
    SidTuneEx(const std::filesystem::path& filePath, const uint_least8_t* oneFileFormatSidtune, uint_least32_t sidtuneLength) :
        filepath(filePath),
        instance(oneFileFormatSidtune, sidtuneLength)
    {}

    /// @brief MUS/STR constructor.
    SidTuneEx(SidTune::LoaderFunc loader, const std::filesystem::path& filePath, const char** fileNameExt) :
        filepath(filePath),
        instance(loader, filePath.generic_string().c_str(), fileNameExt)
    {}

    const std::filesystem::path filepath;

    /// @brief SidTune instance getter.
    SidTune& get()
    {
        return instance;
    }

private:
    SidTune instance;
};

class SidDecoder : public IBufferWriter
{
public:
    struct FilterConfig
    {
        FilterConfig() = delete;
        FilterConfig(SidConfig::sid_cw_t aCombinedWaveformsStrength, double aFilter6581Curve, double aFilter6581Range, double aFilter8580Curve, double aWaveOffset6581, SidConfig::sid_caps_t aEnableOld6581caps, int aNoiseLevel, bool aZeroXY) :
            combinedWaveformsStrength(aCombinedWaveformsStrength),
            filter6581Curve(aFilter6581Curve),
            filter6581Range(aFilter6581Range),
            filter8580Curve(aFilter8580Curve),
            waveOffset6581(aWaveOffset6581),
            enableOld6581caps(aEnableOld6581caps),
            noiseLevel(aNoiseLevel),
            zeroXY(aZeroXY)
        {
        }

        const SidConfig::sid_cw_t combinedWaveformsStrength;
        const double filter6581Curve;
        const double filter6581Range;
        const double filter8580Curve;
        const double waveOffset6581;
        const SidConfig::sid_caps_t enableOld6581caps;
        const int noiseLevel;
        const bool zeroXY;
    };

    using SidVoicesEnabledStatus = std::vector< std::vector<bool> >; // Not using the std::bitset, the code becomes messy, not worth it!
    using SidFiltersEnabledStatus = std::vector<bool>;

public:
    explicit SidDecoder(bool forceMonoMixing);
    SidDecoder(SidDecoder&) = delete;
    ~SidDecoder();

public:
    bool TryFillBuffer(void* buffer, unsigned long framesPerBuffer) override;

public:
    // Needed for playback. Can be skipped if intending to just read tunes' info.
    bool TryInitEmulation(const SidConfig& sidConfig, const FilterConfig& filterConfig, bool useNtscForMus, int outChannels);

    RomUtil::RomStatus TrySetRoms(const std::filesystem::path& pathKernal, const std::filesystem::path& pathBasic, const std::filesystem::path& pathChargen);

    [[deprecated("Unicode paths not supported for filepath variant, rather use the oneFileFormatSidtune variant and do custom file loading.")]]
    bool TryLoadSong(const std::filesystem::path& filePath, unsigned int subsong = 0);

    /// @brief A simple fast loader for single-file tunes (e.g., PSID, MUS without STR etc.).
    bool TryLoadSong(const std::filesystem::path& fileName, const uint_least8_t* oneFileFormatSidtune, uint_least32_t sidtuneLength, unsigned int subsong = 0);

    /// @brief A special loader for proper support of the MUS+STR. Doesn't perform disk access.
    bool TryLoadMusStrSong(const std::filesystem::path& fileName, const uint_least8_t* musData, uint_least32_t musDataLength, const uint_least8_t* strData = nullptr, uint_least32_t strDataLength = 0);

    bool TrySetSubsong(unsigned int subsong);

    bool WillUseNtscForMus() const;

    /// @brief Gets the current playback time position in milliseconds. Playback buffer size affects the returned value and is typically some milliseconds in the future.
    uint_least32_t GetTime() const;

    int GetCurrentSubsong() const;
    int GetDefaultSubsong() const;
    int GetTotalSubsongs() const;

    std::string GetCurrentTuneInfoString(TuneUtil::SongInfoCategory category) const;
    std::string GetCurrentTuneMusComments() const;

    const SidTuneInfo& GetCurrentSongInfo() const;
    TuneUtil::RomRequirement GetCurrentSongRomRequirement() const;
    int GetCurrentTuneSidChipsRequired() const;
    bool IsFmOplInstalled() const;

    // Calculates the MD5 hash of the current tune. Returns 0 if no tune is loaded.
    const char* CalcCurrentTuneMd5() const;

    const SidInfo& GetEngineInfo() const;
    const SidVoicesEnabledStatus& GetSidVoicesEnabledStatus() const;
    const SidFiltersEnabledStatus& GetSidFiltersEnabledStatus() const;
    const SidConfig& GetSidConfig() const;
    const FilterConfig& GetFilterConfig() const;

    void SeekTo(uint_least32_t timeMs, const SeekStatusCallback& callback);

    void ToggleVoice(unsigned int sidNum, unsigned int voice, bool enable);
    void ToggleFilter(unsigned int sidNum, bool enable);

    void MuteOpl(bool mute = true);
	bool IsOplMuted() const;

    void EnableAllVoicesAndFilters();

    /// @brief Returns true if calling this effected a change, false if no-op (e.g., want mono, already mono).
    bool ForceMonoMixing(bool force = true);
    bool IsForcingMonoMixing() const;

    void UnloadActiveTune();

private:
    void PrepareLoadSong();

    // Applies the SidVoicesEnabledStatus and SidFiltersEnabledStatus to SIDs.
    void ApplyCanonicalVoiceAndFilterStates();

    // Determines SID pans (OPL is taken into account downstream)
    std::vector<SidTuneInfo::pan_t> DetermineSidPans() const;

private:
    bool _useNtscForMus = false;
    bool _seeking = false;
    int _outChannels = 0;
    bool _forceMonoMixing = false;
    std::unique_ptr<SidMixer> _mixer;
    SidConfig _sidConfigCache;
    std::unique_ptr<FilterConfig> _filterConfigCache;
    SidVoicesEnabledStatus _sidVoicesEnabledStatus;
    SidFiltersEnabledStatus _sidFiltersEnabledStatus;
    bool _muteOpl;
    sidplayfp _sidEngine;
    std::unique_ptr<SidTuneEx> _tune;
    ReSIDfpBuilder _rs;
};
