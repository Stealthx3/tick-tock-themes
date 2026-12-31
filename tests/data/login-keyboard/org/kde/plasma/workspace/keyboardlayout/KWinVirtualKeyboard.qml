// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// KWin's on-screen keyboard as Plasma's keyboard module shows it to QML, for
// login_screen_test. Like KWin it comes only when forced: a press with the
// mouse is not a touch.

pragma Singleton
import QtQuick

QtObject {
    property bool available: true
    property bool active: false
    readonly property bool visible: active
    /// 0: never by itself, 1: after a touch or a pen, 2: for any field.
    property int mode: 1
    property bool activeClientSupportsTextInput: true
    property int forced: 0
    function forceActivate() {
        forced += 1;
        active = true;
    }
}
