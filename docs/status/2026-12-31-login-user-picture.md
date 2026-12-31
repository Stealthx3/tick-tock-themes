# Login screen: the chosen picture, and a background press hides the keyboard (2026-12-31, branch `fix/login-user-picture`)

## The chosen picture

The maintainer asked that the SDDM login screen shows the picture each person chose, and the drawn person only where there is none.

- A picture chosen in Plasma's Users page already showed in the usual case: AccountsService keeps a copy that the greeter can read. It did **not** show where SDDM found another file first (its `faces` folder, or `.face.icon` in a home folder that others can enter): then an older picture showed instead, or the drawn person where that file was unreadable or broken. Nor did it for a user name with `#`, `?` or `%` in it, which SDDM puts into the picture's address as they are.
- **`Main.qml.in`**: the copy that AccountsService keeps for that person is tried first, then what SDDM found, then the drawn person. Where SDDM gives only its stand-in (no picture, or `EnableAvatars=false`), nothing else is tried.
- **`Avatar.qml`**: a new optional `preferred`, a picture to try before `source`; a picture that can't be shown is followed by the next. The lock screen in tick-tock-shell sets only `source` and works as before. Its `own` property is gone; nothing used it.
- Where a name is typed because there are too many people to list, the last person's picture shows with their name if SDDM gives pictures there (`EnableAvatars=true`).
- Not for the theme to mend: a picture that is only in a closed home folder (`docs/login-screen.md`, "Whose picture shows").

Checked in SDDM's own greeter on Fedora 45 in the lab, set through AccountsService's `SetIconFile` as the Users page does: JPEG, PNG, transparent PNG, WebP, a 54-megapixel JPEG, one that isn't square, a truncated one, files without an extension, unusual user names, seven people and more than SDDM lists. Ubuntu 26.04's greeter in test mode, in a container: the same order and the same results.

Test: `plasma.login_screen` (`whosePicture`).
