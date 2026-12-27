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
	_outChannels(outChannels),
	_hasOpl(_sidEngine.installedOpl())
{
	_sidEngine.buffers(_chipsBuffers);
	if (_hasOpl)
	{
		_chipsBuffers[_numChips - 1] = _sidEngine.oplBuffer();
	}

	ApplyChannelMatrix(sidPans);
}

void SidMixer::FillBuffer(void* buffer, unsigned long framesPerBuffer)
{
	// Ensure concurrency safety (due to ApplyChannelMatrix())
	float localMatrix[SidConst::MAX_CHIPS][2];
	for (unsigned int c = 0; c < _numChips; ++c) {
		localMatrix[c][0] = _channelMatrix[c][0].load(std::memory_order_relaxed);
		localMatrix[c][1] = _channelMatrix[c][1].load(std::memory_order_relaxed);
	}
	const float localVol[2] = {
		_volumeFactor[0].load(std::memory_order_relaxed),
		_volumeFactor[1].load(std::memory_order_relaxed)
	};

	const bool needMuteOpl = _hasOpl && _muteOpl.load(std::memory_order_relaxed);

	// Fill buffer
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
					if (needMuteOpl && chip + 1 == _numChips) [[unlikely]]
					{
						break;
					}

					const float panning = localMatrix[chip][channel];
					tmp += std::lrintf(_chipsBuffers[chip][_samplesPos] * localVol[channel] * panning);
				}

				out[written++] = static_cast<short>(std::clamp<int_least32_t>(tmp, SHRT_MIN, SHRT_MAX));
			}

			if (written == capacity) [[unlikely]]
			{
				++_samplesPos;
				return; // overflow pending
			}
		}

		_samplesPos = 0;
		_samplesLen = 0;
	}
}

void SidMixer::ApplyChannelMatrix(std::vector<SidTuneInfo::pan_t> pans)
{
	auto setPan = [this](std::size_t chip, float left, float right) {
		_channelMatrix[chip][0].store(left, std::memory_order_relaxed);
		_channelMatrix[chip][1].store(right, std::memory_order_relaxed);
	};

	int totalL = 0;
	int totalR = 0;

	if (pans.empty())
	{
		for (size_t i = 0; i < SidConst::MAX_CHIPS; ++i)
		{
			setPan(i, 1.0f, 1.0f);
		}

		const unsigned int chips = _sidEngine.installedSIDs();
		switch (chips)
		{
			case 2:
				setPan(1, 1.0f, 0.5f);
				break;
			case 3:
				setPan(0, 1.0f, 0.5f);
				setPan(2, 0.5f, 1.0f);
				break;
		}

		totalL = chips;
		totalR = totalL;
	}
	else
	{
		if (_sidEngine.installedOpl())
		{
			pans.emplace_back(SidTuneInfo::pan_t::PAN_CENTER);
		}

		if (pans.size() > SidConst::MAX_CHIPS)
		{
			__builtin_trap();
			throw("Too much pans!");
		}

		for (std::size_t chip = 0; chip < pans.size(); ++chip)
		{
			const SidTuneInfo::pan_t pan = (_outChannels == 1) ? SidTuneInfo::pan_t::PAN_CENTER : pans[chip];
			switch (pan)
			{
				case SidTuneInfo::pan_t::PAN_CENTER:
					setPan(chip, 1.0f, 1.0f);
					++totalL;
					++totalR;
					break;
				case SidTuneInfo::pan_t::PAN_LEFT:
					setPan(chip, 1.0f, 0.0f);
					++totalL;
					break;
				case SidTuneInfo::pan_t::PAN_RIGHT:
					setPan(chip, 0.0f, 1.0f);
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
	_volumeFactor[0].store((totalL > 0) ? (1.0f / std::sqrt(static_cast<float>(totalL))) : 1.0f, std::memory_order_relaxed);
	_volumeFactor[1].store((totalR > 0) ? (1.0f / std::sqrt(static_cast<float>(totalR))) : 1.0f, std::memory_order_relaxed);
}

void SidMixer::MuteOpl(bool mute)
{
	_muteOpl = mute;
}

bool SidMixer::IsChannelMatrixMono() const
{
	if (_volumeFactor[0].load(std::memory_order_relaxed) !=
		_volumeFactor[1].load(std::memory_order_relaxed))
	{
		return false;
	}

	for (unsigned int chip = 0; chip < _numChips; ++chip)
	{
		const float left = _channelMatrix[chip][0].load(std::memory_order_relaxed);
		const float right = _channelMatrix[chip][1].load(std::memory_order_relaxed);
		if (left != right)
		{
			return false;
		}
	}

	return true;
}
