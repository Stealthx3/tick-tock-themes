# The boot splash (Plymouth)

Ember's clock dial while the system starts, updates and shuts down, from the startup study ("Ember Plymouth splash"). Two Plymouth themes, from one source with one switch:

| Theme | |
| --- | --- |
| `ember` | The ticks fill with boot progress and the hand follows |
| `ember-still` | Reduced motion, for accessibility: it fades in and fills, nothing moves |

Under the dial is the name of the system it is installed on, then a line for messages: a disk's passphrase prompt, a disk check, "Installing updates", "Shutting down". A passphrase lights one tick per character; a wrong one shakes the dial (not in `ember-still`).

## Choose it, and go back

Installing the package selects nothing. Choose it as below (or `ember-still`), then restart. The last step builds the initramfs again, which carries the theme.

**Debian.** Without arguments `plymouth-set-default-theme` says which theme is set now: note it first, and to go back, run the command with that name.

```sh
sudo plymouth-set-default-theme -R ember
```

Use the command there, not the Boot Splash page: Debian has no `default.plymouth` alternative by default, and the page stops without it.

**Ubuntu and Kubuntu** keep the choice in the alternative `default.plymouth`; the name in `/etc/plymouth/plymouthd.conf` doesn't decide there. The Tick-Tock package offers both themes in it, at priority 5, below the system's own themes, so nothing changes until you choose.

In **System Settings**, open the Boot Splash page, choose Ember and apply. The page selects the theme and builds the initramfs, which takes a moment. Then check the result:

```sh
update-alternatives --query default.plymouth
```

`Value:` must be `/usr/share/plymouth/themes/ember/ember.plymouth`. The page shows the name from `plymouthd.conf`, so it can show Ember as chosen while another theme starts. That happens if it was applied before the package offered the themes: the page then only adds Ember to the list. Choose another theme there and apply, then Ember again, or use the terminal:

```sh
sudo update-alternatives --set default.plymouth /usr/share/plymouth/themes/ember/ember.plymouth
sudo update-initramfs -u
```

To go back, choose the other theme on the page, or run `sudo update-alternatives --auto default.plymouth`, then the last line again.

If `--set` says the theme is not registered (an older package, a build installed without one, or a system with no other boot theme), register it first, then run the two lines above:

```sh
sudo update-alternatives --install /usr/share/plymouth/themes/default.plymouth default.plymouth /usr/share/plymouth/themes/ember/ember.plymouth 10
```

The splash shows only when the kernel's command line has `splash`, as Ubuntu's has; on Debian add it to `GRUB_CMDLINE_LINUX_DEFAULT` in `/etc/default/grub` and run `sudo update-grub`.

It needs Plymouth's `label` plugin (Debian and Ubuntu: `plymouth-label`). Without it everything shows but the messages, and so the passphrase prompt's text. The messages are in the font the initramfs has: the system's default one on Debian, Ubuntu's own (`fonts-ubuntu`) on Ubuntu, where without it there is none.

## The system's name

Plymouth's scripts can't read files, and the initramfs need not have the font, so the name is a picture, drawn by `/usr/libexec/tick-tock/boot-splash-name` when the package is set up and when the name changes. It takes the first of these that has a name:

1. the first line of `/etc/tick-tock/boot-splash-name`, a name set by hand;
2. `NAME` in `/etc/os-release`, then in `/usr/lib/os-release`, without the version;
3. "Linux".

To set one by hand, write that file, then draw the name and build the initramfs again:

```sh
sudo /usr/libexec/tick-tock/boot-splash-name
sudo update-initramfs -u
```

The files are read as text only: never run, control characters left out. The name is set in Inter, else in the system's font. A long one is set smaller, down to 24 of the dial's units, then cut. Without the pictures the splash simply has no name.

| Option | |
| --- | --- |
| `--os-release FILE` | instead of the two os-release files |
| `--name-file FILE` | instead of `/etc/tick-tock/boot-splash-name` |
| `--output DIR` | the folder that holds `ember` and `ember-still`, instead of `/usr/share/plymouth/themes` |
| `--print` | only print the name |

It writes `system-name.png` and `system-name@2x.png` into both folders, and nothing else. Exit status: 0 for pictures that changed, 3 for nothing to change, anything else is an error, with one line on stderr. It needs no display, session bus or home folder.

## Sizes

The splash knows pixels only, not the display's scale. So it is a share of the screen's height: the dial is 300 pixels across at 1080, 400 at 1440 and 600 at 2160 and above, and no smaller than 200, its size at 720. Between its two sets of pictures (300 and 600) it makes the larger ones smaller; nothing is enlarged but the backdrop. Where the display has a scale, the login screen starts with the dial at this size and takes it to its own. A prompt wider than the screen takes two lines. On screens lower than 720 the dial moves up, so the messages stay on the screen.

## Where it comes from

`startup/plymouth/ember.script.in` and `ember.plymouth.in`, with the numbers from `startup/dial/Geometry.js`. After a change to the numbers or the pictures, run `node tools/generate-startup-assets.js` (it needs `rsvg-convert`). Each theme has its own copy of the pictures, because the initramfs takes only the theme's folder.

Test: `plasma.boot_splash`. To see it without restarting, use a virtual machine, or Plymouth's X11 window (`plymouth-x11`) in a container with Xvfb: `plymouthd --no-daemon --kernel-command-line="quiet splash"`, then `plymouth show-splash`, `plymouth message --text=…`, `plymouth ask-for-password` and `plymouth quit`.
