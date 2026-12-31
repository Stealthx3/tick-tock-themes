// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// KWin's on-screen keyboard (Plasma Keyboard), where SDDM runs on KWin with an
// input method (Main.qml). Driven as Plasma's own login and lock screens do it
// (plasma-workspace, components/loginlockscreen/Footer.qml). A file of its own:
// without Plasma's keyboard module only this fails, never the login screen.

import QtQuick
import org.kde.plasma.workspace.keyboardlayout as Keyboards

QtObject {
    /// KWin has an input method, so there is a keyboard to bring up.
    readonly property bool available: Keyboards.KWinVirtualKeyboard.available
    readonly property bool shown: Keyboards.KWinVirtualKeyboard.visible
    /// KWin is set to show it for any field, whatever moved the focus there:
    /// its VirtualKeyboardMode is 2. (KWin 6.6 has no such property.)
    readonly property bool always: Keyboards.KWinVirtualKeyboard.mode === 2
    /// KWin knows this window as one that text can be typed into.
    readonly property bool ready: Keyboards.KWinVirtualKeyboard.activeClientSupportsTextInput
    /// Its top edge in the window, where Qt is told; Infinity where not. KWin
    /// 6.8 makes SDDM's window smaller instead, above the keyboard, and then
    /// tells nothing.
    readonly property real top: {
        const rect = Qt.inputMethod.keyboardRectangle;
        return shown && rect.height > 0 ? rect.y : Infinity;
    }

    function hide() {
        Keyboards.KWinVirtualKeyboard.active = false;
    }
    /// The field it types into must have the focus first.
    function show() {
        // KWin shows its keyboard by itself only after a touch. This shows it
        // whatever pressed the button: a mouse, a controller, a key.
        try {
            Keyboards.KWinVirtualKeyboard.forceActivate();
        } catch (error) {
            Qt.inputMethod.show(); // a KWin without it: shows after a touch
        }
    }
}
