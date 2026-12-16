# 2026-12-16 boot-splash: Ember for Plymouth

The third part of Ember's startup and theme components (open point 24).

**Done**
- **Two Plymouth themes**, `ember` and `ember-still` (reduced motion), from one source, at 1x and 2x: boot progress, passphrase, question, messages, updates, shutdown and restart. `docs/boot-splash.md` says how to choose one and go back. Installing selects nothing and builds no initramfs.
- **The system's own name** under the dial (maintainer, 2026-12-16), drawn at install by `boot-splash-name` from os-release, or a name set by hand. Messages have their own lines below it.
- The study's script, changed where it met real use: messages fade in with the dial, can be hidden again, take two lines when long, and use the system's font in the initramfs instead of a monospace one; plain-text questions; low screens; a wrong passphrase shakes the dial, which it never did.
- Test: `plasma.boot_splash` (new). Run in Plymouth 24.004 itself, at 800x600 to 3840x2160, and in real boots of a Debian 13 virtual machine with a passphrase typed.

**Placeholders, for the design:** where the name and the messages are and how large, the question's look, and "Keep the computer on" under updates.

**Open**
- The last frame (full ring, hand at 12, the name) is made for the login screen to take over. Where nothing takes over, the kernel clears it at once. To be seen with the login screen.
- The splash's own words ("Shutting down", "Restarting", "Installing updates") are English only: Plymouth's scripts have no translations.

**Needed from the package (`tick-tock-shell`):** depend on `plymouth-label` and, on Ubuntu, `fonts-ubuntu` (the only font its initramfs takes); recommend Inter; know that Ubuntu chooses the theme with `update-alternatives`, not `plymouth-set-default-theme`; run `boot-splash-name`; `docs/boot-splash.md` has its interface.

**Next:** the login screen (SDDM), as Ember and Ember Still.
