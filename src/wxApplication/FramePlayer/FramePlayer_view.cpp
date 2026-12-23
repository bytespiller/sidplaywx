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
#include "../MyApp.h"
#include "../Config/AppSettings.h"
#include "../Config/UIStrings.h"
#include "../Helpers/HelpersWx.h"
#include "../../Util/Const.h"

#include <wx/tooltip.h>

#include <chrono>
#include <numeric>

void FramePlayer::UpdateUiState()
{
    const bool playlistHasItems = !_ui->treePlaylist->IsEmpty();
    const PlaybackController& playback = _app.GetPlaybackInfo();
    const bool hasSomethingPlayable = playlistHasItems && playback.IsValidSongLoaded();

    _ui->EnablePlaybackControls(hasSomethingPlayable); // Pre enable/disable all.
    if (hasSomethingPlayable)
    {
        // Subsong buttons
        _ui->btnNextSubsong->Enable(_ui->treePlaylist->GetNextSubsong() != nullptr);
        _ui->btnPrevSubsong->Enable(_ui->treePlaylist->GetPrevSubsong() != nullptr);
        _ui->labelSubsong->Enable(playback.GetTotalSubsongs() > 1);

        // Transport buttons
        PlaylistTreeModelNode* const node = _ui->treePlaylist->GetActiveSong();
        _ui->btnNextTrack->Enable(node != nullptr && _ui->treePlaylist->GetNextSong(*node) != nullptr);
        _ui->btnPrevTrack->Enable(node != nullptr && _ui->treePlaylist->GetPrevSong(*node) != nullptr);

        // Other things to refresh regardless of the playback state
        SetStatusText(wxString::Format("%s / %s", playback.GetCurrentTuneSpeedDescription(), playback.GetCurrentTuneChipsDescription()), 1); // TODO
    }

    const PlaybackController::State playbackState = playback.GetState();
    switch (playbackState)
    {
        case PlaybackController::State::Undefined:
            [[fallthrough]]; // to Stopped
        case PlaybackController::State::Stopped:
        {
            UpdatePeriodicDisplays(0);

            _ui->btnPlayPause->SetPlay();
            _ui->btnPlayPause->Enable(hasSomethingPlayable);

            _ui->btnStop->Enable(false);
            _ui->labelTime->Enable(false);

            _ui->compositeSeekbar->ResetPlaybackPosition(0); // Will also auto disable/enable itself.
            _ui->compositeSeekbar->SetTaskbarProgressState(wxTASKBAR_BUTTON_NO_PROGRESS);

            _ui->waveformVisualization->Clear();

#ifdef __WXGTK__
            if (_mpris)
            {
                _mpris->set_playback_status(mpris::PlaybackStatus::Stopped);
            }
#endif
            break;
        }
        case PlaybackController::State::Playing:
        {
            _ui->btnPlayPause->SetPause();

            if (const PlaylistTreeModelNode* const activeSong = _ui->treePlaylist->GetActiveSong())
            {
                _ui->compositeSeekbar->ResetPlaybackPosition(GetEffectiveSongDuration(*activeSong));
            }
            _ui->compositeSeekbar->UpdatePlaybackPosition(_app.GetPlaybackInfo().GetTime());
            _ui->compositeSeekbar->SetTaskbarProgressState(wxTASKBAR_BUTTON_NORMAL);

#ifdef __WXGTK__
            if (_mpris)
            {
                _mpris->set_playback_status(mpris::PlaybackStatus::Playing);
            }
#endif
            break;
        }
        case PlaybackController::State::Paused:
        {
            _ui->btnPlayPause->SetPlay();
            _ui->compositeSeekbar->SetTaskbarProgressState(wxTASKBAR_BUTTON_PAUSED);

#ifdef __WXGTK__
            if (_mpris)
            {
                _mpris->set_playback_status(mpris::PlaybackStatus::Paused);
            }
#endif
            break;
        }
        case PlaybackController::State::Seeking:
        {
            const PlaybackController::State resumeState = playback.GetResumeState();
            (resumeState == PlaybackController::State::Paused) ? _ui->btnPlayPause->SetPlay() : _ui->btnPlayPause->SetPause();
            _ui->compositeSeekbar->SetTaskbarProgressState(wxTASKBAR_BUTTON_INDETERMINATE);
            break;
        }
        default:
        {
            throw std::runtime_error(Strings::Internal::UNHANDLED_SWITCH_CASE);
        }
    };

    DisplayCurrentSongInfo(!hasSomethingPlayable);

    if (playbackState != PlaybackController::State::Seeking && playbackState != PlaybackController::State::Stopped)  // If seeking, don't update immediately, because the GetTime() call would erroneously return 0 (causing seekbar to flicker once).
    {
        UpdatePeriodicDisplays(_app.GetPlaybackInfo().GetTime());
    }

    SetRefreshTimerThrottled(!hasSomethingPlayable); // This also (re)starts it.
}

void FramePlayer::UpdatePlaybackStatusBar()
{
    wxFont statusFont(GetStatusBar()->GetFont());
    statusFont.SetWeight(wxFONTWEIGHT_NORMAL);

    const PlaybackController& playback = _app.GetPlaybackInfo();
    switch (playback.GetState())
    {
        case PlaybackController::State::Paused:
            SetStatusText(Strings::FramePlayer::STATUS_PAUSED, 0); // TODO: magic status indices
            break;

        case PlaybackController::State::Playing:
        {
            // Leftmost
            const bool preRendering = _app.currentSettings->GetOption(Settings::AppSettings::ID::PreRenderEnabled)->GetValueAsBool();
            wxString status((preRendering) ? Strings::FramePlayer::STATUS_PLAYING_PRERENDER : Strings::FramePlayer::STATUS_PLAYING);
            if (playback.GetPlaybackSpeedFactor() != 1.0 || !playback.AreRelevantSidsFullyEnabled())
            {
                status.append(Strings::FramePlayer::STATUS_MODIFIED_SUFFIX);
                statusFont.SetWeight(wxFONTWEIGHT_BOLD);
            }

            SetStatusText(status, 0);

            // Rightmost
            const std::string& typeDesc = playback.GetCurrentTuneTypeDescription();
            const wxString& romInfoSuffix = (typeDesc.empty()) ? "" : wxString::Format(" (%s)", typeDesc);

            SetStatusText(wxString::Format("%i%s%s", playback.GetCurrentTuneSize(), Strings::FramePlayer::STATUS_BYTES_SUFFIX, romInfoSuffix), 2);

            break;
        }

        case PlaybackController::State::Seeking:
            SetStatusText(Strings::FramePlayer::STATUS_SEEKING, 0);
            break;

        case PlaybackController::State::Stopped:
            SetStatusText(Strings::FramePlayer::STATUS_STOPPED, 0);
            SetStatusText("", 1);
            SetStatusText("", 2);
            break;

        case PlaybackController::State::Undefined:
            SetStatusText(Strings::FramePlayer::STATUS_ERROR, 0);
            SetStatusText("", 1);
            SetStatusText("", 2);
            break;

        default:
            std::runtime_error(Strings::Internal::UNHANDLED_SWITCH_CASE);
            break;
    }

    GetStatusBar()->SetFont(statusFont);
}

static class SeekMetrics
{
    static constexpr std::chrono::milliseconds MIN_UPDATE_INTERVAL = static_cast<std::chrono::milliseconds>(200); // Ensures the display isn't updated too often.

public:
    SeekMetrics() = default;

    // This constructor also snapshots the initial seek progress for convenience.
    SeekMetrics(const std::chrono::steady_clock::time_point timeNow, const uint_least32_t playbackTimeMs)
    {
        TrySnapshotSeekProgress(timeNow, playbackTimeMs);
    }

    SeekMetrics(SeekMetrics&) = delete;

public:
    // If this instance was marked as expired, you'll need to initialize a new one.
    inline bool IsExpired() const
    {
        return _expired;
    }

    // Marks this instance as expired.
    void Expire()
    {
        _expired = true;
    }

    // Snapshots a seek progress for use in calculating the average seek speed over the update interval and returns true. Returns false if this class instance has expired and the snapshot can't happen.
    bool TrySnapshotSeekProgress(const std::chrono::steady_clock::time_point timeNow, const uint_least32_t playbackTimeMs)
    {
        if (playbackTimeMs < _previousPlaybackTimeMs)
        {
            _expired = true; // Seeking backwards was initiated while seeking forward was still underway.
        }

        if (_expired)
        {
            return false;
        }

        const uint_least32_t realtimeDelta = static_cast<uint_least32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(timeNow - _previousTimestamp).count());
        if (realtimeDelta > 0)
        {
            const uint_least32_t playbackTimePositionDelta = playbackTimeMs - _previousPlaybackTimeMs;

            const uint_least32_t currentSpeed = playbackTimePositionDelta / std::max(static_cast<uint_least32_t>(1), realtimeDelta);
            _speedSnapshots.emplace_back(currentSpeed);

            _ready = true;
        }

        _previousTimestamp = timeNow;
        _previousPlaybackTimeMs = playbackTimeMs;

        return true;
    }

    // Calls your callback (with a rolling average result in between) if the time since the last call reached the minimum update interval.
    bool UpdateIfNeeded(const std::chrono::steady_clock::time_point timeNow, std::function<void(uint_least32_t)> callback)
    {
        if (_expired)
        {
            throw std::runtime_error("This SeekMetrics instance has been marked as expired!");
        }

        if (_ready && std::chrono::duration_cast<std::chrono::milliseconds>(timeNow - _lastUpdateTimestamp) >= SeekMetrics::MIN_UPDATE_INTERVAL)
        {
            _lastUpdateTimestamp = timeNow;

            const uint_least32_t currentDisplayResult = std::accumulate(_speedSnapshots.begin(), _speedSnapshots.end(), 0) / _speedSnapshots.size();
            _speedSnapshots.clear();

            callback(currentDisplayResult);
            return true;
        }

        return false;
    }

private:
    bool _ready = false;
    bool _expired = false;

    std::vector<uint_least32_t> _speedSnapshots;
    std::chrono::steady_clock::time_point _lastUpdateTimestamp;

    uint_least32_t _previousPlaybackTimeMs = 0;
    std::chrono::steady_clock::time_point _previousTimestamp = std::chrono::steady_clock::now();
} seekMetrics;

void FramePlayer::UpdatePeriodicDisplays(const uint_least32_t playbackTimeMs)
{
    // Playlist position & duration label
    UpdatePlaylistPositionLabel();

    // Seekbar
    const PlaybackController& playback = _app.GetPlaybackInfo();
    _ui->compositeSeekbar->UpdatePlaybackPosition(static_cast<long>(playbackTimeMs), playback.GetPreRenderProgressFactor());

#ifdef __WXGTK__
    if (_mpris)
    {
        _mpris->set_position(playbackTimeMs * 1000); // Just updates the internal value, doesn't broadcast over D-BUS here.
    }
#endif

    // Time position label
    const long durationMs = _ui->compositeSeekbar->GetDurationValue();
    uint_least32_t displayTimeMs = playbackTimeMs;
    wxFont font(_ui->labelTime->GetFont());

    if (_ui->compositeSeekbar->IsSeekPreviewing())
    {
        if (font.GetWeight() != wxFONTWEIGHT_BOLD)
        {
            font.MakeBold();
        }

        displayTimeMs = _ui->compositeSeekbar->GetNormalizedFillTarget() * durationMs;
    }
    else
    {
        if (font.GetWeight() != wxFONTWEIGHT_NORMAL)
        {
            font.SetWeight(wxFONTWEIGHT_NORMAL);
        }
    }

    _ui->labelTime->SetFont(font);

    const wxString newDisplayTimeText(Helpers::Wx::GetTimeFormattedString(displayTimeMs));
    if (!newDisplayTimeText.IsSameAs(_ui->labelTime->GetLabelText()))
    {
        _ui->labelTime->SetLabelText(newDisplayTimeText);
    }

    // Remaining tune time tooltip
    {
        uint_least32_t remainingTimeMs = 0;
        char prefix = '-';

        const long floorPlaybackTimeMs = (playbackTimeMs / 1000) * 1000;
        if (floorPlaybackTimeMs <= durationMs)
        {
            remainingTimeMs = durationMs - floorPlaybackTimeMs;
        }
        else
        {
            remainingTimeMs = (floorPlaybackTimeMs + 999) - durationMs;
            prefix = '+';
        }

        const wxString newRemainingTimeText(prefix + Helpers::Wx::GetTimeFormattedString(remainingTimeMs));
        if (!newRemainingTimeText.IsSameAs(_ui->labelTime->GetToolTipText()))
        {
            _ui->labelTime->GetToolTip()->SetTip(newRemainingTimeText);
        }
    }

    // Visualization
    _app.GetVisualizationWaveform(_ui->waveformVisualization->GetBuffer());
    _ui->waveformVisualization->Refresh();

    // Seeking speed indicator
    if (playback.GetState() == PlaybackController::State::Seeking)
    {
        const std::chrono::steady_clock::time_point timeNow = std::chrono::steady_clock::now();

        if (!seekMetrics.TrySnapshotSeekProgress(timeNow, playbackTimeMs))
        {
            seekMetrics = SeekMetrics(timeNow, playbackTimeMs);
        }

        seekMetrics.UpdateIfNeeded(timeNow, [this, playbackTimeMs, &playback](uint_least32_t seekingSpeed)
        {
            const uint_least32_t target = playback.GetLastSeekTargetMs();
            const uint_least32_t remainingSeconds = (target - playbackTimeMs) / (std::max(static_cast<uint_least32_t>(1), seekingSpeed) * 1000);

            wxString statusText(Strings::FramePlayer::STATUS_SEEKING);

            // Reminder: don't declare as a reference (due to way append() gets optimized in the release mode, we'd get gibberish)
            const wxString etaText = "ETA " + std::to_string(remainingSeconds + 1).append("s");
            const wxString speedText = wxString(std::to_string(seekingSpeed)).append('x');

            SetStatusText(statusText.append(' ').append(etaText).append(" @ ").append(speedText), 0);
        });
    }
    else if (!seekMetrics.IsExpired())
    {
        seekMetrics.Expire();
    }
}

void FramePlayer::DisplayCurrentSongInfo(bool justClear)
{
    if (justClear)
    {
        _ui->labelTitle->SetLabelText("");
        _ui->labelAuthor->SetLabelText("");
        _ui->labelReleased->SetLabelText("");
        _ui->labelSubsong->SetLabelText("0 / 0");

        _ui->labelStilNameTitle->SetText("");
        _ui->labelStilArtistAuthor->SetText("");
        _ui->labelStilComment->SetText("");

#ifdef __WXGTK__
        if (_mpris)
        {
            _mpris->set_metadata
            ({
                { mpris::Field::TrackId, sdbus::Variant("/") },
                { mpris::Field::Title,   sdbus::Variant("") },
                { mpris::Field::Artist,  sdbus::Variant("") },
                { mpris::Field::Length,  sdbus::Variant(0) }
            });
        }
#endif
    }
    else
    {
        if (PlaylistTreeModelNode* const node = _ui->treePlaylist->GetActiveSong())
        {
            const PlaybackController& playback = _app.GetPlaybackInfo();
            const int subsong = playback.GetCurrentSubsong();

            // Set song info labels
            {
                if (node->musCompanionStrFilePath.IsEmpty()) // Normal one-file tune (e.g., PSID, MUS etc.)
                {
                    _ui->labelTitle->SetLabelText((playback.GetTotalSubsongs() <= 1)
                        ? Helpers::Wx::StringFromWin1252(node->title.ToStdString()).Trim(false) // Tune without subsongs.
                        : wxString::Format("%s: %s %i", playback.GetCurrentTuneInfoString(PlaybackController::SongInfoCategory::Title), Strings::PlaylistTree::SUBSONG, subsong)); // Subsong
                }
                else // MUS+STR tune
                {
                    _ui->labelTitle->SetLabel(node->title.Mid(2)); // Simply strip the boxchar prefix.
                }

                _ui->labelAuthor->SetLabelText(Helpers::Wx::StringFromWin1252(playback.GetCurrentTuneInfoString(PlaybackController::SongInfoCategory::Author)));
                _ui->labelReleased->SetLabelText(Helpers::Wx::StringFromWin1252(playback.GetCurrentTuneInfoString(PlaybackController::SongInfoCategory::Released)));
                _ui->labelSubsong->SetLabelText(wxString::Format("%i / %i", subsong, playback.GetTotalSubsongs()));
            }

            // MPRIS metadata labels
    #ifdef __WXGTK__
            if (_mpris)
            {
                _mpris->set_metadata
                ({
                    { mpris::Field::TrackId, sdbus::Variant("/" + std::to_string(node->uid)) },
                    { mpris::Field::Title, sdbus::Variant(std::string(_ui->labelTitle->GetLabelText().ToUTF8().data())) },
                    { mpris::Field::Artist, sdbus::Variant(std::vector<std::string>{ std::string(_ui->labelAuthor->GetLabelText().ToUTF8().data()) }) },
                    { mpris::Field::Length,  sdbus::Variant(node->duration * 1000) }
                });
            }
    #endif

            // Set STIL labels
            {
                const std::string& NONE("/");
                const std::string& SEPARATOR("  |  ");

                const Stil::Info& stil = _stilInfo.Get(node->hvscPath.ToStdString());

                // "Name - Title"
                {
                    std::string namesTitles = stil.GetFieldAsString(stil.names, subsong, SEPARATOR, true);
                    const std::string& titles = stil.GetFieldAsString(stil.titles, subsong, SEPARATOR, true);
                    if (!namesTitles.empty() && !titles.empty())
                    {
                        namesTitles.append(" - ");
                    }

                    const wxString& final = Helpers::Wx::StringFromWin1252(namesTitles.append(titles));
                    _ui->labelStilNameTitle->SetText((final.empty()) ? NONE : final);
                }

                // "Artist (Author)"
                {
                    std::string artistsAuthors = stil.GetFieldAsString(stil.artists, subsong, SEPARATOR, true);
                    const std::string& authors = stil.GetFieldAsString(stil.authors, subsong, SEPARATOR, true);

                    const bool bothPresent = !artistsAuthors.empty() && !authors.empty();
                    if (bothPresent)
                    {
                        artistsAuthors.append(" (");
                    }

                    artistsAuthors.append(authors);

                    if (bothPresent)
                    {
                        artistsAuthors.append(")");
                    }

                    _ui->labelStilArtistAuthor->SetText((artistsAuthors.empty()) ? NONE : Helpers::Wx::StringFromWin1252(artistsAuthors));
                }

                // Comment(s)
                {
                    std::string comments = stil.GetFieldAsString(stil.comments, subsong, SEPARATOR, true);

                    if (comments.empty())
                    {
                        // Try to get MUS comments instead
                        const std::string& musComments = playback.GetCurrentTuneMusComments();
                        if (!musComments.empty())
                        {
                            comments = musComments;
                        }
                    }

                    _ui->labelStilComment->SetText((comments.empty()) ? NONE : Helpers::Wx::StringFromWin1252(comments));
                }
            }
        }
    }

    UpdatePlaylistPositionLabel();
    UpdatePlaybackStatusBar();
}

void FramePlayer::UpdatePlaylistPositionLabel()
{
    const int total = static_cast<int>(_ui->treePlaylist->GetSongs().size());

    if (PlaylistTreeModelNode* const activeSongNode = _ui->treePlaylist->GetActiveSong())
    {
        // Update duration text & tooltip
        {
            const bool includeSubsongs = _app.currentSettings->GetOption(Settings::AppSettings::ID::RepeatModeIncludeSubsongs)->GetValueAsBool();
            const int fallbackDurationMs = _app.currentSettings->GetOption(Settings::AppSettings::ID::SongFallbackDuration)->GetValueAsInt() * Const::MILLISECONDS_IN_SECOND;

            unsigned long durationTotalMs = 0;
            unsigned long durationPlayedMs = std::min(static_cast<long>(_app.GetPlaybackInfo().GetTime()), _ui->compositeSeekbar->GetDurationValue()); // Count current tune's playback time up to its duration only (in case of "Leave Running").

            for (const PlaylistTreeModelNodePtr& songNode : _ui->treePlaylist->GetSongs())
            {
                if (!songNode->IsAutoPlayable())
                {
                    continue; // Skip songs with missing ROMs, short-duration auto-skips etc.
                }

                if (includeSubsongs && !songNode->GetChildren().empty()) // Sum subsongs' durations
                {
                    for (const PlaylistTreeModelNodePtr& subsongNode : songNode->GetChildren())
                    {
                        if (!subsongNode->IsAutoPlayable())
                        {
                            continue; // Skip subsongs user-marked as "skip".
                        }

                        if (activeSongNode->uid == subsongNode->uid)
                        {
                            durationPlayedMs += durationTotalMs;
                        }

                        durationTotalMs += (subsongNode->duration != 0) ? subsongNode->duration : fallbackDurationMs;
                    }
                }
                else // Sum the main song's duration only
                {
                    if (activeSongNode->uid == songNode->uid)
                    {
                        durationPlayedMs += durationTotalMs;
                    }

                    durationTotalMs += (songNode->duration != 0) ? songNode->duration : fallbackDurationMs;
                }
            }

            // Update the tooltip
            const wxString newDurationString(Helpers::Wx::GetDynamicTimeFormattedStringSlow(durationTotalMs));
            const wxString newToolTipText(wxString::Format("%s / %s", Helpers::Wx::GetDynamicTimeFormattedStringSlow(durationPlayedMs), newDurationString));
            if (!newToolTipText.IsSameAs(_ui->labelPlaylistPosition->GetToolTipText()))
            {
                _ui->labelPlaylistPosition->GetToolTip()->SetTip(newToolTipText);
            }
        }

        // Update the label with playlist position & total duration
        const wxString positionText(wxString::Format(Strings::FramePlayer::LABEL_PLAYLIST_POS_TEMPLATE, _ui->treePlaylist->GetMainSongPlaylistPosition(*activeSongNode), total));
        if (!positionText.IsSameAs(_ui->labelPlaylistPosition->GetLabelText()))
        {
            _ui->labelPlaylistPosition->SetLabelText(positionText);
        }
    }
    else
    {
        _ui->labelPlaylistPosition->SetLabelText(wxString::Format(Strings::FramePlayer::LABEL_PLAYLIST_POS_EMPTY, total));
        _ui->labelPlaylistPosition->GetToolTip()->SetTip(_ui->labelPlaylistPosition->GetLabelText());
    }
}

void FramePlayer::SetRefreshTimerThrottled(bool throttle)
{
    const int targetInterval = (throttle) ? TIMER_REFRESH_INTERVAL_IDLE : TIMER_REFRESH_INTERVAL_HIGH;
    SetRefreshTimerInterval(targetInterval);
}
