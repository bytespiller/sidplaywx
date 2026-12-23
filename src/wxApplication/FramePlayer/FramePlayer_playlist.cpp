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

#include "FramePlayer.h"
#include "ElementsPlayer.h"
#include "../MyApp.h"
#include "../Config/AppSettings.h"
#include "../Config/UIStrings.h"
#include "../Helpers/HelpersWx.h"
#include "../UIElements/Playlist/Components/PlaylistModel.h"
#include "../../Util/Const.h"
#include "../../PlaybackController/PlaybackWrappers/Input/SidDecoder/TuneUtil.h"

namespace
{
    /// @brief └
    constexpr int BOX_CHAR_L = 0x2514;

    /// @brief ├
    constexpr int BOX_CHAR_VERT_RIGHT = 0x251C;
}

std::vector<wxString> FramePlayer::GetCurrentPlaylistFilePaths(bool includeBlacklistedSongs)
{
    const PlaylistTreeModelNodePtrArray& songs = _ui->treePlaylist->GetSongs();

    std::vector<wxString> fileList;
    fileList.reserve(songs.size());

    for (const PlaylistTreeModelNodePtr& node : songs)
    {
        if (!includeBlacklistedSongs && node->GetTag() == PlaylistTreeModelNode::ItemTag::Blacklisted)
        {
            continue;
        }

        fileList.emplace_back(node->filepath);
    }

    return fileList;
}

void FramePlayer::DiscoverFilesAndSendToPlaylist(const wxArrayString& rawPaths, bool clearPrevious, bool autoPlayFirstImmediately)
{
    if (_exitingApplication) // In case the user clicked Close while adding lots of files.
    {
        return;
    }

    wxBeginBusyCursor();
    SetStatusText(Strings::FramePlayer::STATUS_DISCOVERING_FILES, 2); // TODO

    const wxArrayString& validFileList = Helpers::Wx::Files::GetValidFiles(rawPaths);
    if (!validFileList.IsEmpty())
    {
        if (_addingFilesToPlaylist)
        {
            _enqueuedFiles.reserve(_enqueuedFiles.GetCount() + validFileList.GetCount());
            for (auto& item : validFileList)
            {
                _enqueuedFiles.Add(item);
            }
        }
        else
        {
            SendFilesToPlaylist(validFileList, clearPrevious, autoPlayFirstImmediately);
        }
    }

    UpdateUiState();
    wxEndBusyCursor();
    SetCursor(*wxSTANDARD_CURSOR); // Workaround the wx issue where the busy cursor doesn't properly update until the mouse is moved.
}

void FramePlayer::SendFilesToPlaylist(const wxArrayString& files, bool clearPrevious, bool autoPlayFirstImmediately)
{
    //wxWindowDisabler disabler;
    //wxBusyCursor busyCursor;

    _addingFilesToPlaylist = true;

    if (clearPrevious)
    {
        _app.StopPlayback();
        _app.UnloadActiveTune();

        SetStatusText(Strings::FramePlayer::STATUS_CLEARING_PLAYLIST, 2); // TODO
        _ui->treePlaylist->Clear();

        UpdateUiState();
        Update();
    }

    const bool skipProblematicOpl = _app.currentSettings->GetOption(Settings::AppSettings::ID::SkipProblematicOplTunes)->GetValueAsBool();
    const bool enabledShortSongSkip = _app.currentSettings->GetOption(Settings::AppSettings::ID::SkipShorter)->GetValueAsInt() > 0;
    bool shouldAutoPlay = (autoPlayFirstImmediately) ? _app.currentSettings->GetOption(Settings::AppSettings::ID::AutoPlay)->GetValueAsBool() : false;

    int processedFilesCount = 0;
    int lastPercentage = -1;
    bool tuneIsValid = false;

    int playableTunesCount = 0; // Not important if it rolls over.
    const PlaybackController& playback = _app.GetPlaybackInfo();

    uint8_t throttledYieldCounter = 0;

    for (const wxString& filepath : files)
    {
        ++processedFilesCount;

        if (!_ui->treePlaylist->IsEmpty())
        {
            const wxString& lastMainSongmusCompanionStrFilePath = _ui->treePlaylist->GetSongs().at(_ui->treePlaylist->GetSongs().size() - 1)->musCompanionStrFilePath;
            if (!lastMainSongmusCompanionStrFilePath.IsEmpty() && wxFileName(filepath).GetFullPath().IsSameAs(lastMainSongmusCompanionStrFilePath, false))
            {
                continue; // Skip the duplicate STR file (MUS+STR already loaded in pair).
            }
        }

        const int totalFiles = files.GetCount() + _enqueuedFiles.GetCount();
        const float totalFilesFloat = static_cast<float>(totalFiles);

        // Progress percentage display ------------------------
        const int currentPercentage = static_cast<int>((processedFilesCount / totalFilesFloat) * 100.0f);
        if (currentPercentage != lastPercentage) // SetStatusText calls are expensive.
        {
            const wxString textAddingFilesWithCount = wxString::Format(Strings::FramePlayer::STATUS_ADDING_FILES_WITH_COUNT, totalFiles);
            SetStatusText(wxString::Format("%s (%i%%)", textAddingFilesWithCount, currentPercentage), 2);
        }
        lastPercentage = currentPercentage;

        // Inspect the tune  -------
        std::unique_ptr<SidTune> inspectTune = nullptr;

        {
            const std::unique_ptr<BufferHolder>& infoTuneBufferHolder = (Helpers::Wx::Files::IsWithinZipFile(filepath))
                    ? Helpers::Wx::Files::GetFileContentFromZip(filepath)
                    : Helpers::Wx::Files::GetFileContentFromDisk(filepath);

            inspectTune = (infoTuneBufferHolder != nullptr) ? std::make_unique<SidTune>(infoTuneBufferHolder->buffer[0], infoTuneBufferHolder->size[0]) : nullptr;
            tuneIsValid = inspectTune != nullptr && inspectTune->getStatus() && !(skipProblematicOpl && inspectTune->getInfo()->fmOpl());
        }

        if (tuneIsValid)
        {
            // Tune title
            wxString songTitle(TuneUtil::GetTuneInfoString(*inspectTune, TuneUtil::SongInfoCategory::Title));
            {
                if (songTitle.IsEmpty()) [[unlikely]] // Fallback/MUS file (rare situation)
                {
                    songTitle = wxFileNameFromPath(filepath);
                }

                wxString songTitleAddendum = (inspectTune->getInfo()->fmOpl()) ? " [OPL]" : wxGetEmptyString();
                const int sidsNeeded = inspectTune->getInfo()->sidChips();
                songTitleAddendum += (sidsNeeded > 1) ? wxString::Format(" [%iSID]", sidsNeeded) : wxGetEmptyString();

                songTitle.Append(songTitleAddendum);
            }

            // Subsongs count
            const int defaultSubsong = inspectTune->getInfo()->startSong();
            int totalSubsongs = inspectTune->getInfo()->songs();

            // Tune ROM requirement
            const TuneUtil::RomRequirement romRequirement = TuneUtil::GetTuneRomRequirement(*inspectTune);
            const bool playable = playback.IsRomLoaded(romRequirement);

            // Add main song node to playlist tree
            PlaylistTreeModelNode* mainSongNodeNew = nullptr;

            const Songlengths::HvscInfo& hvscInfoMain = TryGetHvscInfo(inspectTune->createMD5New());

            {
                const wxString author = Helpers::Wx::StringFromWin1252(TuneUtil::GetTuneInfoString(*inspectTune, TuneUtil::SongInfoCategory::Author));
                const wxString copyright = Helpers::Wx::StringFromWin1252(TuneUtil::GetTuneInfoString(*inspectTune, TuneUtil::SongInfoCategory::Released));

                // Determine ROM requirement
                PlaylistTreeModelNode::RomRequirement nodeRom = PlaylistTreeModelNode::RomRequirement::None;
                switch (romRequirement)
                {
                    case TuneUtil::RomRequirement::None:
                        nodeRom = PlaylistTreeModelNode::RomRequirement::None;
                        break;
                    case TuneUtil::RomRequirement::BasicRom:
                        nodeRom = PlaylistTreeModelNode::RomRequirement::BasicRom;
                        break;
                    case TuneUtil::RomRequirement::R64:
                        nodeRom = PlaylistTreeModelNode::RomRequirement::R64;
                        break;
                    default:
                        wxMessageBox(Strings::Internal::UNHANDLED_SWITCH_CASE); // throwing doesn't work properly with release mode wxWidgets
                        throw(Strings::Internal::UNHANDLED_SWITCH_CASE);
                }

                #pragma region Detect MUS+STR pair

                wxString musCompanionStrFilePath;

                const bool musFileType = filepath.Lower().EndsWith(".mus");
                if (musFileType)
                {
                    // Check if the companion STR file exists as well, and load it in pair (MUS+STR)
                    wxFileName extraStrFilePath(filepath);
                    extraStrFilePath.SetExt("str");

                    const bool exists =
                        (Helpers::Wx::Files::IsWithinZipFile(extraStrFilePath.GetFullPath()) && Helpers::Wx::Files::FileExistsInZipArchive(extraStrFilePath.GetFullPath())) ||
                        (extraStrFilePath.FileExists());

                    if (exists)
                    {
                        musCompanionStrFilePath = extraStrFilePath.GetFullPath();
                        totalSubsongs = 3; // Add as fake subsongs so that individual MUS+STR components can be selected by the user if so desired.
                    }
                }

                #pragma endregion

                uint_least32_t duration = hvscInfoMain.duration;
                if (const uint_least32_t embeddedDuration = inspectTune->getInfo()->songLength(1))
                {
                    duration = embeddedDuration;
                }

                mainSongNodeNew = &_ui->treePlaylist->AddMainSong(Helpers::Wx::StringFromWin1252(songTitle.ToStdString()), filepath, defaultSubsong, duration, hvscInfoMain.hvscPath, hvscInfoMain.md5, inspectTune->getInfo()->fmOpl(), author, copyright, nodeRom, playable, musCompanionStrFilePath);
            }

            if (playable)
            {
                ++playableTunesCount;
            }

            // Add any subsongs to playlist tree
            if (totalSubsongs > 1)
            {
                std::vector<uint_least32_t> subsongDurations;
                subsongDurations.reserve(totalSubsongs);

                // Determine durations
                for (int i = 1; i <= totalSubsongs; ++i)
                {
                    uint_least32_t duration = 0;
                    if (const uint_least32_t embeddedDuration = inspectTune->getInfo()->songLength(i))
                    {
                        duration = embeddedDuration;
                    }
                    else
                    {
                        duration = TryGetHvscInfo(hvscInfoMain.md5, i).duration; // More expensive so we else it.
                    }

                    subsongDurations.emplace_back(duration);
                }

                // Determine subsong titles (from STIL where possible)
                std::vector<wxString> subsongTitles;
                subsongTitles.reserve(totalSubsongs);

                const bool singleFileTune = mainSongNodeNew->musCompanionStrFilePath.IsEmpty();
                if (singleFileTune) // Normal (or standalone MUS) tune
                {
                    const Stil::Info info(_stilInfo.Get(mainSongNodeNew->hvscPath.ToStdString())); // Blank if unavailable.
                    for (int i = 1; i <= totalSubsongs; ++i)
                    {
                        const int boxChar = (i < totalSubsongs) ? BOX_CHAR_VERT_RIGHT : BOX_CHAR_L;

                        const std::string& __name = info.GetFieldAsString(info.names, i);
                        const std::string& nameOrTitle = (!__name.empty())
                            ? __name  // STIL name if available (preferred, shorter)
                            : info.GetFieldAsString(info.titles, i); // STIL title (when available)

                        if (!nameOrTitle.empty())
                        {
                            subsongTitles.emplace_back(wxString::Format("%c %s %i: %s", boxChar, Strings::PlaylistTree::SUBSONG, i, Helpers::Wx::StringFromWin1252(nameOrTitle)));
                        }
                        else // Generic subsong title
                        {
                            subsongTitles.emplace_back(wxString::Format("%c %s %i", boxChar, Strings::PlaylistTree::SUBSONG, i));
                        }
                    }
                }
                else // MUS+STR tune
                {
                    subsongTitles.emplace_back(wxString::Format("%c %s", BOX_CHAR_VERT_RIGHT, mainSongNodeNew->title.Mid(0, mainSongNodeNew->title.Length() - 4) + " [MUS+STR]"));
                    subsongTitles.emplace_back(wxString::Format("%c %s", BOX_CHAR_VERT_RIGHT, mainSongNodeNew->title));
                    subsongTitles.emplace_back(wxString::Format("%c %s", BOX_CHAR_L, mainSongNodeNew->title.Mid(0, mainSongNodeNew->title.Length() - 4) + ".str"));
                }

                // Add subsongs
                _ui->treePlaylist->AddSubsongs(subsongDurations, subsongTitles, *mainSongNodeNew);

                if (!singleFileTune) // MUS+STR tune
                {
                    _ui->treePlaylist->SetItemTag(mainSongNodeNew->GetSubsong(2), PlaylistTreeModelNode::ItemTag::MUS_StandaloneMus, {});
                    _ui->treePlaylist->SetItemTag(mainSongNodeNew->GetSubsong(3), PlaylistTreeModelNode::ItemTag::MUS_StandaloneStr, {});
                }
            }

            // One tune (with any subsongs) added -----------------

            if (playable && enabledShortSongSkip) // Tag short songs
            {
                UpdateIgnoredSong(*mainSongNodeNew);
            }
            else // Apply Normal tag and ROM requirement icons/styling
            {
                _ui->treePlaylist->SetItemTag(*mainSongNodeNew, PlaylistTreeModelNode::ItemTag::Normal, true);
            }

            // Auto-play
            if (shouldAutoPlay)
            {
                const PlaylistTreeModelNode* subsongItemData = _ui->treePlaylist->GetEffectiveInitialSubsong(*mainSongNodeNew);
                if (subsongItemData != nullptr) // Can be nullptr if the main song is not playable (e.g., missing ROM).
                {
                    if (subsongItemData->oplProblematic)
                    {
                        shouldAutoPlay = false;
                    }
                    else
                    {
                        shouldAutoPlay = subsongItemData->GetTag() != PlaylistTreeModelNode::ItemTag::Normal || !TryPlayPlaylistItem(*mainSongNodeNew);
                    }
                }
            }
        }

        if (playableTunesCount == 2)
        {
            UpdateUiState(); // Simply to enable the "next song" button immediately while still adding lots of files.
            wxYield();
        }

        // Update the UI in the interim (sparingly as the wxYield causes a tremendous slowdown)
        {
            if (throttledYieldCounter == 0 || throttledYieldCounter >= 100) // 255 max
            {
                throttledYieldCounter = 0;
                UpdatePlaylistPositionLabel();
                wxYield(); // Also must be before the HasFocus() call because not even that updates otherwise!
            }

            ++throttledYieldCounter;
        }

        if (_exitingApplication || !_addingFilesToPlaylist) // In case the user clicked Close (or cleared the playlist) while adding lots of files. This should be checked immediately after any wxYield.
        {
            return;
        }
    }

    // All tunes added ----------------------------------------
    if (!_enqueuedFiles.IsEmpty())
    {
        wxArrayString moreFiles(_enqueuedFiles);
        _enqueuedFiles.Clear();
        _enqueuedFiles.Shrink();
        SendFilesToPlaylist(moreFiles, false, false); // Process another batch of enqueued files.
    }
    else // All enqueued files processed.
    {
        _addingFilesToPlaylist = false;
        PadColumnsWidth();
    }
}

void FramePlayer::PadColumnsWidth()
{
    // Pad the Title, Author and Copyright column widths a little because the bold text takes up some extra width so the text could become cutoff when hard-selected.
    _ui->treePlaylist->AutoFitTextColumn(PlaylistTreeModel::ColumnId::Title);
    _ui->treePlaylist->AutoFitTextColumn(PlaylistTreeModel::ColumnId::Author);
    _ui->treePlaylist->AutoFitTextColumn(PlaylistTreeModel::ColumnId::Copyright);
}

void FramePlayer::UpdateIgnoredSongs(PassKey<FramePrefs>)
{
    UpdateIgnoredSongs();
}

void FramePlayer::UpdateIgnoredSongs()
{
    for (const PlaylistTreeModelNodePtr& songNode : _ui->treePlaylist->GetSongs())
    {
        UpdateIgnoredSong(*songNode.get());
    }

    UpdateUiState();
}

void FramePlayer::UpdateIgnoredSong(PlaylistTreeModelNode& mainSongNode)
{
    const uint_least32_t skipDurationThreshold = static_cast<uint_least32_t>(_app.currentSettings->GetOption(Settings::AppSettings::ID::SkipShorter)->GetValueAsInt() * Const::MILLISECONDS_IN_SECOND);
    const uint_least32_t fallbackDuration = static_cast<uint_least32_t>(_app.currentSettings->GetOption(Settings::AppSettings::ID::SongFallbackDuration)->GetValueAsInt() * Const::MILLISECONDS_IN_SECOND);

    const PlaylistTreeModelNodePtrArray& subNodes = mainSongNode.GetChildren();

    // Subsongs
    for (const PlaylistTreeModelNodePtr& subsongNode : subNodes)
    {
        if (subsongNode->GetTag() == PlaylistTreeModelNode::ItemTag::MUS_StandaloneMus || subsongNode->GetTag() == PlaylistTreeModelNode::ItemTag::MUS_StandaloneStr)
        {
            continue;
        }

        const uint_least32_t relevantSubsongDuration = (subsongNode->duration == 0) ? fallbackDuration : subsongNode->duration;
        const bool durationIsShort = skipDurationThreshold > 0 && (relevantSubsongDuration < skipDurationThreshold);

        const PlaylistTreeModelNode::ItemTag tag = (durationIsShort) ? PlaylistTreeModelNode::ItemTag::ShortDuration : PlaylistTreeModelNode::ItemTag::Normal;
        _ui->treePlaylist->SetItemTag(*subsongNode.get(), tag);
    }

    // Main song
    {
        bool mainSongDurationIsShort = false;

        if (mainSongNode.GetSubsongCount() == 0)
        {
            const uint_least32_t relevantSingleSongDuration = (mainSongNode.duration == 0) ? fallbackDuration : mainSongNode.duration;
            mainSongDurationIsShort = skipDurationThreshold > 0 && (relevantSingleSongDuration < skipDurationThreshold);
        }
        else
        {
            const bool allSubsongsAreShort = std::all_of(subNodes.cbegin(), subNodes.cend(), [](const PlaylistTreeModelNodePtr& subNode)
            {
                return subNode->GetTag() == PlaylistTreeModelNode::ItemTag::ShortDuration;
            });

            mainSongDurationIsShort = allSubsongsAreShort;
        }

        const PlaylistTreeModelNode::ItemTag tag = (mainSongDurationIsShort) ? PlaylistTreeModelNode::ItemTag::ShortDuration : PlaylistTreeModelNode::ItemTag::Normal;
        _ui->treePlaylist->SetItemTag(mainSongNode, tag);
    }
}

long FramePlayer::GetEffectiveSongDuration(const PlaylistTreeModelNode& node) const
{
    long effectiveDuration = static_cast<long>(node.duration);
    if (effectiveDuration == 0)
    {
        effectiveDuration = _app.currentSettings->GetOption(Settings::AppSettings::ID::SongFallbackDuration)->GetValueAsInt() * Const::MILLISECONDS_IN_SECOND;
    }

    return effectiveDuration;
}

Songlengths::HvscInfo FramePlayer::TryGetHvscInfo(const char* md5, int subsong) const
{
    if (!_sidDatabase.IsLoaded())
    {
        //throw std::runtime_error("Database wasn't loaded!");
        return Songlengths::HvscInfo(); // Dummy
    }

    return _sidDatabase.GetHvscInfo(md5, subsong);
}