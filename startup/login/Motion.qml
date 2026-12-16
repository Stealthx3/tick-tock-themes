// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whether animations are off in the settings SDDM's own user has: System
// Settings -> Login Screen copies Plasma's there. A file of its own, so that
// without Kirigami it alone fails.

import QtQuick
import org.kde.kirigami as Kirigami

QtObject {
    readonly property bool off: Kirigami.Units.longDuration <= 1
}
