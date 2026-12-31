# The login screen (SDDM)

Ember's login screen, from the startup study ("Ember Plymouth splash"). It fades in from black on the boot splash's last frame, drains the ring with the hand following, moves the dial up and shows the login below; after it, the Plasma splash takes the dial back to the middle. Two SDDM themes, from one source with one switch, each with the name and version of the global theme it belongs to:

| Theme | Folder in `/usr/share/sddm/themes` | |
| --- | --- | --- |
| Tick-Tock Ember | `ticktock-ember` | The dial moves to its place |
| Tick-Tock Ember Still | `ticktock-ember-still` | Reduced motion, for accessibility: it fades, nothing moves |

Ember also keeps still by itself where SDDM's own settings have animations off: in Login Screen, "Apply Plasma Settings" copies Plasma's animation speed there.

## Choose it, and go back

Installing the package only puts the files in place, and a global theme can't choose a login screen: Plasma has no way for it. So it is one step of its own:

- **System Settings → Login Screen (SDDM)**, pick Tick-Tock Ember, Apply. It asks for an administrator's password.
- To go back, pick Breeze (or any other) in the same place.

It needs SDDM 0.21 or later, with its Qt 6 greeter.

**Not with Plasma's newer login manager.** plasma-login-manager, which some distributions use instead of SDDM, has no themes: only its wallpaper can be changed. Ember's login screen can't run there.

## What it does

- The people SDDM lists, with their pictures (below); the last one is chosen. Left and right choose another while the password is empty. The button with a plus takes a typed name instead; that is also what shows where SDDM lists nobody.
- Keys typed while it still fades in, or while the dial moves, are not lost.
- What the system answers is under the password ("Authentication failure"), and so is a warning while Caps Lock is on.
- The session, the keyboard layout where there are several, the on-screen keyboard (below), and suspend, restart and shut down where the system allows them.
- Everything can be reached with Tab and has a name for screen readers. The words are SDDM's own, in its translations.
- With several screens the login is on the primary one, and on another while that has the keyboard's focus, as after a click there (PLACEHOLDER). The others show the backdrop only. When a screen goes or comes back the login follows, so there is always one to type into.

The study draws one person, the password and the session; the rest is a PLACEHOLDER until the artbook has it.

## Whose picture shows

Each person's picture is the one they chose in **System Settings → Users**. When a picture is chosen there, the system (AccountsService) keeps a copy of it in `/var/lib/AccountsService/icons`, named after the person, which the login screen can read. The drawn person shows only where there is no picture that can be shown.

The login screen tries, for each person:

1. the copy of the chosen picture (AccountsService);
2. what SDDM found: `<name>.face.icon` in SDDM's own `faces` folder, then `.face.icon` in the home folder, then the same copy. SDDM takes the first of these that is there, also when it can't be read or is broken;
3. the drawn person.

So an old `.face.icon` in the home folder doesn't hide a newer choice, and a file that can't be read or is broken doesn't hide a good one.

The drawn person shows all the same where:

- **the picture is only in the home folder**, as `~/.face` or `~/.face.icon`, and the home folder is closed to others, as it is on Fedora (0700) and Ubuntu (0750). The login screen runs as a user of its own, `sddm`, and can't see it. Choosing the picture in System Settings → Users makes the copy. SDDM never looks at `~/.face`;
- **SDDM is set to show no pictures** (`EnableAvatars=false`), or lists more people than `DisableAvatarsThreshold` (7) allows. With that many people a name is typed; with `EnableAvatars=true` the picture of the last person to log in shows with their name, which is filled in. Other names that are typed show no picture, so that nobody can find out who has an account;
- **the picture is too large for Qt**, which reads none that needs more than 256 MB unpacked: a PNG of more than some 67 megapixels. JPEGs are made smaller while they are read. AccountsService takes no file over 1 MB.

PNG and JPEG work, and WebP where Qt's extra image formats are installed (`qt6-qtimageformats` on Fedora, `qt6-image-formats-plugins` on Ubuntu), whatever the file is called; what is transparent shows the ring's dark fill. A picture that isn't square is cut to the middle. For somebody without a chosen picture, but with one that SDDM found elsewhere, the greeter's log has a line about the copy that isn't there ("Cannot open"): that is expected.

Checked in SDDM's own greeter: Fedora 45 (0.21.0) logged out in the lab, and Ubuntu 26.04 (0.21.0+git20250502) in its test mode. Both look for pictures in the same order.

## The on-screen keyboard button

The button with a keyboard on it, in the bottom row, brings up an on-screen keyboard; pressing it again puts it away. It works the same with a mouse, a touch, a controller's trackpad or Tab and Space. What is typed on the keyboard goes into the password (or the name, while one is typed), also where Tab had left the focus on the field's arrow. While the keyboard is up, the login moves above it, and the dial makes way where there is no room for both.

Which keyboard it brings up depends on what SDDM runs on:

- **On Wayland** (Fedora 45, the Steam Deck): KWin's keyboard, Plasma Keyboard. The button is there where SDDM starts KWin with an input method (`--inputmethod plasma-keyboard`, as Fedora does) and Plasma's keyboard module (`org.kde.plasma.workspace.keyboardlayout`, in plasma-workspace) is installed. By itself KWin shows its keyboard only after a touch; the button tells KWin to show it whatever pressed it (`forceActivate()` on `org.kde.kwin.VirtualKeyboard`), the way Plasma's own login and lock screens do. Pressing it again sets `active` to false. KWin makes the login screen's window smaller while its keyboard is up, so everything fits above it.
- **On X11:** Qt's own keyboard, where Qt Virtual Keyboard is installed (`qml6-module-qtquick-virtualkeyboard`), as before.

Where neither is there, there is no button. Without Plasma's keyboard module the login screen loads all the same.

**It is there from the start where no keyboard is connected.** tick-tock-input's `greeter-compositor`, which development units start SDDM's KWin through, then sets KWin to show its keyboard for any field (`VirtualKeyboardMode=2`). KWin does so when the focus moves to a field, but not for the password that already has the focus when the login screen opens. So the login screen asks for the keyboard itself, once, when the login is all there; on the primary screen only, and not after a password was sent or the background pressed. With a keyboard connected (mode 1, or 0) nothing comes by itself. KWin 6.6 doesn't tell the login screen that it is set this way, so there the keyboard comes with the first press in the field.

**A press on the background hides it.** With the keyboard up, however it came up, a click or tap on anything that isn't a field, a button or a person puts it away. It stays away wherever the focus goes by itself: after a wrong password, when the login moves back, when the arrow keys choose another person, also where KWin is set to show it at every change of the focus (`VirtualKeyboardMode=2`). Letters typed on another keyboard still reach the password, or the name that is being typed. It comes back when somebody selects a field:

- a click or tap in the password or the name, also when that had the focus all along;
- Tab, or Shift+Tab, into one of them;
- a click or tap on a person, whose password is then the field that is next, and the button that takes a typed name.

After the keyboard's button or its own key has put it away, a field doesn't bring it back this way; the button does, and KWin's own rule stays as it is.

On X11 Qt's keyboard covers the bottom row while it is up, also its button: the background and the keyboard's own key put it away.

Checked on Fedora 45 (KWin 6.8.4) in the lab, with the mouse, a touch screen, and Tab and Space, with KWin's `VirtualKeyboardMode` at 1 (its own default) and 2, set by `greeter-compositor`, from a cold start; Qt's keyboard on X11 in a container, with Ubuntu 26.04's greeter. **Before Plasma 6.8** (6.6 on Ubuntu 26.04, 6.7) KWin's `forceActivate()` does not yet let its keyboard show for a press that isn't a touch (read in KWin's code, not tried): there the button may need a touch.

**If something breaks:** where a file of the theme has an error, SDDM shows its own plain login instead. From another console, `sudo rm` the file in `/etc/sddm.conf.d` that names the theme, or change `Current=` in it, and `sudo systemctl restart sddm`.

**On Debian 13** (Qt 6.8.2) the login screen can crash when the screen it is on goes away and comes back, with Qt Virtual Keyboard installed. That is a fault in Qt, gone in 6.8.3: the keyboard keeps its state by the address of a QML engine that is gone. SDDM makes an engine for each screen. Any SDDM theme with that keyboard can meet it. Starting with several screens is safe.

## Sizes

One rule for the login screen and the Plasma splash (`unitFor` in `startup/dial/Geometry.js`), chosen by the maintainer on 2026-12-20:

- **The display has a scale** (anything above 100 %): that decides, as for everything on the desktop. The lengths are the display's own (logical) pixels, whatever the screen's height.
- **The scale is 100 %:** a share of the screen's height, as large as drawn at 1080. No smaller than at 720, so the smallest text is 15 pixels and the smallest button 32.

How wide the password field is, in pixels:

| Screen | 100 % | 125 % | 150 % | 200 % |
| --- | --- | --- | --- | --- |
| 1280x720 | 293 | | | |
| 1280x800 | 326 | | | |
| 1920x1080 | 440 | 550 | | |
| 2560x1440, 3440x1440 | 587 | 550 | 660 | |
| 3840x2160 | 880 | 550 | 660 | 880 |

So on a high screen a small scale makes it smaller than no scale does. A scale of 100 % that somebody chose looks the same as one nobody set: KWin writes its display settings (`kwinoutputconfig.json`) by itself, with a scale of 1 in them, so the file proves nothing, and a theme can't read it. Both count as no scale. Below 100 % Qt tells the theme 100 %.

**Whose settings.** The login screen has one set of display settings for everybody, and who is chosen in the list changes nothing. "Apply Plasma Settings" puts the settings of the person who presses it there in place of the earlier ones; it asks for an administrator's password, and the last one applied counts. A scale that is only changed on the desktop, an administrator's too, isn't picked up until it is applied there.

The scale is the one SDDM's window system has, not the desktop's:

- **System Settings → Login Screen (SDDM) → Apply Plasma Settings** copies the desktop's display settings to SDDM (`kwinoutputconfig.json`), where SDDM runs on KWin. KWin keeps it for every screen it names, also when one is plugged in again.
- Without it, and for a screen those settings don't have, KWin chooses a scale from the screen's size in millimetres: the pixel density against 96 dpi for a monitor, 125 for a laptop, and 1 below 1.2 or where the screen does not say its size.

The forced font DPI of Plasma's Fonts page has no effect there on Wayland.

## The way from one screen to the next

The dial is at the same place and size at the end of each screen and the start of the next. Between them the screen is black for a moment, as SDDM starts its display server and then the session starts its own: about two seconds each in a virtual machine. Keeping Plymouth's last frame (`--retain-splash`) does not change that. So the login screen fades in from black, for a quarter of a second, before anything moves; the study has no such gap. The Plasma splash after it fades in the same way (Ember Still's is there at once).

SDDM closes the login screen the moment a password is right, so the study's light on the password field shows when it is sent.

## Where it comes from

`startup/login`, with the dial, its numbers and its backdrop from `startup/dial`. Everything is QML and PNG, because SDDM does not depend on Qt's SVG plugin: after a change to an icon in `startup/login/icons`, run `node tools/generate-startup-assets.js`.

Test: `plasma.login_screen`, with stand-ins for SDDM and for Plasma's keyboard module (`tests/data/login-keyboard`). To see it without logging out:

```sh
sddm-greeter-qt6 --test-mode --theme /usr/share/sddm/themes/ticktock-ember
```

## The lock screen

Ember's lock screen uses this screen's backdrop, field, picture and pill, so the two look the same and change together. It is in `tick-tock-shell` (its `docs/lock-screen.md`), because Plasma takes the lock screen from the shell package and not from a global theme. That build copies the parts from here at its pin, with `ticktock_ember_lock_screen_parts()` in `cmake/EmberLockScreen.cmake`: a file the lock screen needs goes on the list there.

What only the lock screen uses:

- `EmberRing` (`startup/dial`): the dial's 60 ticks alone, as a ring of seconds with the hour and the minute marked on its rim, and as the ring round the picture. It draws only when something in it changes.
- `LoginField`: `checking` and `wrong` (only how it looks), `insert()`, `revealable` (an eye that shows what is typed), `keyPressed` (every key before the field has it), `release()` and `focusText()`.
- For both: all of `LoginField`'s pill takes a press, not only its text, and `selected()` says that somebody chose to type there (a press, as it begins, or Tab; not the program's `focusText()`).
- `Avatar`: `own`, whether `source` is a picture of theirs and not SDDM's stand-in. The lock screen gives the picture to the unlock animation only then; nothing in this repository reads it.
- `Geometry.lock`, and the times `comesAt`, `goes` and `checking`: sizes and places. All of it is a PLACEHOLDER, as the study has no lock screen.
- `BusProperty` in `org.ticktock.themes`: one D-Bus property, read without waiting.
- `LastCall` in `org.ticktock.themes`: one D-Bus call that is sure to have left before the program ends, which an asynchronous one is not.
- `GlobalTheme` in `org.ticktock.themes`: which global theme is in use, and whether it is Ember or Ember Still.

Test: `plasma.lock_screen_parts`.
