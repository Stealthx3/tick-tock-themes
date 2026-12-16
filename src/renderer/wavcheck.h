// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whether a WAV file holds all it says it does. Qt 6.8's reader (QSoundEffect)
// waits for the missing part of one that does not, for ever: the sound never
// fails, and letting go of it, or quitting, hangs (2026-12-15). Qt Core only.

#pragma once

#include <QString>
#include <QUrl>

namespace ticktock::themes
{

/// What is wrong with a WAV file's structure, in words that follow its name
/// ("is cut short"), or empty when it is whole. A `file:` or `qrc:` URL. Says
/// nothing about whether its sample format can be played.
QString wavProblem(const QUrl &url);

} // namespace ticktock::themes
