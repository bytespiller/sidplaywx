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

#include "SidMixer.h"

#include <sidplayfp/sidplayfp.h>

#include <algorithm>
#include <cmath>
#include <climits>
#include <cstdint>

SidMixer::SidMixer(sidplayfp& sidEngine, unsigned int outChannels, const std::vector<SidTuneInfo::pan_t>& sidPans) :
	_sidEngine(sidEngine),
	_numChips(_sidEngine.installedSIDs() + static_cast<int>(_sidEngine.installedOpl())),
	_outChannels(outChannels)
{
	_sidEngine.buffers(_chipsBuffers);
	if (_sidEngine.installedOpl())
	{
		_chipsBuffers[_numChips - 1] = _sidEngine.oplBuffer();
	}

	ApplyChannelMatrix(sidPans);
}

void SidMixer::FillBuffer(void* buffer, unsigned long framesPerBuffer)
{
	short* const out = static_cast<short*>(buffer);
	const unsigned long capacity = framesPerBuffer * _outChannels;

	unsigned int written = 0;
	while (written < capacity)
	{
		_samplesLen = (_samplesLen == 0) ? _sidEngine.play(LIBSIDPLAYFP_PLAY_CYCLES) : _samplesLen;

		for (; _samplesPos < _samplesLen; ++_samplesPos)
		{
			for (unsigned int channel = 0; channel < _outChannels; ++channel)
			{
				int_least32_t tmp = 0;

				for (unsigned int chip = 0; chip < _numChips; ++chip)
				{
					const float panning = _channelMatrix[chip][channel];
					tmp += std::lrintf(_chipsBuffers[chip][_samplesPos] * _volumeFactor[channel] * panning);
				}

				out[written++] = static_cast<short>(std::clamp<int_least32_t>(tmp, SHRT_MIN, SHRT_MAX));

				if (written == capacity) [[unlikely]]
				{
					++_samplesPos;
					return; // overflow pending
				}
			}
		}

		_samplesPos = 0;
		_samplesLen = 0;
	}
}

void SidMixer::ApplyChannelMatrix(std::vector<SidTuneInfo::pan_t> pans)
{
	int totalL = 0;
	int totalR = 0;

	if (pans.empty())
	{
		for (size_t i = 0; i < MAX_CHIPS; ++i)
        {
            _channelMatrix[i] = {1.0f, 1.0f};
        }

		const unsigned int chips = _sidEngine.installedSIDs();
		switch (chips)
		{
			case 2:
				_channelMatrix[1] = {{1.0f, 0.5f}};
				break;
			case 3:
				_channelMatrix[0] = {{1.0f, 0.5f}};
				_channelMatrix[2] = {{0.5f, 1.0f}};
				break;
		}

		totalL = chips;
		totalR = totalL;
	}
	else
	{
		if (pans.size() > MAX_CHIPS)
		{
			__builtin_trap();
			throw("Too much pans!");
		}

		if (_sidEngine.installedOpl())
		{
			pans.emplace_back(SidTuneInfo::pan_t::PAN_CENTER);
			++totalL;
			++totalR;
		}

		for (std::size_t chip = 0; chip < pans.size(); ++chip)
		{
			const SidTuneInfo::pan_t pan = (_outChannels == 1) ? SidTuneInfo::pan_t::PAN_CENTER : pans[chip];
			switch (pan)
			{
				case SidTuneInfo::pan_t::PAN_CENTER:
					_channelMatrix[chip] = {1.0f, 1.0f};
					++totalL;
					++totalR;
					break;
				case SidTuneInfo::pan_t::PAN_LEFT:
					_channelMatrix[chip] = {1.0f, 0.0f};
					++totalL;
					break;
				case SidTuneInfo::pan_t::PAN_RIGHT:
					_channelMatrix[chip] = {0.0f, 1.0f};
					++totalR;
					break;
	#ifndef NDEBUG
				default:
					__builtin_trap();
					throw("Undefined case!");
	#endif
			}
		}
	}

	// Gain
	_volumeFactor[0] = (totalL > 0) ? (1.0f / std::sqrt(static_cast<float>(totalL))) : 0.0f;
	_volumeFactor[1] = (totalR > 0) ? (1.0f / std::sqrt(static_cast<float>(totalR))) : 0.0f;
}
