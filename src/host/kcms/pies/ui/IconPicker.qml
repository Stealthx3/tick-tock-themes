// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.iconthemes as KIconThemes

Item {
    id: picker

    property int at: -1
    signal picked(int at, string icon)

    function openFor(index) {
        at = index;
        dialog.open();
    }

    // iconName is read only. It reports a new choice; `accepted` also covers
    // choosing the same icon as last time, for another slice.
    KIconThemes.IconDialog {
        id: dialog
        function report() {
            if (picker.at >= 0 && iconName !== "")
                picker.picked(picker.at, iconName);
        }
        onIconNameChanged: report()
        onAccepted: report()
    }
}
