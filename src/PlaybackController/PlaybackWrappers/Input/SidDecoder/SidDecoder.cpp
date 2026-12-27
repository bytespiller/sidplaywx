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

#include "SidDecoder.h"

#include "SidConst.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

namespace MusLoadHelper
{
    static constexpr std::string_view EXTENSION_MUS = ".mus";
    static constexpr std::string_view EXTENSION_STR = ".str";
    static const char* fileNameExt[] = { MusLoadHelper::EXTENSION_MUS.data(), MusLoadHelper::EXTENSION_STR.data() };

    struct Data
    {
        std::filesystem::path fileName;
        const uint_least8_t* musData = nullptr;
        uint_least32_t musDataLength = 0;
        const uint_least8_t* strData = nullptr;
        uint_least32_t strDataLength = 0;
    } _data;

    static bool IsMusFormat(std::filesystem::path fileName)
    {
        std::string lowerCaseExtension(fileName.extension().string());
        std::transform(lowerCaseExtension.begin(), lowerCaseExtension.end(), lowerCaseExtension.begin(), [](unsigned char c){ return std::tolower(c); });
        return lowerCaseExtension == EXTENSION_MUS || lowerCaseExtension == EXTENSION_STR;
    }

    static void Begin(std::filesystem::path fileName, const uint_least8_t* musData, uint_least32_t musDataLength, const uint_least8_t* strData, uint_least32_t strDataLength)
    {
		MusLoadHelper::_data = Data
		{
			fileName = fileName,
			musData = musData,
			musDataLength = musDataLength,
			strData = strData,
			strDataLength = strDataLength
		};
    }

    /// @brief Called by the libsidplayfp's SidTune::Load(LoaderFunc...)
    static void ProvideFileData(const char* aFileName, std::vector<uint8_t>& bufferRef)
    {
        std::filesystem::path fileName(aFileName);

        // Sanity checks
        if (MusLoadHelper::_data.fileName.empty())
        {
            throw std::runtime_error("No data to provide.");
        }

        if (fileName.stem() != MusLoadHelper::_data.fileName.stem())
        {
            throw std::runtime_error("File mismatch.");
        }

        // Provide file data
        std::string lowerCaseExtension = fileName.extension().string();
        std::transform(lowerCaseExtension.begin(), lowerCaseExtension.end(), lowerCaseExtension.begin(), [](unsigned char c){ return std::tolower(c); });

        if (lowerCaseExtension == MusLoadHelper::EXTENSION_MUS)
        {
            bufferRef.assign(MusLoadHelper::_data.musData, MusLoadHelper::_data.musData + MusLoadHelper::_data.musDataLength);
        }
        else if (lowerCaseExtension == MusLoadHelper::EXTENSION_STR)
        {
            bufferRef.assign(MusLoadHelper::_data.strData, MusLoadHelper::_data.strData + MusLoadHelper::_data.strDataLength);
        }
    }

    static void End()
    {
        _data = Data();
    }
};

namespace
{
    // Load ROM dump from file. Allocate the buffer if file exists, otherwise return 0.
    char* loadRom(const std::filesystem::path& path, size_t romSize)
    {
        char* buffer = 0;
        std::ifstream is(path, std::ios::binary);
        if (is.good())
        {
            buffer = new char[romSize];
            is.read(buffer, romSize);
        }
        is.close();
        return buffer;
    }

    constexpr unsigned int LIBSIDPLAYFP_SEEK_CYCLES = 13000; // Roughly 13ms. For seeking, greater value is marginally better for speed. 20k max value is hardcoded in the lib itself, but a smaller one must be used to avoid crash.
}

SidDecoder::SidDecoder(bool forceMonoMixing) :
    _rs(ReSIDfpBuilder("")),
    _forceMonoMixing(forceMonoMixing)
{
}

SidDecoder::~SidDecoder()
{
    _sidEngine.load(0);
}

bool SidDecoder::TryFillBuffer(void* buffer, unsigned long framesPerBuffer)
{
    if (_mixer == nullptr)
    {
        _mixer = std::make_unique<SidMixer>(_sidEngine, _outChannels, DetermineSidPans());
        _mixer->MuteOpl(_muteOpl);
    }

    _mixer->FillBuffer(buffer, framesPerBuffer);
    return true;
}

bool SidDecoder::TryInitEmulation(const SidConfig& sidConfig, const FilterConfig& filterConfig, bool useNtscForMus, int outChannels)
{
    // Configure the engine
    _sidConfigCache = sidConfig;
    _sidConfigCache.sidEmulation = &_rs;

    if (!_sidEngine.config(_sidConfigCache))
    {
        std::cerr << _sidEngine.error() << std::endl;
        return false;
    }

    _filterConfigCache = std::make_unique<FilterConfig>(filterConfig);

    // TODO: see about SidConfig::opl_model_t
    // TODO: see about SidConfig::forceOpl

    _sidEngine.zeroXyHack(_filterConfigCache->zeroXY);

    _rs.filter6581Curve(_filterConfigCache->filter6581Curve);
    _rs.filter6581Range(_filterConfigCache->filter6581Range);
    _rs.filter8580Curve(_filterConfigCache->filter8580Curve);

    _rs.combinedWaveformsStrength(_filterConfigCache->combinedWaveformsStrength);
    _rs.offset6581(_filterConfigCache->waveOffset6581);

    _rs.set6581caps(_filterConfigCache->enableOld6581caps);
    _rs.setNoiseLevel(_filterConfigCache->noiseLevel);

    _useNtscForMus = useNtscForMus;
    _outChannels = outChannels;

    EnableAllVoicesAndFilters();

    return true;
}

RomUtil::RomStatus SidDecoder::TrySetRoms(const std::filesystem::path& pathKernal, const std::filesystem::path& pathBasic, const std::filesystem::path& pathChargen)
{
    char* kernal = loadRom(pathKernal, RomUtil::ROM_SIZE_KERNAL);
    char* basic = loadRom(pathBasic, RomUtil::ROM_SIZE_BASIC);
    char* chargen = loadRom(pathChargen, RomUtil::ROM_SIZE_CHARGEN);

    RomUtil::RomStatus status;
    status.Mark(RomUtil::RomType::Kernal, kernal != 0);
    status.Mark(RomUtil::RomType::Basic, basic != 0);
    status.Mark(RomUtil::RomType::Chargen, chargen != 0);

    _sidEngine.setRoms(
        reinterpret_cast<const uint8_t*>(kernal),
        reinterpret_cast<const uint8_t*>(basic),
        reinterpret_cast<const uint8_t*>(chargen)
    );

    delete[] kernal;
    delete[] basic;
    delete[] chargen;

    return status;
}

void SidDecoder::PrepareLoadSong()
{
    UnloadActiveTune();
}

bool SidDecoder::TryLoadSong(const std::filesystem::path& filePath, unsigned int subsong)
{
    PrepareLoadSong();

    // Load new tune from file
    _tune = std::make_unique<SidTuneEx>(filePath);

    // Do rest
    return TrySetSubsong(subsong);
}

bool SidDecoder::TryLoadSong(const std::filesystem::path& fileName, const uint_least8_t* oneFileFormatSidtune, uint_least32_t sidtuneLength, unsigned int subsong)
{
    PrepareLoadSong();

    // Load new tune from buffer
    _tune = std::make_unique<SidTuneEx>(fileName, oneFileFormatSidtune, sidtuneLength);

    // Do rest
    return TrySetSubsong(subsong);
}

bool SidDecoder::TryLoadMusStrSong(const std::filesystem::path& fileName, const uint_least8_t* musData, uint_least32_t musDataLength, const uint_least8_t* strData, uint_least32_t strDataLength)
{
    PrepareLoadSong();

    // Load new tune from buffer
    MusLoadHelper::Begin(fileName, musData, musDataLength, strData, strDataLength);
    _tune = std::make_unique<SidTuneEx>(MusLoadHelper::ProvideFileData, fileName, MusLoadHelper::fileNameExt);
    MusLoadHelper::End();

    // Do rest
    return TrySetSubsong(0);
}

bool SidDecoder::TrySetSubsong(unsigned int subsong)
{
    // Check if the tune is valid
    if (!_tune->get().getStatus())
    {
        std::cerr << _tune->get().statusString() << std::endl;
        return false;
    }

    // Handle the MUS NTSC option
    if (_useNtscForMus && MusLoadHelper::IsMusFormat(_tune->filepath))
    {
        SidConfig config = _sidEngine.config();
        config.defaultC64Model = SidConfig::c64_model_t::NTSC;
        _sidEngine.config(config); // Apply the NTSC override option.
    }
    else if (_sidConfigCache.defaultC64Model == SidConfig::c64_model_t::NTSC)
    {
        _sidEngine.config(_sidConfigCache); // Undo any previously applied MUS NTSC override option.
    }

    // Select song
    _tune->get().selectSong(subsong);

    // Load tune into engine
    if (!_sidEngine.load(&_tune->get()))
    {
        std::cerr << _sidEngine.error() << std::endl;
        return false;
    }

    // Don't lose transient playback mods when just changing subsongs
    ApplyCanonicalVoiceAndFilterStates();

    _mixer = nullptr;

    return true;
}

bool SidDecoder::WillUseNtscForMus() const
{
    return _useNtscForMus;
}

uint_least32_t SidDecoder::GetTime() const
{
    return _sidEngine.timeMs();
}

int SidDecoder::GetCurrentSubsong() const
{
    return _tune->get().getInfo()->currentSong();
}

int SidDecoder::GetDefaultSubsong() const
{
    return _tune->get().getInfo()->startSong();
}

int SidDecoder::GetTotalSubsongs() const
{
    return _tune->get().getInfo()->songs();
}

std::string SidDecoder::GetCurrentTuneInfoString(TuneUtil::SongInfoCategory category) const
{
    return TuneUtil::GetTuneInfoString(_tune->get(), category);
}

std::string SidDecoder::GetCurrentTuneMusComments() const
{
    static constexpr char SEPARATOR[] = "   ***   ";

    std::string retStr;

    const SidTuneInfo& info = *_tune->get().getInfo();
    const unsigned int count = info.numberOfCommentStrings();

    for (unsigned int i = 0; i < count; ++i)
    {
        std::string curr(info.commentString(i));
        TuneUtil::trimString(curr);

        if (!curr.empty())
        {
            retStr.append(curr + ((i + 1 < count) ? SEPARATOR : ""));
        }
    }

    return retStr;
}

const SidTuneInfo& SidDecoder::GetCurrentSongInfo() const
{
    return *_tune->get().getInfo();
}

TuneUtil::RomRequirement SidDecoder::GetCurrentSongRomRequirement() const
{
    return TuneUtil::GetTuneRomRequirement(_tune->get());
}

int SidDecoder::GetCurrentTuneSidChipsRequired() const
{
    if (_tune != nullptr)
    {
        return _tune->get().getInfo()->sidChips();
    }

    return 0;
}

bool SidDecoder::IsFmOplInstalled() const
{
    return _sidEngine.installedOpl();
}

const char* SidDecoder::CalcCurrentTuneMd5() const
{
    if (_tune == nullptr)
    {
        return 0;
    }

    return _tune->get().createMD5New();
}

const SidInfo& SidDecoder::GetEngineInfo() const
{
    return _sidEngine.info();
}

const SidDecoder::SidVoicesEnabledStatus& SidDecoder::GetSidVoicesEnabledStatus() const
{
    return _sidVoicesEnabledStatus;
}

const SidDecoder::SidFiltersEnabledStatus& SidDecoder::GetSidFiltersEnabledStatus() const
{
    return _sidFiltersEnabledStatus;
}

const SidConfig& SidDecoder::GetSidConfig() const
{
    return _sidEngine.config();
}

const SidDecoder::FilterConfig& SidDecoder::GetFilterConfig() const
{
    return *_filterConfigCache;
}

void SidDecoder::SeekTo(uint_least32_t timeMs, const SeekStatusCallback& callback)
{
    _seeking = true;
    _mixer = nullptr;

    uint_least32_t cTimeMs = _sidEngine.timeMs();
    if (cTimeMs >= timeMs)
    {
        cTimeMs = 0;
        _sidEngine.reset();
    }

    // Disable filters of all SIDs -- yields some speedup when seeking
    const unsigned int maxSids = _sidEngine.info().numberOfSIDs();
    for (unsigned int sid = 0; sid < maxSids; ++sid)
    {
        // Reminder: mustn't disable voices or we risk tune state corruption (https://github.com/libsidplayfp/libsidplayfp/issues/158#issuecomment-5327227731)
        _sidEngine.mute(sid, 3, true); // Digi writes (not real voice)
        _sidEngine.filter(sid, false);
    }

    // Seeking: decode until target timeMs
    bool aborted = false;
    while (cTimeMs < timeMs)
    {
        _sidEngine.play(LIBSIDPLAYFP_SEEK_CYCLES);

        if (callback(cTimeMs, false))
        {
            aborted = true;
            break;
        }

        cTimeMs = _sidEngine.timeMs();
    }

    // Restore explicitly disabled voices back to their canonical state
    ApplyCanonicalVoiceAndFilterStates();

    // Seeking done
    _seeking = false;
    if (!aborted)
    {
        callback(cTimeMs, true);
    }
}

void SidDecoder::ToggleVoice(unsigned int sidNum, unsigned int voice, bool enable)
{
    // Remember as canonical state
    _sidVoicesEnabledStatus.at(sidNum).at(voice) = enable;

    // Apply immediately, unless seeking (the seek operation will do it when finished)
    if (!_seeking)
    {
        _sidEngine.mute(sidNum, voice, !enable); // Reminder: inverted, makes sense due to a "mute" verb.
    }
}

void SidDecoder::ToggleFilter(unsigned int sidNum, bool enable)
{
    // Remember as canonical state
    _sidFiltersEnabledStatus.at(sidNum) = enable;

    // Apply immediately, unless seeking (the seek operation will do it when finished)
    if (!_seeking)
    {
        _sidEngine.filter(sidNum, enable);
    }
}

void SidDecoder::MuteOpl(bool mute)
{
    _muteOpl = mute;
    if (_mixer)
    {
        _mixer->MuteOpl(mute);
    }
}

bool SidDecoder::IsOplMuted() const
{
    return _muteOpl;
}

void SidDecoder::EnableAllVoicesAndFilters()
{
    // Unmute OPL
    _muteOpl = false;

    // Reset the voices enabled status (fourth "voice" is digi samples, added in libsidplayfp v2.10.0)
    _sidVoicesEnabledStatus.assign(SidConst::MAX_CHIPS, {true, true, true, true});

    // Reset the filter enabled status
    _sidFiltersEnabledStatus.assign(_sidVoicesEnabledStatus.size(), true);

    ApplyCanonicalVoiceAndFilterStates();
}

bool SidDecoder::ForceMonoMixing(bool force)
{
    if (_forceMonoMixing == force)
    {
        return false;
    }

    _forceMonoMixing = force;

    if (!_mixer)
    {
        return false; // No active mixer was affected
    }

    const bool wasMono = _mixer->IsChannelMatrixMono();
    _mixer->ApplyChannelMatrix(DetermineSidPans());
    const bool isMono = _mixer->IsChannelMatrixMono();

    return wasMono != isMono;
}

bool SidDecoder::IsForcingMonoMixing() const
{
    return _forceMonoMixing;
}

void SidDecoder::UnloadActiveTune()
{
    if (_tune != nullptr)
    {
        _sidEngine.load(0);
        _tune = nullptr;
    }
}

void SidDecoder::ApplyCanonicalVoiceAndFilterStates()
{
    const unsigned int maxSids = _sidEngine.info().numberOfSIDs();
    for (unsigned int sid = 0; sid < maxSids; ++sid)
    {
        _sidEngine.mute(sid, 0, !_sidVoicesEnabledStatus.at(sid).at(0)); // Voice 1
        _sidEngine.mute(sid, 1, !_sidVoicesEnabledStatus.at(sid).at(1)); // Voice 2
        _sidEngine.mute(sid, 2, !_sidVoicesEnabledStatus.at(sid).at(2)); // Voice 3
        _sidEngine.mute(sid, 3, !_sidVoicesEnabledStatus.at(sid).at(3)); // Digi
        _sidEngine.filter(sid, _sidFiltersEnabledStatus.at(sid));
    }
}

std::vector<SidTuneInfo::pan_t> SidDecoder::DetermineSidPans() const
{
    const SidTuneInfo* const tuneInfo = _tune->get().getInfo();
    const int chips = tuneInfo->sidChips();

    if (_forceMonoMixing || _outChannels < 2)
    {
        return std::vector<SidTuneInfo::pan_t>(chips, SidTuneInfo::pan_t::PAN_CENTER);
    }

    if (tuneInfo->hasPanning()) // PSIDv5
    {
        std::vector<SidTuneInfo::pan_t> pans;
        pans.reserve(chips);
        for (int i = 0; i < chips; ++i)
        {
            pans.emplace_back(tuneInfo->sidPanning(i));
        }
        return pans;
    }

    // Empty vector: PSIDv4 default panning will be used
    return {};
}
