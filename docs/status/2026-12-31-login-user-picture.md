# Login screen: the chosen picture, and a background press hides the keyboard (2026-12-31, branch `fix/login-user-picture`)

## The chosen picture

The maintainer asked that the SDDM login screen shows the picture each person chose, and the drawn person only where there is none.

- A picture chosen in Plasma's Users page already showed in the usual case: AccountsService keeps a copy that the greeter can read. It did **not** show where SDDM found another file first (its `faces` folder, or `.face.icon` in a home folder that others can enter): then an older picture showed instead, or the drawn person where that file was unreadable or broken. Nor did it for a user name with `#`, `?` or `%` in it, which SDDM puts into the picture's address as they are.
- **`Main.qml.in`**: the copy that AccountsService keeps for that person is tried first, then what SDDM found, then the drawn person. Where SDDM gives only its stand-in (no picture, or `EnableAvatars=false`), nothing else is tried.
- **`Avatar.qml`**: a new optional `preferred`, a picture to try before `source`; a picture that can't be shown is followed by the next. The lock screen in tick-tock-shell sets only `source`, and reads `own` for its unlock animation: both are as before. A first version here had dropped `own`, which no test in either repository noticed; now `plasma.lock_screen_parts` pins it.
- Where a name is typed because there are too many people to list, the last person's picture shows with their name if SDDM gives pictures there (`EnableAvatars=true`).
- Not for the theme to mend: a picture that is only in a closed home folder (`docs/login-screen.md`, "Whose picture shows").

Checked in SDDM's own greeter on Fedora 45 in the lab, set through AccountsService's `SetIconFile` as the Users page does: JPEG, PNG, transparent PNG, WebP, a 54-megapixel JPEG, one that isn't square, a truncated one, files without an extension, unusual user names, seven people and more than SDDM lists. Ubuntu 26.04's greeter in test mode, in a container: the same order and the same results.

Test: `plasma.login_screen` (`whosePicture`).

## A press on the background hides the on-screen keyboard

The maintainer asked that a click or tap on the background hides the keyboard until a text field is selected again.

- **`Main.qml.in`**: the background, also beside the people, puts the keyboard away, KWin's or Qt's, and it stays away until somebody selects a field. If KWin shows it by itself in the meantime it is hidden again. Selecting a field shows it the way the button does (`forceActivate()`), 0.1 s later: KWin doesn't show it again for a field that had the focus all along, and hides it when one field leaves the focus to another. Choosing a person with a press, and the button for a typed name, bring it back too, as they select a field; the arrow keys don't.
- **`KWinKeyboard.qml`**: `show()` and `hide()` instead of `toggle()`.
- **`LoginField.qml`** (the lock screen has it too; nothing it uses changed): new `selected()`, sent as a press begins, and `pressed`; all of the pill takes a press, where its edge took none; and Tab goes to the text itself. Before, Shift+Tab from the arrow went back to the arrow.

`selected()` was first sent when a press ended. About one touch in seven then left the keyboard away in mode 2: KWin brought it up under the finger, the login moved, and the press never ended as a tap.

Checked on the lab's Fedora 45 (KWin 6.8.4), 21 steps each with the mouse and a touch screen (uinput), with `VirtualKeyboardMode` 1 and 2; Qt's keyboard on X11 with Ubuntu 26.04's greeter in test mode, in a container.

Test: `plasma.login_screen` (`aPressOnTheBackground`, for KWin's keyboard with the stand-in, and for Qt's) and `plasma.lock_screen_parts` (`aPressOnTheField`, also under the lock screen's `fieldChooser`).

## With no keyboard connected it opens with the on-screen keyboard

The maintainer approved that the on-screen keyboard comes up by itself at the login screen too where no keyboard is connected.

- In `VirtualKeyboardMode=2`, which tick-tock-input's `greeter-compositor` sets then, KWin 6.8.4 didn't show it for the password that has the focus when the login screen opens. **`Main.qml.in`** asks for it once, the button's way, when the login is all there, KWin knows the window and a field has the focus; on the primary screen only. Never in mode 0 or 1.

Checked in the lab's Fedora 45, each after a restart of the guest, with `greeter-compositor` and `keyboard-present` from tick-tock-input's main as SDDM's `CompositorCommand`: with `TICKTOCK_KEYBOARD_PRESENT=0` the keyboard was up without a press every time, with `1` and with the answer left to udev (the guest has a keyboard) it was not. With the theme from before this branch it stayed away with `0` too.

Not covered: KWin 6.6, whose keyboard module doesn't say how it is set. Not checked: KWin 6.7, several screens (only in the test), and the Steam Deck.

Test: `plasma.login_screen` (`itOpensWithTheKeyboard`, `itOpensWithTheKeyboardOnOneScreen`, `itOpensWithTheKeyboardOnlyAtFirst`).
