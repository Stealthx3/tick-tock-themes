# Ember's app icons

Ember's line glyphs for apps (maintainer, 2026-12-16): the icon theme **`org.ticktock.ember`**, over Breeze Dark. The lists at the end of this page are written by `tools/generate-app-icons.js` (the text above them is `icons/ember-apps/docs-intro.md`).

**Where they show**
- **In Tick-Tock**, whenever the Tick-Tock theme brings them (theme format, `icons.apps`), whatever Plasma's icon theme is. Every `ThemeIcon` does this by itself: pies, the reel, recall, notifications. "Ember's app icons" in System Settings → Tick-Tock → Look and Sound turns it off (`[Theme] AppIcons`), and every app shows the icon it came with.
- **In the rest of Plasma**, where Ember's icon theme is chosen. The Ember global theme names it.

**Which app gets one**
- **An app with a drawing of its own** (VLC, KeePassXC, Steam, the LibreOffice programs) always has it.
- **A kind of app** has one drawing: the browser, the mail app, the file manager and the others below. It goes to the person's default app of that kind, whichever it is, and follows a change of it at once. The others of the kind keep the icon they came with, so two browsers side by side are easy to tell apart. Where the default app has a drawing of its own, that wins.
- **Every app Breeze draws gets an Ember drawing** (the maintainer, 2026-12-22: "Draw all 330. We can narrow down what's actually used later if needed."). This replaces the rule of 2026-12-16, under which every other app kept its own icon. The drawings come on contact sheets of their own, so a later narrowing can take out whole sheets. Until an app's drawing ships, it keeps its own icon. Games without a drawing keep theirs. Tray pictures and status icons an app sends are its own.

**The default apps** are Plasma's (System Settings → Default Applications): the handlers in `mimeapps.list`, and the terminal in `kdeglobals`, which is Konsole where nothing is set. With no default set for a kind, no app has its drawing.

**In the rest of Plasma** an icon theme cannot know the default apps. There it has the apps with a drawing of their own, and the names that mean a kind itself, such as `internet-web-browser`.

**Color.** One color, the text color around them, as Breeze's line icons. So they turn dark on an amber slice, on a light color scheme and in a selected row. The gap behind a badge is a hole: whatever is behind the icon shows.

**Names.** An app's drawing answers to its desktop file ids and `Icon=` names, as the project, Flathub, Snap and the distributions publish them (`icons/ember-apps/apps.json`).
- A few apps borrow a name other things use (`printer`, `input-keyboard`). The theme does not claim those, or a printer in a file dialog would turn into an app. `ThemeIcon` finds such an app by its id (`app`), which also tells apart two apps with one icon name (KDE Connect and its SMS app). In a pie the look gives it each slice's `appId` (menu format 2, tick-tock-pie-engine#129), which the menu's owner sets on entries that start an app (a context pie's Printers).
- Snaps and AppImages often name a picture by its path, which no icon theme can replace. In Tick-Tock, `ThemeIcon` finds those through the app's desktop file. Elsewhere in Plasma they keep their picture.

## Icons of your own

Put them in `~/.local/share/icons/org.ticktock.ember`, and they count as Ember's, in Tick-Tock and (for `apps/scalable`, with Ember's icon theme chosen) in the rest of Plasma:
- `apps/scalable/<name>.svg` (or `.png`) for an app. `<name>` is its desktop file's name without `.desktop`, or its `Icon=` name.
- `kinds/<kind>.svg` for a kind, such as `kinds/browser.svg`.

Yours win over Ember's. An SVG that uses `currentColor`, or KDE's `ColorScheme-Text` class as Breeze's icons do, takes the color of the text around it; any other picture keeps its colors. New files show once the programs that draw them start again (after the next login). To go back, delete them.

## For developers

**A new glyph set.** Run the tool with the artbook's file:

```sh
tools/generate-app-icons.sh <artbook>/src/mockup-gen/app-glyphs.js
```

It takes the drawings `apps.json` uses into `drawings.json`, then writes the icons, their names and this page. It names the glyphs it leaves out. It runs in a container with Inkscape and the Inter font.

## Kinds

| Kind | Names for the kind itself |
|---|---|
| browser | `internet-web-browser` |
| mail | `internet-mail` |
| calendar |  |
| maps |  |
| filemanager | `system-file-manager` |
| terminal | `utilities-terminal` |
| texteditor |  |
| music |  |
| video |  |
| pictures |  |
| documents |  |
| archives |  |
| torrents |  |

## Apps with a drawing of their own

107 apps.

| Drawing | Names |
|---|---|
| `audacity` | `audacity`, `org.audacityteam.Audacity` |
| `azahar` | `azahar`, `org.azahar_emu.Azahar` |
| `balenaetcher` | `balena-etcher`, `balena-etcher-electron`, `balenaEtcher` |
| `blender` | `blender`, `org.blender.Blender` |
| `bluesend` | `org.kde.bluedevilsendfile` |
| `bluetoothadd` | `org.kde.bluedevilwizard` |
| `cemu` | `Cemu`, `cemu`, `info.cemu.Cemu` |
| `clamtk` | `clamtk` |
| `claude` | `claude-desktop`, `com.anthropic.Claude` |
| `crashviewer` | `org.kde.drkonqi.coredump.gui` |
| `digikam` | `digikam`, `org.kde.digikam` |
| `discord` | `com.discordapp.Discord`, `discord` |
| `discover` | `org.kde.discover`, `plasmadiscover` |
| `disks` | `gnome-disk-utility`, `gnome-disks`, `org.gnome.DiskUtility` |
| `dolphinemu` | `dolphin-emu`, `org.DolphinEmu.dolphin-emu` |
| `dosboxstaging` | `dosbox-staging`, `io.github.dosbox-staging` |
| `dosboxx` | `com.dosbox_x.DOSBox-X`, `dosbox-x` |
| `drivers` | `jockey`, `software-properties-drivers`, `software-properties-drivers-lxqt` |
| `duckstation` | `duckstation`, `duckstation-qt`, `org.duckstation.DuckStation` |
| `emojier` | `org.kde.plasma.emojier`, `preferences-desktop-emoticons` |
| `emudeck` | `EmuDeck`, `emudeck` |
| `esde` | `ES-DE`, `es-de`, `org.es_de.frontend` |
| `filelight` | `filelight`, `org.kde.filelight` |
| `filezilla` | `filezilla`, `org.filezillaproject.Filezilla` |
| `flatseal` | `com.github.tchx84.Flatseal` |
| `freetube` | `freetube`, `io.freetubeapp.FreeTube` |
| `gearlever` | `it.mijorus.gearlever` |
| `gimp` | `gimp`, `org.gimp.GIMP` |
| `gnometerminal` | `gnome-terminal`, `org.gnome.Terminal` |
| `gparted` | `gparted` |
| `handbrake` | `fr.handbrake.ghb`, `handbrake` |
| `help` | `org.gnome.Yelp`, `yelp` |
| `helpcenter` | `help-browser`, `khelpcenter`, `org.kde.khelpcenter` |
| `heroic` | `com.heroicgameslauncher.hgl`, `heroic` |
| `htop` | `htop` |
| `idle` | `idle`, `idle-python3.11`, `idle-python3.12`, `idle-python3.13`, `idle-python3.14`, `idle3` |
| `imagemagick` | `display-im6.q16`, `display-im7.q16` |
| `infocenter` | `hwinfo`, `kinfocenter`, `org.kde.kinfocenter` |
| `inkscape` | `inkscape`, `org.inkscape.Inkscape` |
| `inputmethod` | `im-config` |
| `installsystem` | `calamares` |
| `jellyfin` | `com.github.iwalton3.jellyfin-media-player`, `org.jellyfin.JellyfinDesktop` |
| `kate` | `kate`, `org.kde.kate` |
| `kcalc` | `accessories-calculator`, `kcalc`, `org.kde.kcalc` |
| `kcharselect` | `accessories-character-map`, `kcharselect`, `org.kde.kcharselect` |
| `kdeconnect` | `kdeconnect`, `org.kde.kdeconnect.app` |
| `kdeconnectind` | `org.kde.kdeconnect.nonplasma` |
| `kdeconnectsms` | `org.kde.kdeconnect.sms` |
| `kdenlive` | `kdenlive`, `org.kde.kdenlive` |
| `kdesystemsettings` | `kdesystemsettings` |
| `keepassxc` | `keepassxc`, `org.keepassxc.KeePassXC` |
| `kfind` | `kfind`, `org.kde.kfind` |
| `ksystemlog` | `ksystemlog`, `org.kde.ksystemlog`, `utilities-log-viewer` |
| `kwallet` | `kwalletmanager`, `kwalletmanager5`, `org.kde.kwalletmanager`, `org.kde.kwalletmanager5` |
| `libreoffice` | `libreoffice-startcenter`, `org.libreoffice.LibreOffice`, `org.libreoffice.LibreOffice.startcenter` |
| `lobase` | `libreoffice-base`, `org.libreoffice.LibreOffice.base` |
| `localc` | `libreoffice-calc`, `org.libreoffice.LibreOffice.calc` |
| `lodraw` | `libreoffice-draw`, `org.libreoffice.LibreOffice.draw` |
| `loimpress` | `libreoffice-impress`, `org.libreoffice.LibreOffice.impress` |
| `lollypop` | `lollypop`, `org.gnome.Lollypop` |
| `lomath` | `libreoffice-math`, `org.libreoffice.LibreOffice.math` |
| `lowriter` | `libreoffice-writer`, `org.libreoffice.LibreOffice.writer` |
| `lutris` | `lutris`, `net.lutris.Lutris` |
| `menuedit` | `kmenuedit`, `org.kde.kmenuedit` |
| `moonlight` | `com.moonlight_stream.Moonlight`, `moonlight` |
| `nextcloud` | `Nextcloud`, `com.nextcloud.desktopclient.nextcloud`, `nextcloud` |
| `nvidiasettings` | `nvidia-settings` |
| `obs` | `com.obsproject.Studio`, `obs` |
| `openrgb` | `OpenRGB`, `openrgb`, `org.openrgb.OpenRGB` |
| `pcsx2` | `PCSX2`, `net.pcsx2.PCSX2`, `pcsx2`, `pcsx2-qt` |
| `picard` | `org.musicbrainz.Picard`, `picard` |
| `ppsspp` | `org.ppsspp.PPSSPP`, `ppsspp` |
| `printers` | `system-config-printer` |
| `prismlauncher` | `org.prismlauncher.PrismLauncher`, `prismlauncher` |
| `protonplus` | `com.vysp3r.ProtonPlus` |
| `qgis` | `org.qgis.qgis`, `qgis` |
| `qtassistant` | `assistant`, `assistant-qt5`, `assistant-qt6` |
| `qtdesigner` | `designer`, `designer-qt5`, `designer-qt6` |
| `qtlinguist` | `linguist`, `linguist-qt5`, `linguist-qt6` |
| `remmina` | `org.remmina.Remmina`, `remmina` |
| `reportproblem` | `apport`, `apport-gtk`, `apport-kde` |
| `retroarch` | `com.libretro.RetroArch`, `org.libretro.RetroArch`, `retroarch` |
| `rpcs3` | `net.rpcs3.RPCS3`, `rpcs3` |
| `rpiimager` | `org.raspberrypi.rpi-imager`, `rpi-imager` |
| `rustdesk` | `com.rustdesk.RustDesk`, `rustdesk` |
| `ryujinx` | `io.github.ryubing.Ryujinx`, `org.ryujinx.Ryujinx`, `ryujinx` |
| `scummvm` | `org.scummvm.ScummVM`, `scummvm` |
| `shadps4` | `net.shadps4.shadPS4`, `shadps4` |
| `signal` | `org.signal.Signal`, `signal`, `signal-desktop` |
| `softwaresources` | `software-properties-lxqt`, `software-properties-qt` |
| `softwareupdates` | `software-properties`, `software-properties-gtk` |
| `spectacle` | `org.kde.spectacle`, `spectacle` |
| `spotify` | `com.spotify.Client`, `spotify`, `spotify-client` |
| `steam` | `com.valvesoftware.Steam`, `steam` |
| `synaptic` | `synaptic` |
| `systemmonitor` | `org.kde.plasma-systemmonitor`, `utilities-system-monitor` |
| `systemsettings` | `preferences-system`, `systemsettings` |
| `timeshift` | `timeshift`, `timeshift-gtk` |
| `tor` | `org.torproject.torbrowser-launcher`, `tor-browser`, `torbrowser` |
| `vim` | `gvim`, `vim` |
| `virtmanager` | `org.virt_manager.virt-manager`, `virt-manager` |
| `vlc` | `org.videolan.VLC`, `vlc` |
| `volumecontrol` | `multimedia-volume-control`, `org.pulseaudio.pavucontrol`, `pavucontrol` |
| `vscode` | `code`, `com.visualstudio.code`, `visual-studio-code`, `vscode` |
| `winetricks` | `winetricks` |
| `winezgui` | `io.github.fastrizwaan.WineZGUI` |
| `xemu` | `app.xemu.xemu`, `xemu` |
