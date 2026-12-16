// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whether Tick-Tock's animations are disabled. A file of its own, loaded by
// the splash: where org.ticktock.themes is not installed, it alone fails.

import QtQuick
import org.ticktock.themes

QtObject {
    readonly property bool off: ThemeSettings.animationsOff
}
