# Login screen: the on-screen keyboard button on Wayland (2026-12-31, branch `feat/login-osk-button`)

The maintainer asked for a button on the SDDM login screen that brings up the on-screen keyboard after a press, as the fallback for showing it by itself where no keyboard is connected (that part is done in tick-tock-input and tick-tock-shell).

- The login screen already had the button, but only for Qt Virtual Keyboard, which never loads on Wayland. So a Wayland greeter, like Fedora 45's and the Steam Deck's, had none.
- **`startup/login/KWinKeyboard.qml`** (new): KWin's keyboard through Plasma's keyboard module (`KWinVirtualKeyboard`), loaded on Wayland only and optionally, so the login screen loads without it. A press calls `forceActivate()`, which shows Plasma Keyboard whatever pressed the button: KWin by itself shows it only after a touch. The next press sets `active` to false. Driven as Plasma's own login and lock screens do (plasma-workspace, `components/loginlockscreen/Footer.qml`).
- **`Main.qml.in`**: the button shows where either keyboard is there; the login moves above KWin's keyboard as it does above Qt's (`keyboardTop`, from `Qt.inputMethod.keyboardRectangle`). On KWin 6.8 that rectangle is told only for a moment: KWin makes the greeter's window smaller instead, and the login lays itself out in what is left.
- **Focus fix**: `focusInput()` now gives the focus to the text itself (`focusText()`). Before, where Tab had passed the password's arrow, the focus went back to that arrow, and what was typed on the on-screen keyboard went nowhere. Found in the lab with Tab and Space.
- Pictures for the maintainer: from the lab's Fedora 45 guest, kept outside the repository.

Checked in the lab's Fedora 45 guest (SDDM 0.21 on KWin 6.8.4, `--inputmethod plasma-keyboard`, Qt 6.12), with Ember installed from this branch: a press with the pointer (QEMU's USB tablet, not a touch) brings up Plasma Keyboard; keys pressed on it land in the password and its Enter sends it ("Authentication failure" for a wrong one); a second press hides it; Tab to the button and Space bring it up too, and its keys land in the password. The guest is back at its earlier state.

Not checked: Plasma 6.6 and 6.7, where KWin's `forceActivate()` does not yet let its keyboard show for a press that isn't a touch (read in KWin's code: from 6.8 it calls `InputPanelV1Window::allow()`), so there the button may need a touch; the Steam Deck itself and its controller. The Dell was unreachable.

Note for tick-tock-shell: the lock screen's `EmberKeyboard.qml` sets `KWinVirtualKeyboard.enabled`, which Plasma 6.8 no longer has (it became `mode`), and shows the keyboard with `Qt.inputMethod.show()`, which KWin honours only after a touch. `forceActivate()` covers both.

Test: `plasma.login_screen` (two new cases: KWin's keyboard with a stand-in for Plasma's module, and the module without it) and `plasma.lock_screen_parts`, in the Arch image.
