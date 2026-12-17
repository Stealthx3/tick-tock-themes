// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A theme's WAV file as the PipeWire backend mixes it: 32-bit float, stereo,
// 48 kHz, interleaved. Qt Core only.

#pragma once

#include <QString>
#include <vector>

namespace ticktock::themes
{

/// The rate every clip is mixed at (the theme format's own: 48 kHz).
constexpr int ClipRate = 48000;

/// Reads a WAV file (PCM at 8, 16, 24 or 32 bits, or 32-bit float; any rate,
/// mono or more channels: mono is doubled, past two channels the first two
/// are kept, another rate is resampled linearly). A path, or a `file:` or
/// `qrc:` URL. Returns the samples, empty with `error` set when it cannot;
/// `channels`, when given, gets the file's own number of channels.
std::vector<float> readWavStereo(const QString &fileOrUrl, QString *error = nullptr, int *channels = nullptr);

} // namespace ticktock::themes
