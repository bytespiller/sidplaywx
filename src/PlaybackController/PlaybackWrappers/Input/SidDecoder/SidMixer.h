/*
 * This file is part of sidplaywx, a GUI player for Commodore 64 SID music files.
 * Copyright (C) 2025-2026 Jasmin Rutic (bytespiller@gmail.com)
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

#include <sidplayfp/SidTuneInfo.h>

#include <array>
#include <vector>

struct MultiSidChannelMatrix;
class sidplayfp;

class SidMixer
{
public:
	static constexpr int MAX_SIDS = 15; // Max SID chips supported by the libsidplayfp 3.2.0
	static constexpr unsigned int LIBSIDPLAYFP_PLAY_CYCLES = 3000; // Roughly 3ms buffer granularity.

public:
	SidMixer() = delete;
	SidMixer(SidMixer&) = delete;
	SidMixer& operator=(const SidMixer&) = delete;

	SidMixer(sidplayfp& sidEngine, unsigned int outChannels);

public:
	void FillBuffer(void* buffer, unsigned long framesPerBuffer);

	// PSID v4 overload
	void ApplyChannelMatrix(const MultiSidChannelMatrix& matrix);

	// PSID v5 overload
	void ApplyChannelMatrix(const std::vector<SidTuneInfo::pan_t>& pans);

private:
	sidplayfp& _sidEngine;

	const unsigned int _numSidChips = 0;
	const unsigned int _outChannels = 0;
	float _sidVolumeFactor[2] = {0.0f, 0.0f};
	short* _sidChipsBuffers[MAX_SIDS]{};

	int _samplesPos = 0;
	int _samplesLen = 0;

	// Per-chip stereo panning weights: [chip][channel]
	std::array<std::array<float, 2>, MAX_SIDS> _channelMatrix{};
};
