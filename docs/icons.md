# Ember's icons

The artbook's own line icons (24-unit grid, 2-unit stroke, round caps), generated from its mockup source and `icons/artbook-ed517.json` by `tools/generate-glyphs.js`. A slice draws one by naming it in the menu's `icon`: **`tt-<key>`**. They install to the `hicolor` icon theme, so they resolve whatever icon theme the person uses, and the look tints them with the label colour. A slice whose label has no icon here (a user's folder, a contact, a reply phrase) keeps text, or its own app or file icon.

The same files are Ember's icons in the rest of Plasma too (one source, more install names; the build makes them, and `glyph_parity` fails when one set has a glyph the other lacks):
- **The icon theme `org.ticktock.ember`** has every glyph in `glyphs/tt-<key>.svg`, and under freedesktop names in `actions`, `categories`, `devices`, `places`, `preferences` and `status` (`icons/freedesktop.txt`), so Plasma and apps draw Ember's glyph wherever the artbook has one; Breeze stays the fallback. KDE drops the last parts of a name within one theme before it asks the next, so Ember links to Breeze's own file for each name its shorter ones would hide (`icons/breeze-names.txt`, written by `tools/update-breeze-names.py`: run it after changing `icons/freedesktop.txt`). Its app icons are in `docs/app-icons.md`.
- **The Plasma style `org.ticktock.ember`** has `icons/<file>.svg` for the system icons Plasma looks up there first (`icons/plasma-style.txt`); elements left out come from the icon theme.
- **In Tick-Tock** a slice asks for the `tt-` name. With Ember (the `ticktock` theme source), a freedesktop name the icon theme gives a glyph (an app's menu, `folder`) also draws the glyph (`src/renderer/iconsource.cpp`), and app icons and kinds come from the icon theme as in Plasma (`appicons.cpp`).

## The artbook's icon set, edition 5.17

Every glyph the icon pages of edition 5.17 draw (section 1.2, pp. 18 and 19; p. 17 shows a sample of them), and the ones the plates add. The plates are pictures drawn from the same set. 192 labels, 160 glyphs; 46 were drawn for 5.17 from the PDF's own vectors. 103 of them have freedesktop names in the icon theme, 21 are in the Plasma style.

| Artbook label | Page | Tick-Tock | Icon theme `org.ticktock.ember` | Plasma style `icons/` |
|---|---|---|---|---|
| Apps | 18 | `tt-apps` | `actions/applications-all`, `actions/view-app-grid`, `places/start-here-kde` | — |
| Windows | 18 | `tt-windows` | `preferences/preferences-system-windows` | — |
| Context | 18 | `tt-context` | `actions/application-menu` | — |
| Table | 18 | `tt-table` | — | — |
| Power actions | 18 | `tt-power` | `actions/system-shutdown` | `system:system-shutdown` |
| Settings | 18 | `tt-settings` | `actions/configure`, `actions/settings-configure`, `actions/gtk-preferences` | `configure:configure` |
| Music | 18 | `tt-music` | — | — |
| Favorites | 18 | `tt-favorite` | `actions/emblem-favorite`, `actions/starred`, `actions/favorite` | — |
| Search | 18 | `tt-search` | `actions/edit-find`, `actions/system-search`, `actions/search`, `preferences/plasma-search`, `preferences/krunner` | `system:system-search`, `search:search` |
| Home | 18 | `tt-home` | `actions/go-home`, `places/user-home`, `actions/go-home-large` | `go:go-home` |
| Lock | 18 | `tt-lockscreen` (drawn for 5.17) | `actions/system-lock-screen` | `system:system-lock-screen` |
| Log out | 18 | `tt-logout` (drawn for 5.17) | `actions/system-log-out` | `system:system-log-out` |
| Sleep | 18 | `tt-sleep` (drawn for 5.17) | `actions/system-suspend` | `system:system-suspend` |
| Hibernate | 18 | `tt-hibernate` (drawn for 5.17) | `actions/system-suspend-hibernate`, `actions/system-hibernate` | `system:system-suspend-hibernate` |
| Restart | 18 | `tt-restart` (drawn for 5.17) | `actions/system-reboot` | `system:system-reboot` |
| Shut down | 18 | `tt-power` | `actions/system-shutdown` | `system:system-shutdown` |
| Recent | 18 | `tt-recent` | `actions/document-open-recent`, `preferences/preferences-system-time` | `document:document-open-recent` |
| All apps | 18 | `tt-apps` | `actions/applications-all`, `actions/view-app-grid`, `places/start-here-kde` | — |
| Files | 18 | `tt-files` | `places/folder`, `places/stock_folder` | — |
| Internet | 18 | `tt-web` | `actions/globe`, `categories/applications-internet` | — |
| Office | 18 | `tt-office` (drawn for 5.17) | `categories/applications-office` | — |
| Games | 18 | `tt-gamepad` | `categories/applications-games`, `devices/input-gamepad`, `devices/input-gaming`, `preferences/preferences-desktop-gaming` | — |
| Tools | 18 | `tt-tools` (drawn for 5.17) | `categories/applications-utilities`, `categories/applications-accessories` | — |
| Terminal | 18 | `tt-terminal` (drawn for 5.17) | — | — |
| Browser | 18 | `tt-browser` | — | — |
| Mail | 18 | `tt-mail` | `actions/mail-message`, `actions/mail-unread`, `actions/view-pim-mail` | — |
| Calendar | 18 | `tt-calendar` | `actions/view-calendar`, `actions/go-jump-today`, `actions/view-calendar-day`, `actions/view-pim-calendar`, `actions/view-resource-calendar` | — |
| Notes | 18 | `tt-notes` | `actions/view-pim-notes`, `actions/note` | — |
| Camera | 18 | `tt-camera` | `devices/camera-photo` | — |
| Maps | 18 | `tt-maps` | `actions/mark-location` | — |
| Phone | 18 | `tt-phone` | `devices/smartphone`, `devices/phone` | — |
| Messages | 18 | `tt-messages` | `actions/dialog-messages` | — |
| Network | 18 | `tt-wifi` | `preferences/preferences-system-network`, `status/network-wireless`, `status/network-wireless-80`, `status/network-wireless-100`, `status/network-wireless-connected-75`, `status/network-wireless-connected-80`, `status/network-wireless-connected-100`, `status/network-wireless-signal-good`, `status/network-wireless-signal-excellent`, `status/nm-signal-75`, `status/nm-signal-100`, `status/network-wireless-on` | `network:network-wireless-80`, `network:network-wireless-100`, `network:network-wireless-connected-80`, `network:network-wireless-connected-100` |
| Bluetooth | 18 | `tt-bluetooth` | `preferences/preferences-system-bluetooth`, `status/network-bluetooth` | `preferences:preferences-system-bluetooth` |
| Display | 18 | `tt-tv` | `preferences/preferences-desktop-display`, `devices/video-television` | — |
| Sound | 18 | `tt-volume` | `preferences/preferences-desktop-sound`, `status/audio-volume-medium`, `status/audio-on` | `audio:audio-volume-medium` |
| Appearance | 18 | `tt-brush` | `actions/draw-brush`, `preferences/preferences-desktop-theme-global`, `preferences/preferences-desktop-theme`, `preferences/preferences-desktop-theme-applications` | — |
| Input | 18 | `tt-keyboard` | `preferences/preferences-desktop-peripherals`, `preferences/preferences-desktop-keyboard`, `devices/input-keyboard`, `actions/dialog-input-devices` | `input:input-keyboard` |
| Shell | 18 | `tt-home` | `actions/go-home`, `places/user-home`, `actions/go-home-large` | `go:go-home` |
| All settings | 18 | `tt-settings` | `actions/configure`, `actions/settings-configure`, `actions/gtk-preferences` | `configure:configure` |
| Previous | 18 | `tt-previous` | `actions/media-skip-backward` | — |
| Next | 18 | `tt-next` | `actions/media-skip-forward` | — |
| Seek | 18 | `tt-seek` | — | — |
| Volume | 18 | `tt-volume` | `preferences/preferences-desktop-sound`, `status/audio-volume-medium`, `status/audio-on` | `audio:audio-volume-medium` |
| Shuffle | 18 | `tt-shuffle` | `actions/media-playlist-shuffle`, `actions/shuffle` | — |
| Repeat | 18 | `tt-repeat` | `actions/media-playlist-repeat`, `actions/media-repeat-all` | — |
| Players | 18 | `tt-players` | — | — |
| Queue | 18 | `tt-queue` | `actions/view-media-playlist` | — |
| Lyrics | 18 | `tt-lyrics` | `actions/view-media-lyrics` | — |
| Cast | 18 | `tt-cast` | — | — |
| Open | 18 | `tt-open` | `actions/document-open` | — |
| Open with… | 18 | `tt-openwith` | — | — |
| Share | 18 | `tt-share` | `actions/document-share` | — |
| Rename | 18 | `tt-rename` | `actions/edit-rename` | — |
| Move to trash | 18 | `tt-delete` | `actions/edit-delete`, `actions/trash-empty`, `places/user-trash`, `places/user-trash-full`, `actions/delete`, `actions/entry-delete` | `edit:edit-delete` |
| Info | 18 | `tt-info` | `actions/documentinfo`, `actions/help-about`, `actions/info`, `status/dialog-information`, `status/data-information` | — |
| Copy | 18 | `tt-copy` | `actions/edit-copy` | — |
| Cut | 18 | `tt-cut` (drawn for 5.17) | `actions/edit-cut` | — |
| Paste | 18 | `tt-paste` (drawn for 5.17) | `actions/edit-paste` | — |
| Select all | 18 | `tt-selectall` (drawn for 5.17) | `actions/edit-select-all` | — |
| Translate | 18 | `tt-translate` | `preferences/preferences-desktop-locale` | — |
| Define | 18 | `tt-define` | — | — |
| Open in new tab | 18 | `tt-newtab` (drawn for 5.17) | `actions/tab-new`, `actions/gtk-tab-new`, `actions/tab-new-background` | — |
| New window | 18 | `tt-newwindow` | `actions/window-new` | — |
| Private window | 18 | `tt-privatewindow` (drawn for 5.17) | `actions/view-private` | — |
| Save link as… | 18 | `tt-save` | `actions/download`, `actions/document-save`, `actions/document-save-as`, `actions/document-save-all`, `actions/gtk-floppy` | — |
| Copy link | 18 | `tt-copy` | `actions/edit-copy` | — |
| Bookmark | 18 | `tt-bookmark` (drawn for 5.17) | `actions/bookmark-new`, `actions/bookmarks`, `actions/bookmarks-organize` | — |
| Extract here | 18 | `tt-extract` | `actions/archive-extract` | — |
| Archive | 18 | `tt-archive` | `actions/archive-insert` | — |
| Favorite | 18 | `tt-favorite` | `actions/emblem-favorite`, `actions/starred`, `actions/favorite` | — |
| Comment | 18 | `tt-comment` | `actions/edit-comment` | — |
| Add to Favorites | 18 | `tt-addfavorite` (drawn for 5.17) | — | — |
| Add to Table | 18 | `tt-addtable` (drawn for 5.17) | — | — |
| Uninstall | 18 | `tt-uninstall` | — | — |
| App actions | 18 | `tt-widgetactions` (drawn for 5.17) | — | — |
| Permissions | 18 | `tt-permissions` (drawn for 5.17) | — | — |
| Maximize | 18 | `tt-maximize` | `actions/window-maximize` | — |
| Keep on top | 18 | `tt-pin` | `actions/window-pin`, `actions/pin` | — |
| Tile right | 18 | `tt-snapright` | — | — |
| Move to… | 18 | `tt-moveto` | — | — |
| Close | 18 | `tt-close` | `actions/window-close`, `actions/dialog-close`, `actions/tab-close`, `actions/dialog-cancel`, `actions/gtk-cancel`, `actions/gtk-close`, `actions/gtk-no`, `actions/view-close`, `actions/document-close` | — |
| Minimize | 18 | `tt-minimize` | `actions/window-minimize` | — |
| Tile left | 18 | `tt-snapleft` | — | — |
| All desktops | 18 | `tt-alldesktops` (drawn for 5.17) | `preferences/preferences-desktop-virtual` | — |
| Other screen | 18 | `tt-otherscreen` (drawn for 5.17) | — | — |
| Next desktop | 18 | `tt-nextdesk` | — | — |
| Previous desktop | 18 | `tt-prevdesk` | — | — |
| New desktop | 18 | `tt-newdesktop` (drawn for 5.17) | — | — |
| Choose desktop… | 18 | `tt-choosedesktop` (drawn for 5.17) | — | — |
| Group with… | 18 | `tt-groupwith` (drawn for 5.17) | `actions/object-group` | — |
| Ungroup | 18 | `tt-ungroup` | `actions/object-ungroup` | — |
| Fullscreen | 18 | `tt-fullscreen` | `actions/view-fullscreen` | — |
| Add widget | 18 | `tt-addwidget` | — | — |
| Widgets | 18 | `tt-addwidget` | — | — |
| New | 18 | `tt-new` (drawn for 5.17) | — | — |
| Screens | 18 | `tt-desktop` | `devices/video-display`, `devices/computer`, `places/user-desktop`, `places/desktop`, `devices/monitor` | — |
| Desktops | 18 | `tt-nextdesk` | — | — |
| Wallpaper | 18 | `tt-picture` | `preferences/preferences-desktop-wallpaper` | — |
| Configure… | 18 | `tt-settings` | `actions/configure`, `actions/settings-configure`, `actions/gtk-preferences` | `configure:configure` |
| Resize | 18 | `tt-resize` | — | — |
| Lock in place | 18 | `tt-lock` (drawn for 5.17) | `actions/object-locked`, `actions/lock` | — |
| Remove | 18 | `tt-delete` | `actions/edit-delete`, `actions/trash-empty`, `places/user-trash`, `places/user-trash-full`, `actions/delete`, `actions/entry-delete` | `edit:edit-delete` |
| Widget actions | 18 | `tt-widgetactions` (drawn for 5.17) | — | — |
| Overlay only | 18 | `tt-overlayonly` (drawn for 5.17) | — | — |
| Mirror | 18 | `tt-mirror` (drawn for 5.17) | — | — |
| Extend | 18 | `tt-extend` (drawn for 5.17) | — | — |
| Arrange | 18 | `tt-arrange` (drawn for 5.17) | — | — |
| Only this | 18 | `tt-onlythis` (drawn for 5.17) | — | — |
| Media | 18 | `tt-play` | `actions/media-playback-start`, `categories/applications-multimedia`, `status/media-playback-playing` | `media:media-playback-playing` |
| Play | 18 | `tt-play` | `actions/media-playback-start`, `categories/applications-multimedia`, `status/media-playback-playing` | `media:media-playback-playing` |
| Pause | 18 | `tt-pause` | `actions/media-playback-pause`, `status/media-playback-paused`, `status/state-pause` | `media:media-playback-paused` |
| Wi-Fi | 19 | `tt-wifi` | `preferences/preferences-system-network`, `status/network-wireless`, `status/network-wireless-80`, `status/network-wireless-100`, `status/network-wireless-connected-75`, `status/network-wireless-connected-80`, `status/network-wireless-connected-100`, `status/network-wireless-signal-good`, `status/network-wireless-signal-excellent`, `status/nm-signal-75`, `status/nm-signal-100`, `status/network-wireless-on` | `network:network-wireless-80`, `network:network-wireless-100`, `network:network-wireless-connected-80`, `network:network-wireless-connected-100` |
| Bluetooth | 19 | `tt-bluetooth` | `preferences/preferences-system-bluetooth`, `status/network-bluetooth` | `preferences:preferences-system-bluetooth` |
| Brightness | 19 | `tt-sun` | `status/brightness-high`, `actions/high-brightness`, `devices/video-display-brightness` | — |
| Do not disturb | 19 | `tt-dnd` | `status/notifications-disabled` | `notification:notification-disabled` |
| Night light | 19 | `tt-nightlight` (drawn for 5.17) | `status/redshift-status-on` | — |
| Battery | 19 | `tt-battery` | `status/battery-070`, `status/battery-070-profile-balanced`, `status/battery-070-profile-performance`, `status/battery-070-profile-powersave`, `status/battery-080`, `status/battery-080-profile-balanced`, `status/battery-080-profile-performance`, `status/battery-080-profile-powersave`, `status/battery-good` | — |
| Tray apps | 19 | `tt-tray` | — | — |
| Move | 19 | `tt-resize` | — | — |
| Size | 19 | `tt-fullscreen` | `actions/view-fullscreen` | — |
| Clock face | 19 | `tt-recent` | `actions/document-open-recent`, `preferences/preferences-system-time` | `document:document-open-recent` |
| Always show | 19 | `tt-favorite` | `actions/emblem-favorite`, `actions/starred`, `actions/favorite` | — |
| Order | 19 | `tt-queue` | `actions/view-media-playlist` | — |
| Notifications | 19 | `tt-bell` | `preferences/preferences-desktop-notification`, `status/notifications`, `preferences/preferences-desktop-notification-bell` | `notification:notification-inactive`, `preferences:preferences-desktop-notification` |
| Reply | 19 | `tt-reply` | `actions/mail-reply-sender` | — |
| Forward | 19 | `tt-forward` | `actions/mail-forward` | — |
| React | 19 | `tt-react` | — | — |
| Snooze | 19 | `tt-timer` | `actions/chronometer` | — |
| Mute app | 19 | `tt-mute` | `status/audio-volume-muted`, `status/audio-off` | `audio:audio-volume-muted` |
| Dismiss | 19 | `tt-close` | `actions/window-close`, `actions/dialog-close`, `actions/tab-close`, `actions/dialog-cancel`, `actions/gtk-cancel`, `actions/gtk-close`, `actions/gtk-no`, `actions/view-close`, `actions/document-close` | — |
| Away | 19 | `tt-away` (drawn for 5.17) | `status/user-away`, `status/user-idle`, `status/user-away-extended` | — |
| Busy | 19 | `tt-busy` (drawn for 5.17) | `status/user-busy` | — |
| Offline | 19 | `tt-off` | `status/user-offline` | — |
| Call | 19 | `tt-call` | `actions/call-start` | — |
| Voice | 19 | `tt-voice` | — | — |
| Skip 10 s | 19 | `tt-skip` | `actions/media-seek-forward` | — |
| Back 10 s | 19 | `tt-back` | `actions/media-seek-backward` | — |
| Subtitles | 19 | `tt-subtitles` | `actions/add-subtitle` | — |
| Audio | 19 | `tt-audio` | `preferences/preferences-desktop-multimedia`, `preferences/mediacontrol` | — |
| Picture | 19 | `tt-picture` | `preferences/preferences-desktop-wallpaper` | — |
| Exit | 19 | `tt-exit` | `actions/application-exit`, `actions/gtk-quit` | — |
| Name | 19 | `tt-sortname` (drawn for 5.17) | `actions/view-sort-ascending-name`, `actions/sort-name` | — |
| Modified | 19 | `tt-sortmodified` (drawn for 5.17) | — | — |
| Type | 19 | `tt-sorttype` (drawn for 5.17) | — | — |
| Descending | 19 | `tt-descending` (drawn for 5.17) | `actions/view-sort-descending` | — |
| Ascending | 19 | `tt-ascending` (drawn for 5.17) | `actions/view-sort-ascending` | — |
| Details | 19 | `tt-info` | `actions/documentinfo`, `actions/help-about`, `actions/info`, `status/dialog-information`, `status/data-information` | — |
| Controls | 19 | `tt-controls` | — | — |
| Share clip | 19 | `tt-shareclip` | — | — |
| Hide | 19 | `tt-hide` (drawn for 5.17) | `actions/view-hidden`, `actions/password-show-off`, `actions/view-visible-off` | — |
| Manage | 19 | `tt-manage` (drawn for 5.17) | — | — |
| Screenshot | 19 | `tt-screenshot` | — | — |
| Record clip | 19 | `tt-record` | `actions/media-record` | — |
| Quit game | 19 | `tt-quit` | — | — |
| Friends | 19 | `tt-friends` | `preferences/preferences-system-users`, `actions/system-users`, `actions/system-user-list` | — |
| Go here | 19 | `tt-gohere` (drawn for 5.17) | — | — |
| Add stop | 19 | `tt-addstop` (drawn for 5.17) | — | — |
| Save place | 19 | `tt-saveplace` (drawn for 5.17) | — | — |
| Nearby | 19 | `tt-nearby` (drawn for 5.17) | — | — |
| Measure | 19 | `tt-measure` (drawn for 5.17) | — | — |
| Brush | 19 | `tt-brush` | `actions/draw-brush`, `preferences/preferences-desktop-theme-global`, `preferences/preferences-desktop-theme`, `preferences/preferences-desktop-theme-applications` | — |
| Pencil | 19 | `tt-pencil` | `actions/draw-freehand`, `actions/document-edit` | — |
| Eraser | 19 | `tt-eraser` | `actions/draw-eraser` | — |
| Fill | 19 | `tt-fill` | `actions/fill-color`, `actions/color-fill`, `actions/format-fill-color` | — |
| Lasso | 19 | `tt-lasso` | `actions/edit-select-lasso` | — |
| Color | 19 | `tt-color` | `preferences/preferences-desktop-color` | — |
| Bring closer | 19 | `tt-closer` | — | — |
| Push away | 19 | `tt-pushaway` | — | — |
| Curve | 19 | `tt-curve` | — | — |
| Pin to wall | 19 | `tt-pin` | `actions/window-pin`, `actions/pin` | — |
| Follow me | 19 | `tt-followme` | — | — |
| Passthrough | 19 | `tt-passthrough` | `actions/view-visible`, `actions/password-show-on`, `actions/visibility` | — |
| Recenter | 19 | `tt-recenter` | — | — |
| To pinboard | 19 | `tt-pinboard` | — | — |
| Cluster | 19 | `tt-cluster` | — | — |
| Break apart | 19 | `tt-ungroup` | `actions/object-ungroup` | — |
| Flatten | 19 | `tt-curve` | — | — |
| Timer | 19 | `tt-timer` | `actions/chronometer` | — |
| Workout | 19 | `tt-workout` | — | — |
| Weather | 19 | `tt-weather` | — | — |
| Wallet | 19 | `tt-wallet` | `actions/wallet-open` | — |
| Lap | 19 | `tt-lap` | — | — |
| Water lock | 19 | `tt-water` | — | — |
| Online | 19 | `tt-online` (drawn for 5.17) | `status/user-online`, `status/user-available` | — |
| Play/Pause | 19 | `tt-pause` | `actions/media-playback-pause`, `status/media-playback-paused`, `status/state-pause` | `media:media-playback-paused` |
| End | 19 | `tt-stop` | `actions/media-playback-stop`, `actions/process-stop`, `status/media-playback-stopped` | `media:media-playback-stopped` |
| Messages (the recall button) | 94 (plate) | `tt-messages` | `actions/dialog-messages` | — |
| Cloud (status band) | 94 (plate) | `tt-cloud` | — | — |
| Gamepad (tray app) | 94 (plate) | `tt-gamepad` | `categories/applications-games`, `devices/input-gamepad`, `devices/input-gaming`, `preferences/preferences-desktop-gaming` | — |
| Muted (status band) | 102 (plate) | `tt-mute` | `status/audio-volume-muted`, `status/audio-off` | `audio:audio-volume-muted` |
| Key (tray app) | 102 (plate) | `tt-key` | `status/dialog-password` | — |

## For the next edition

The artbook does not draw these 50 glyphs. The maintainer chose them on 2026-12-18 from a contact sheet, all but the outlined folders: a person's folders and plain folders keep Breeze's solid ones; Sort by and View came from a second sheet the same day. View has no freedesktop name, because `view-list-icons` is also the button that shows a folder as icons. The drawings are in `icons/artbook-next.json`, for the next edition's icon pages.

| Glyph | Tick-Tock | Icon theme `org.ticktock.ember` | Plasma style `icons/` |
|---|---|---|---|
| Wi-Fi, no signal | `tt-wifi-0` | `status/network-wireless-0`, `status/network-wireless-connected-00`, `status/network-wireless-signal-none`, `status/nm-signal-00` | `network:network-wireless-0`, `network:network-wireless-connected-00` |
| Wi-Fi, weak | `tt-wifi-1` | `status/network-wireless-20`, `status/network-wireless-connected-20`, `status/network-wireless-connected-25`, `status/network-wireless-signal-weak`, `status/nm-signal-25` | `network:network-wireless-20`, `network:network-wireless-connected-20` |
| Wi-Fi, fair | `tt-wifi-2` | `status/network-wireless-40`, `status/network-wireless-60`, `status/network-wireless-connected-40`, `status/network-wireless-connected-50`, `status/network-wireless-connected-60`, `status/network-wireless-signal-ok`, `status/nm-signal-50` | `network:network-wireless-40`, `network:network-wireless-60`, `network:network-wireless-connected-40`, `network:network-wireless-connected-60` |
| Volume, low | `tt-volume-low` | `status/audio-volume-low` | `audio:audio-volume-low` |
| Volume, high | `tt-volume-high` | `status/audio-volume-high` | `audio:audio-volume-high` |
| Battery, empty | `tt-battery-empty` | `status/battery-000`, `status/battery-000-profile-balanced`, `status/battery-000-profile-performance`, `status/battery-000-profile-powersave`, `status/battery-empty` | — |
| Battery, a quarter | `tt-battery-25` | `status/battery-020`, `status/battery-020-profile-balanced`, `status/battery-020-profile-performance`, `status/battery-020-profile-powersave`, `status/battery-030`, `status/battery-030-profile-balanced`, `status/battery-030-profile-performance`, `status/battery-030-profile-powersave` | — |
| Battery, half | `tt-battery-50` | `status/battery-040`, `status/battery-040-profile-balanced`, `status/battery-040-profile-performance`, `status/battery-040-profile-powersave`, `status/battery-050`, `status/battery-050-profile-balanced`, `status/battery-050-profile-performance`, `status/battery-050-profile-powersave`, `status/battery-060`, `status/battery-060-profile-balanced`, `status/battery-060-profile-performance`, `status/battery-060-profile-powersave` | — |
| Battery, full | `tt-battery-full` | `status/battery-090`, `status/battery-090-profile-balanced`, `status/battery-090-profile-performance`, `status/battery-090-profile-powersave`, `status/battery-100`, `status/battery-100-profile-balanced`, `status/battery-100-profile-performance`, `status/battery-100-profile-powersave`, `status/battery-full` | — |
| Mute a ringing phone | `tt-mutering` | — | — |
| Decline a call | `tt-decline` | `actions/call-stop` | — |
| Warning | `tt-warning` | `status/dialog-warning`, `status/data-warning` | — |
| Copy to… | `tt-copyto` | — | — |
| New folder | `tt-newfolder` | `actions/folder-new`, `actions/folder-add` | — |
| Delete for good | `tt-deleteforever` | `actions/edit-delete-shred` | — |
| Properties | `tt-properties` | `actions/document-properties`, `actions/gtk-properties`, `actions/dialog-object-properties` | — |
| Duplicate | `tt-duplicate` | `actions/edit-duplicate` | — |
| Copy location | `tt-copylocation` | `actions/edit-copy-path` | — |
| Link | `tt-link` | `actions/edit-link`, `actions/insert-link`, `actions/link` | — |
| Upload | `tt-upload` | — | — |
| Tags | `tt-tag` | `actions/tag` | — |
| Undo | `tt-undo` | `actions/edit-undo` | — |
| Redo | `tt-redo` | `actions/edit-redo` | — |
| OK, Keep | `tt-check` | `actions/dialog-ok`, `actions/dialog-ok-apply`, `actions/checkmark`, `actions/gtk-apply`, `actions/gtk-ok`, `actions/gtk-yes`, `status/data-success`, `status/task-complete`, `status/dialog-positive` | — |
| Add | `tt-add` | `actions/list-add`, `actions/gtk-add`, `actions/value-increase`, `actions/spinbox-increase` | — |
| Remove from a list | `tt-remove` | `actions/list-remove`, `actions/value-decrease`, `actions/spinbox-decrease` | — |
| Refresh | `tt-refresh` | `actions/view-refresh` | — |
| New document | `tt-newdocument` | `actions/document-new` | — |
| Restore a window | `tt-restore` | `actions/window-restore`, `actions/view-restore` | — |
| No border | `tt-noborder` | — | — |
| Menu bar | `tt-menubar` | — | — |
| Keep below | `tt-keepbelow` | `actions/window-keep-below` | — |
| Top left quarter | `tt-tiletopleft` | — | — |
| Top right quarter | `tt-tiletopright` | — | — |
| Bottom left quarter | `tt-tilebottomleft` | — | — |
| Bottom right quarter | `tt-tilebottomright` | — | — |
| Force close | `tt-forceclose` | — | — |
| Shortcut… | `tt-shortcut` | `actions/configure-shortcuts`, `actions/help-keybord-shortcuts`, `preferences/preferences-desktop-keyboard-shortcut` | — |
| Window rules… | `tt-windowrules` | `preferences/preferences-system-windows-actions` | — |
| Switch user | `tt-switchuser` | `actions/system-switch-user` | — |
| More | `tt-more` | `actions/overflow-menu`, `actions/view-more-symbolic` | — |
| Wired network | `tt-wired` | `devices/network-wired`, `status/network-wired-activated`, `status/nm-device-wired` | — |
| Repeat one | `tt-repeat-one` | `actions/media-playlist-repeat-song`, `actions/media-repeat-single` | — |
| Automatic | `tt-auto` | — | — |
| Balanced power | `tt-balanced` | `status/battery-profile-balanced` | — |
| Performance power | `tt-performance` | `status/battery-profile-performance` | — |
| Bluetooth off | `tt-bluetooth-off` | `status/network-bluetooth-inactive` | — |
| Bluetooth connected | `tt-bluetooth-connected` | `status/network-bluetooth-activated` | — |
| Sort by | `tt-sort` | `actions/view-sort` | — |
| View | `tt-view` | — | — |

**Levels.** A reading between two pictures takes the nearer one: Wi-Fi `tt-wifi-0`, `-1`, `-2`, `tt-wifi`; volume `tt-volume-low`, `tt-volume`, `tt-volume-high`; battery `tt-battery-empty`, `-25`, `-50`, `tt-battery`, `tt-battery-full`. Breeze's names that say more than the level (a locked or limited network, volume over 100%) stay Breeze's. The Plasma style's battery is drawn from parts and stays Breeze's too.

## Breeze's other pictures

Ember draws every picture Breeze has (the maintainer, 2026-12-22), everyday KDE pictures first, a sheet of up to 48 at a time; each sheet is approved before it ships. These 240 come from those sheets, in `icons/breeze-sheets.json`. Folders are Ember's too from now on: the choice of 2026-12-18 to keep Breeze's solid folders is replaced.

| Glyph | Sheet | Tick-Tock | Icon theme `org.ticktock.ember` |
|---|---|---|---|
| Desktop settings | 1, no. 1 | `tt-desktopsettings` | `preferences/preferences-desktop` |
| Run | 1, no. 2 | `tt-run` | `actions/system-run`, `actions/gtk-execute` |
| Next (go) | 1, no. 3 | `tt-gonext` | `actions/go-next`, `actions/arrow-right`, `actions/go-next-view`, `actions/go-next-view-page` |
| Previous (go) | 1, no. 4 | `tt-goprevious` | `actions/go-previous`, `actions/arrow-left`, `actions/go-previous-view`, `actions/go-previous-view-page` |
| Error | 1, no. 5 | `tt-error` | `status/dialog-error`, `status/data-error` |
| Pointer, select | 1, no. 6 | `tt-pointer` | `actions/arrow`, `actions/cursor-arrow`, `actions/edit-select`, `actions/pointer`, `actions/tool-pointer` |
| Preview | 1, no. 7 | `tt-preview` | `actions/view-preview`, `actions/fileview-preview` |
| Clear | 1, no. 8 | `tt-clear` | `actions/edit-clear`, `actions/gtk-clear` |
| Power management | 1, no. 9 | `tt-powersettings` | `preferences/preferences-system-power-management` |
| Open folder | 1, no. 10 | `tt-openfolder` | `actions/document-open-folder` |
| Revert | 1, no. 11 | `tt-revert` | `actions/document-revert`, `actions/edit-reset` |
| Connect | 1, no. 12 | `tt-connect` | `actions/network-connect`, `actions/gtk-connect` |
| Report a bug | 1, no. 13 | `tt-bug` | `actions/tools-report-bug` |
| Zoom in | 1, no. 14 | `tt-zoomin` | `actions/zoom-in`, `actions/file-zoom-in`, `actions/zoom-in-large` |
| Hard disk | 1, no. 15 | `tt-harddisk` | `devices/drive`, `devices/drive-harddisk` |
| Handbook | 1, no. 16 | `tt-handbook` | `actions/help-contents` |
| Disconnect | 1, no. 17 | `tt-disconnect` | `actions/network-disconnect`, `actions/gtk-disconnect` |
| Filter | 1, no. 18 | `tt-filter` | `actions/view-filter`, `actions/dialog-filters`, `preferences/preferences-desktop-filter` |
| Icons view | 1, no. 19 | `tt-iconview` | `actions/view-list-icons` |
| Clear the field | 1, no. 20 | `tt-clearfield` | `actions/edit-clear-locationbar-ltr` |
| Other apps | 1, no. 21 | `tt-otherapps` | `categories/applications-other` |
| Fonts | 1, no. 22 | `tt-fonts` | `preferences/preferences-desktop-font` |
| Import | 1, no. 23 | `tt-import` | `actions/document-import` |
| Plasma workspace | 1, no. 24 | `tt-workspace` | `preferences/preferences-desktop-plasma`, `preferences/plasmashell` |
| New appointment | 1, no. 25 | `tt-newappointment` | `actions/appointment-new` |
| Transform, scale | 1, no. 26 | `tt-transform` | `actions/dialog-transform`, `actions/transform-scale` |
| Send | 1, no. 27 | `tt-send` | `actions/document-send` |
| Clear all, clear history | 1, no. 28 | `tt-clearall` | `actions/edit-clear-all`, `actions/edit-clear-history` |
| Sync folder | 1, no. 29 | `tt-foldersync` | `actions/folder-sync`, `actions/dirsync` |
| Go to, jump | 1, no. 30 | `tt-jump` | `actions/go-jump`, `actions/go-jump-locationbar` |
| Send mail | 1, no. 31 | `tt-mailsend` | `actions/mail-send` |
| Menu | 1, no. 32 | `tt-menu` | `actions/show-menu` |
| Sound card | 1, no. 33 | `tt-soundcard` | `devices/audio-card` |
| Mouse | 1, no. 34 | `tt-mouse` | `devices/input-mouse`, `preferences/preferences-desktop-mouse` |
| Removable drive | 1, no. 35 | `tt-usbstick` | `preferences/drive-removable-media`, `devices/drive-removable-media-usb`, `devices/drive-removable-media-usb-pendrive` |
| Font, text style | 1, no. 36 | `tt-fontface` | `actions/dialog-text-and-font`, `actions/font-face`, `actions/gtk-select-font` |
| Export | 1, no. 37 | `tt-export` | `actions/document-export` |
| Group | 1, no. 38 | `tt-group` | `actions/view-group` |
| Details view | 1, no. 39 | `tt-detailsview` | `actions/view-list-details`, `actions/view-process-all` |
| System | 1, no. 40 | `tt-system` | `categories/applications-system` |
| On-screen keyboard | 1, no. 41 | `tt-virtualkeyboard` | `devices/input-keyboard-virtual`, `status/input-keyboard-virtual-on` |
| Server | 1, no. 42 | `tt-server` | `places/network-server`, `places/network-workgroup` |
| Disks and devices | 1, no. 43 | `tt-disksdevices` | `preferences/device-notifier` |
| Display color | 1, no. 44 | `tt-displaycolor` | `preferences/preferences-desktop-display-color` |
| Displays | 1, no. 45 | `tt-displays` | `preferences/preferences-desktop-display-randr` |
| User account | 1, no. 46 | `tt-account` | `preferences/preferences-desktop-user` |
| GNOME/GTK app style | 1, no. 47 | `tt-gtkstyle` | `preferences/preferences-gtk-config`, `preferences/kde-gtk-config`, `preferences/gtkconfig` |
| Duplicate window | 1, no. 48 | `tt-duplicatewindow` | `preferences/window-duplicate` |
| Airplane mode | 2, no. 1 | `tt-airplane` | `status/flightmode-on` |
| Pen tablet | 2, no. 2 | `tt-pentablet` | `devices/input-tablet` |
| Touchpad | 2, no. 3 | `tt-touchpad` | `devices/input-touchpad`, `status/input-touchpad-on`, `status/touchpad_enabled`, `preferences/preferences-desktop-touchpad` |
| Remote control | 2, no. 4 | `tt-remote` | `devices/input-tvremote` |
| Battery (a device's) | 2, no. 5 | `tt-batterydevice` | `devices/battery` |
| No battery | 2, no. 6 | `tt-nobattery` | `status/battery-missing` |
| Keep awake | 2, no. 7 | `tt-keepawake` | `status/system-suspend-inhibited` |
| External drive | 2, no. 8 | `tt-externaldrive` | — |
| SD card | 2, no. 9 | `tt-sdcard` | `devices/media-flash`, `devices/media-flash-sd-mmc`, `devices/media-flash-memory-stick`, `devices/media-flash-smart-media` |
| Disc | 2, no. 10 | `tt-disc` | `devices/media-optical`, `devices/drive-optical`, `devices/media-optical-dvd` |
| Audio CD | 2, no. 11 | `tt-audiocd` | `devices/media-optical-audio` |
| Partition | 2, no. 12 | `tt-partition` | `devices/drive-partition` |
| Mount | 2, no. 13 | `tt-mount` | `actions/media-mount` |
| Eject | 2, no. 14 | `tt-eject` | `actions/media-eject` |
| Removable devices | 2, no. 15 | `tt-removable` | — |
| Accessibility | 2, no. 16 | `tt-accessibility` | `preferences/preferences-desktop-accessibility`, `preferences/kaccess` |
| Keyboard layout | 2, no. 17 | `tt-keyboardlayout` | `status/keyboard-layout` |
| Printer | 2, no. 18 | `tt-printer` | `devices/printer`, `devices/printer-laser`, `devices/cupsprinter`, `preferences/preferences-devices-printer`, `actions/document-print` |
| Vault | 2, no. 19 | `tt-vault` | — |
| On-screen keyboard off | 2, no. 20 | `tt-virtualkeyboardoff` | `status/input-keyboard-virtual-off` |
| Updates available | 2, no. 21 | `tt-updates` | `status/update-low`, `status/software-updates-updates` |
| Up to date | 2, no. 22 | `tt-uptodate` | `status/update-none`, `status/system-software-update` |
| Presentation | 2, no. 23 | `tt-presentation` | `actions/view-presentation` |
| Split view, add pane | 2, no. 24 | `tt-splitnew` | `actions/view-right-new` |
| Split view, close pane | 2, no. 25 | `tt-splitclose` | `actions/view-right-close` |
| Zoom out | 2, no. 26 | `tt-zoomout` | `actions/zoom-out`, `actions/file-zoom-out`, `actions/zoom-out-large` |
| Actual size | 2, no. 27 | `tt-zoomoriginal` | `actions/zoom-original` |
| Development | 2, no. 28 | `tt-development` | `categories/applications-development` |
| Webcam | 2, no. 29 | `tt-webcam` | `devices/camera-web`, `status/camera-on`, `status/camera-ready` |
| Animations | 2, no. 30 | `tt-animations` | `preferences/preferences-desktop-animations` |
| Cursors | 2, no. 31 | `tt-cursors` | `preferences/preferences-desktop-cursors` |
| Desktop effects | 2, no. 32 | `tt-effects` | `preferences/preferences-desktop-effects` |
| Icons (settings) | 2, no. 33 | `tt-iconsettings` | `preferences/preferences-desktop-icons` |
| Window decorations | 2, no. 34 | `tt-windowdecorations` | `preferences/preferences-desktop-theme-windowdecorations` |
| Thunderbolt | 2, no. 35 | `tt-thunderbolt` | `preferences/preferences-desktop-thunderbolt` |
| Disk health | 2, no. 36 | `tt-diskhealth` | `preferences/preferences-smart-status` |
| Select none | 2, no. 37 | `tt-selectnone` | `actions/edit-select-none` |
| Keep above others | 2, no. 38 | `tt-keepabove` | `actions/window-keep-above` |
| Attachment | 2, no. 39 | `tt-attachment` | `actions/mail-attachment` |
| Grid | 2, no. 40 | `tt-grid` | `actions/view-grid`, `actions/show-grid`, `actions/dialog-rows-and-columns` |
| Touchscreen | 2, no. 41 | `tt-touchscreen` | `devices/input-touchscreen`, `preferences/preferences-desktop-touchscreen` |
| Identity | 2, no. 42 | `tt-identity` | `places/user-identity` |
| Activities | 2, no. 43 | `tt-activities` | `preferences/preferences-desktop-activities` |
| File associations | 2, no. 44 | `tt-filetypes` | `preferences/preferences-desktop-filetype-association` |
| Up | 2, no. 45 | `tt-goup` | `actions/go-up`, `actions/arrow-up`, `actions/go-parent-folder` |
| Down | 2, no. 46 | `tt-godown` | `actions/go-down`, `actions/arrow-down` |
| Replace | 2, no. 47 | `tt-replace` | `actions/document-replace` |
| Screen saver | 2, no. 48 | `tt-screensaver` | `preferences/preferences-desktop-screensaver` |
| Wizard | 3, no. 1 | `tt-wizard` | `actions/tools-wizard`, `actions/quickwizard` |
| Upgrade the system | 3, no. 2 | `tt-upgrade` | `actions/system-upgrade`, `status/software-updates-release` |
| Week | 3, no. 3 | `tt-calendarweek` | `actions/view-calendar-week`, `actions/view-calendar-workweek` |
| Upcoming days | 3, no. 4 | `tt-upcoming` | `actions/view-calendar-upcoming-days` |
| Add pane on the left | 3, no. 5 | `tt-splitnewleft` | `actions/view-left-new` |
| Close the left pane | 3, no. 6 | `tt-splitcloseleft` | `actions/view-left-close` |
| Other settings | 3, no. 7 | `tt-otherprefs` | `preferences/preferences-other` |
| Windows network shares | 3, no. 8 | `tt-smbshare` | `preferences/preferences-system-network-share-windows` |
| Printer, error | 3, no. 9 | `tt-printererror` | `status/printer-error` |
| Printer, needs attention | 3, no. 10 | `tt-printerwarning` | `status/printer-warning` |
| Security, low | 3, no. 11 | `tt-securitylow` | `status/security-low` |
| Security, medium | 3, no. 12 | `tt-securitymedium` | `status/security-medium` |
| Security, high | 3, no. 13 | `tt-securityhigh` | `status/security-high` |
| New contact | 3, no. 14 | `tt-newcontact` | `actions/address-book-new` |
| Align left | 3, no. 15 | `tt-alignleft` | `actions/align-horizontal-left`, `actions/object-align-horizontal-left-calligra` |
| Scripts | 3, no. 16 | `tt-scripts` | `actions/dialog-scripts` |
| New from template | 3, no. 17 | `tt-fromtemplate` | `actions/document-new-from-template`, `actions/template` |
| Move | 3, no. 18 | `tt-move` | `actions/edit-move` |
| Opacity | 3, no. 19 | `tt-opacity` | `actions/edit-opacity` |
| Invert selection | 3, no. 20 | `tt-selectinvert` | `actions/edit-select-invert` |
| First | 3, no. 21 | `tt-gofirst` | `actions/go-first`, `actions/go-first-view`, `actions/go-first-view-page` |
| Last | 3, no. 22 | `tt-golast` | `actions/go-last`, `actions/go-last-view`, `actions/go-last-view-page` |
| New message | 3, no. 23 | `tt-newmail` | `actions/mail-message-new` |
| Reply to all | 3, no. 24 | `tt-replyall` | `actions/mail-reply-all` |
| Sign-in prompt | 3, no. 25 | `tt-userprompt` | `actions/system-user-prompt` |
| QR code | 3, no. 26 | `tt-qrcode` | `actions/view-barcode-qr` |
| Holiday | 3, no. 27 | `tt-holiday` | `actions/view-calendar-holiday` |
| History | 3, no. 28 | `tt-history` | `actions/view-history` |
| Reader mode | 3, no. 29 | `tt-readermode` | `actions/view-readermode` |
| Window list | 3, no. 30 | `tt-windowlist` | `actions/window-list` |
| Zoom to fit | 3, no. 31 | `tt-zoomfit` | `actions/zoom-fit-best`, `actions/zoom-draw`, `actions/page-zoom` |
| Speakers | 3, no. 32 | `tt-speakers` | `devices/audio-speakers` |
| Video camera | 3, no. 33 | `tt-videocamera` | `devices/camera-video` |
| Laptop | 3, no. 34 | `tt-laptop` | `devices/computer-laptop` |
| Disk array | 3, no. 35 | `tt-multidisk` | `devices/drive-multidisk` |
| Media player | 3, no. 36 | `tt-mediaplayer` | `devices/multimedia-player` |
| File search | 3, no. 37 | `tt-filesearch` | `preferences/preferences-desktop-baloo` |
| Default apps | 3, no. 38 | `tt-defaultapps` | `preferences/preferences-desktop-default-applications` |
| Feedback | 3, no. 39 | `tt-feedback` | `preferences/preferences-desktop-feedback` |
| Screen edges | 3, no. 40 | `tt-screenedges` | `preferences/preferences-desktop-gestures-screenedges` |
| Touch gestures | 3, no. 41 | `tt-touchgestures` | `preferences/preferences-desktop-gestures-touch` |
| Plasma style | 3, no. 42 | `tt-plasmatheme` | `preferences/preferences-desktop-plasma-theme` |
| Online accounts | 3, no. 43 | `tt-onlineaccounts` | `preferences/preferences-online-accounts` |
| Plugins | 3, no. 44 | `tt-plugin` | `preferences/preferences-plugin` |
| Firewall | 3, no. 45 | `tt-firewall` | `preferences/preferences-security-firewall` |
| Login and session | 3, no. 46 | `tt-loginsettings` | `preferences/preferences-system-login`, `preferences/ksmserver` |
| Proxy | 3, no. 47 | `tt-proxy` | `preferences/preferences-system-network-proxy` |
| Network shares | 3, no. 48 | `tt-networkshare` | `preferences/preferences-system-network-share`, `preferences/preferences-system-network-sharing` |
| Mouse battery | 4, no. 1 | `tt-mousebattery` | `devices/input-mouse-battery` |
| Background services | 4, no. 2 | `tt-services` | `preferences/preferences-system-session-services` |
| Splash screen | 4, no. 3 | `tt-splash` | `preferences/preferences-system-splash` |
| Web search keywords | 4, no. 4 | `tt-webshortcuts` | `preferences/preferences-web-browser-shortcuts` |
| UPS | 4, no. 5 | `tt-ups` | `status/battery-ups` |
| Disk quota | 4, no. 6 | `tt-diskquota` | `status/disk-quota` |
| Caps Lock | 4, no. 7 | `tt-capslock` | `status/input-caps-on`, `devices/keyboard-caps-enabled`, `devices/keyboard-caps-locked` |
| Keyboard battery | 4, no. 8 | `tt-keyboardbattery` | `status/input-keyboard-battery` |
| Keyboard backlight | 4, no. 9 | `tt-keyboardcolor` | `status/input-keyboard-color`, `status/input-keyboard-brightness` |
| Mobile network | 4, no. 10 | `tt-mobilenetwork` | `status/network-mobile-on`, `status/network-mobile-100` |
| Remove bookmark | 4, no. 11 | `tt-bookmarkremove` | `actions/bookmark-remove` |
| Open remote file | 4, no. 12 | `tt-openremote` | `actions/document-open-remote` |
| Document preview | 4, no. 13 | `tt-docpreview` | `actions/document-preview` |
| Save as template | 4, no. 14 | `tt-saveastemplate` | `actions/document-save-as-template` |
| Scan | 4, no. 15 | `tt-scan` | `actions/document-scan` |
| Clone | 4, no. 16 | `tt-clone` | `actions/edit-clone` |
| Find and replace | 4, no. 17 | `tt-findreplace` | `actions/edit-find-replace` |
| Edit image | 4, no. 18 | `tt-editimage` | `actions/edit-image` |
| Faces | 4, no. 19 | `tt-faces` | `actions/edit-image-face-show`, `actions/tag-people` |
| Select text | 4, no. 20 | `tt-selecttext` | `actions/edit-select-text` |
| Insert row below | 4, no. 21 | `tt-insertrow` | `actions/edit-table-insert-row-under` |
| Top | 4, no. 22 | `tt-gotop` | `actions/go-top` |
| Bottom | 4, no. 23 | `tt-gobottom` | `actions/go-bottom` |
| Skip ahead | 4, no. 24 | `tt-skipnext` | `actions/go-next-skip`, `actions/arrow-right-double` |
| Donate | 4, no. 25 | `tt-donate` | `actions/help-donate`, `actions/donate` |
| What's this? | 4, no. 26 | `tt-whatsthis` | `actions/help-whatsthis` |
| Mark important | 4, no. 27 | `tt-important` | `actions/mail-mark-important` |
| Mark as junk | 4, no. 28 | `tt-junk` | `actions/mail-mark-junk` |
| Not junk | 4, no. 29 | `tt-notjunk` | `actions/mail-mark-notjunk` |
| Mark as read | 4, no. 30 | `tt-mailread` | `actions/mail-read`, `actions/mail-mark-read` |
| Mark as unread | 4, no. 31 | `tt-mailunread` | `actions/mail-unread-new`, `actions/mail-mark-unread-new` |
| Replied | 4, no. 32 | `tt-replied` | `actions/mail-replied` |
| Signed | 4, no. 33 | `tt-signed` | `actions/mail-signed`, `actions/mail-signed-full`, `actions/mail-signed-fully` |
| Add to playlist | 4, no. 34 | `tt-playlistappend` | `actions/media-playlist-append` |
| Unlock | 4, no. 35 | `tt-unlock` | `actions/object-unlocked`, `actions/unlock` |
| Build | 4, no. 36 | `tt-build` | `actions/run-build` |
| Update and restart | 4, no. 37 | `tt-rebootupdate` | `actions/system-reboot-update` |
| Update and shut down | 4, no. 38 | `tt-shutdownupdate` | `actions/system-shutdown-update` |
| Tasks | 4, no. 39 | `tt-tasks` | `actions/view-calendar-tasks`, `actions/view-task`, `actions/view-pim-tasks` |
| Tree view | 4, no. 40 | `tt-treeview` | `actions/view-list-tree`, `actions/view-process-tree` |
| Equalizer | 4, no. 41 | `tt-equalizer` | `actions/view-media-equalizer` |
| Journal | 4, no. 42 | `tt-journal` | `actions/view-pim-journal`, `actions/view-calendar-journal` |
| Shade | 4, no. 43 | `tt-shade` | `actions/window-shade` |
| Unshade | 4, no. 44 | `tt-unshade` | `actions/window-unshade` |
| Graphics | 4, no. 45 | `tt-graphics` | `categories/applications-graphics` |
| Science | 4, no. 46 | `tt-science` | `categories/applications-science` |
| Network card | 4, no. 47 | `tt-networkcard` | `devices/network-card` |
| Database server | 4, no. 48 | `tt-database` | `places/network-server-database`, `places/server-database` |
| Update text frame | 5, no. 1 | `tt-textframeupdate` | `actions/edit-text-frame-update` |
| New message to a list | 5, no. 2 | `tt-newmaillist` | `actions/mail-message-new-list` |
| Signed and verified | 5, no. 3 | `tt-signedverified` | `actions/mail-signed-verified` |
| Show background | 5, no. 4 | `tt-showbackground` | `actions/show-background` |
| Graphics effects | 5, no. 5 | `tt-gpueffects` | `actions/show-gpu-effects` |
| Text list | 5, no. 6 | `tt-listtext` | `actions/view-list-text` |
| Single page | 5, no. 7 | `tt-singlepage` | `actions/view-pages-single` |
| Page structure | 5, no. 8 | `tt-domtree` | `actions/view-web-browser-dom-tree` |
| Next window | 5, no. 9 | `tt-windownext` | `actions/window-next` |
| Zoom to width | 5, no. 10 | `tt-zoomwidth` | `actions/zoom-select-x`, `actions/zoom-fit-width` |
| Zoom to height | 5, no. 11 | `tt-zoomheight` | `actions/zoom-select-y`, `actions/zoom-fit-height` |
| Caps Lock off | 5, no. 12 | `tt-capsoff` | `devices/keyboard-caps-disabled` |
| Floppy disk | 5, no. 13 | `tt-floppy` | `devices/media-floppy` |
| Phone battery | 5, no. 14 | `tt-phonebattery` | `devices/phone-battery` |
| Processor | 5, no. 15 | `tt-cpu` | `preferences/preferences-devices-cpu` |
| Security settings | 5, no. 16 | `tt-security` | `preferences/preferences-security` |
| Startup | 5, no. 17 | `tt-startup` | `preferences/preferences-system-startup` |
| Camera off | 5, no. 18 | `tt-cameraoff` | `status/camera-off` |
| Disk quota, low | 5, no. 19 | `tt-quotalow` | `status/disk-quota-low` |
| Disk quota, high | 5, no. 20 | `tt-quotahigh` | `status/disk-quota-high` |
| Disk quota, critical | 5, no. 21 | `tt-quotacritical` | `status/disk-quota-critical` |
| Airplane mode off | 5, no. 22 | `tt-airplaneoff` | `status/flightmode-off` |
| Keyboard and mouse | 5, no. 23 | `tt-inputcombo` | `status/input-combo-on` |
| Num Lock | 5, no. 24 | `tt-numlock` | `status/input-num-on` |
| Network limited | 5, no. 25 | `tt-networklimited` | `status/network-limited` |
| Mobile networks available | 5, no. 26 | `tt-mobileavailable` | `status/network-mobile-available` |
| Mobile network off | 5, no. 27 | `tt-mobileoff` | `status/network-mobile-off` |
| Wired, limited | 5, no. 28 | `tt-wiredlimited` | `status/network-wired-activated-limited` |
| Wired, secured | 5, no. 29 | `tt-wiredlocked` | `status/network-wired-activated-locked` |
| Wi-Fi connecting | 5, no. 30 | `tt-wifiacquiring` | `status/network-wireless-acquiring` |
| Wi-Fi networks available | 5, no. 31 | `tt-wifiavailable` | `status/network-wireless-available` |
| Important updates | 5, no. 32 | `tt-updatesimportant` | `status/software-updates-important` |
| Security updates | 5, no. 33 | `tt-updatessecurity` | `status/software-updates-security` |
| Invisible | 5, no. 34 | `tt-invisible` | `status/user-invisible` |
| Edit bookmark | 5, no. 35 | `tt-bookmarkedit` | `actions/bookmark-edit` |
| Bookmarked | 5, no. 36 | `tt-bookmarked` | `actions/bookmarks-bookmarked` |
| Voicemail | 5, no. 37 | `tt-voicemail` | `actions/call-voicemail` |
| Layers | 5, no. 38 | `tt-layers` | `actions/dialog-layers` |
| Memory | 5, no. 39 | `tt-memory` | `actions/dialog-memory` |
| Documents are the same | 5, no. 40 | `tt-equal` | `actions/document-equal` |
| Compare, take left | 5, no. 41 | `tt-compareleft` | `actions/document-compareleft` |
| Compare, take right | 5, no. 42 | `tt-compareright` | `actions/document-compareright` |
| Encrypt | 5, no. 43 | `tt-encrypt` | `actions/document-edit-encrypt` |
| Decrypt | 5, no. 44 | `tt-decrypt` | `actions/document-edit-decrypt` |
| Skip back | 5, no. 45 | `tt-skipprevious` | `actions/go-previous-skip`, `actions/arrow-left-double` |
| Add user | 5, no. 46 | `tt-adduser` | `actions/list-add-user` |
| Remove user | 5, no. 47 | `tt-removeuser` | `actions/list-remove-user` |
| Favorited | 5, no. 48 | `tt-favorited` | `actions/favorite-favorited` |

## Every icon

| Icon name | Slice labels in the artbook |
|---|---|
| `tt-apps` | Apps, All apps |
| `tt-files` | Files |
| `tt-web` | Web, Internet |
| `tt-messages` | Messages |
| `tt-music` | Music |
| `tt-settings` | Settings, All settings, Configure… |
| `tt-power` | Power, Power actions, Shut down |
| `tt-search` | Search |
| `tt-home` | Home, Shell |
| `tt-open` | Open |
| `tt-extract` | Extract here |
| `tt-openwith` | Open with… |
| `tt-rename` | Rename |
| `tt-copy` | Copy, Copy link |
| `tt-moveto` | Move to… |
| `tt-share` | Share |
| `tt-delete` | Delete, Move to trash, Remove |
| `tt-archive` | Archive |
| `tt-info` | Details, Info |
| `tt-favorite` | Favorite, Favorites, Always show |
| `tt-comment` | Comment |
| `tt-close` | Close all, Close, Dismiss |
| `tt-minimize` | Minimize |
| `tt-maximize` | Maximize |
| `tt-snapleft` | Snap left, Tile left |
| `tt-snapright` | Snap right, Tile right |
| `tt-sidebyside` | Side by side |
| `tt-pin` | Keep on top, Pin to wall, Pin |
| `tt-nextdesk` | Next desktop, Desktops |
| `tt-resize` | Resize, Move |
| `tt-fullscreen` | Fullscreen, Size |
| `tt-overview` | Overview |
| `tt-expose` |  |
| `tt-reply` | Reply |
| `tt-forward` | Forward |
| `tt-react` | React |
| `tt-save` | Save, Save link as… |
| `tt-translate` | Translate |
| `tt-define` | Define |
| `tt-highlight` | Highlight |
| `tt-readaloud` | Read aloud |
| `tt-wifi` | Wi-Fi, Network |
| `tt-bluetooth` | Bluetooth |
| `tt-torch` | Torch |
| `tt-dnd` | Do not disturb |
| `tt-rotate` | Rotate |
| `tt-rotatelock` | Rotate lock |
| `tt-hotspot` | Hotspot |
| `tt-keyboard` | Keyboard, Input |
| `tt-brush` | Brush, Appearance |
| `tt-pencil` | Pencil |
| `tt-eraser` | Eraser |
| `tt-fill` | Fill |
| `tt-lasso` | Lasso |
| `tt-color` | Color |
| `tt-play` | Play, Resume, Media |
| `tt-pause` | Pause, Play/Pause |
| `tt-next` | Next |
| `tt-previous` | Previous |
| `tt-skip` | Skip 10 s |
| `tt-back` | Back 10 s |
| `tt-subtitles` | Subtitles |
| `tt-audio` | Audio |
| `tt-picture` | Picture, Wallpaper |
| `tt-exit` | Exit |
| `tt-volume` | Volume, Sound |
| `tt-shuffle` | Shuffle |
| `tt-queue` | Queue, Order |
| `tt-lyrics` | Lyrics |
| `tt-miniplayer` | Mini player |
| `tt-cast` | Cast |
| `tt-controls` | Controls |
| `tt-tv` | Watch, TV / HTPC, Display |
| `tt-gamepad` | Games |
| `tt-headphones` | Listen |
| `tt-friends` | Friends |
| `tt-screenshot` | Screenshot |
| `tt-record` | Record clip |
| `tt-shareclip` | Share clip |
| `tt-quit` | Quit game |
| `tt-desktop` | Desktop, Screens |
| `tt-recenter` | Recenter |
| `tt-uninstall` | Uninstall |
| `tt-closer` | Bring closer |
| `tt-pushaway` | Push away |
| `tt-curve` | Flatten, Curve |
| `tt-followme` | Follow me |
| `tt-passthrough` | Passthrough |
| `tt-timer` | Timer, Snooze |
| `tt-workout` | Workout |
| `tt-weather` | Weather |
| `tt-wallet` | Wallet |
| `tt-call` | Call |
| `tt-voice` | Voice |
| `tt-lap` | Lap |
| `tt-water` | Water lock |
| `tt-stop` | End |
| `tt-camera` | Camera |
| `tt-browser` | Browser |
| `tt-mail` | Mail |
| `tt-maps` | Maps |
| `tt-calendar` | Calendar |
| `tt-notes` | Notes |
| `tt-phone` | Phone |
| `tt-recent` | Recent, Clock face |
| `tt-ticktock` |  |
| `tt-documents` | Documents |
| `tt-downloads` | Downloads |
| `tt-pictures` | Pictures |
| `tt-videos` | Videos |
| `tt-off` | Off, Offline |
| `tt-mute` | Mute app |
| `tt-tablet` | Tablet |
| `tt-xr` | XR |
| `tt-watch` |  |
| `tt-here` | Here |
| `tt-folderpick` | Folder… |
| `tt-windows` | Windows |
| `tt-movegroup` | Move to group |
| `tt-ungroup` | Break apart, Ungroup |
| `tt-newwindow` | New window |
| `tt-ask` | Ask |
| `tt-size2` |  |
| `tt-size6` |  |
| `tt-size12` |  |
| `tt-size24` |  |
| `tt-size48` |  |
| `tt-table` | Table |
| `tt-ret` |  |
| `tt-context` | Context |
| `tt-pinboard` | To pinboard |
| `tt-cluster` | Cluster |
| `tt-battery` | Battery |
| `tt-batlow` |  |
| `tt-charging` |  |
| `tt-offline` |  |
| `tt-mic` |  |
| `tt-cloud` |  |
| `tt-key` |  |
| `tt-sun` | Brightness |
| `tt-tray` | Tray apps |
| `tt-bell` | Notifications |
| `tt-saver` |  |
| `tt-vpn` |  |
| `tt-repeat` | Repeat |
| `tt-players` | Players |
| `tt-seek` | Seek |
| `tt-lockscreen` | Lock |
| `tt-logout` | Log out |
| `tt-sleep` | Sleep |
| `tt-hibernate` | Hibernate |
| `tt-restart` | Restart |
| `tt-office` | Office |
| `tt-tools` | Tools |
| `tt-terminal` | Terminal |
| `tt-cut` | Cut |
| `tt-paste` | Paste |
| `tt-selectall` | Select all |
| `tt-newtab` | Open in new tab |
| `tt-privatewindow` | Private window |
| `tt-bookmark` | Bookmark |
| `tt-addfavorite` | Add to Favorites |
| `tt-addtable` | Add to Table |
| `tt-widgetactions` | App actions, Widget actions |
| `tt-permissions` | Permissions |
| `tt-alldesktops` | All desktops |
| `tt-otherscreen` | Other screen |
| `tt-newdesktop` | New desktop |
| `tt-choosedesktop` | Choose desktop… |
| `tt-groupwith` | Group with… |
| `tt-new` | New |
| `tt-lock` | Lock in place |
| `tt-overlayonly` | Overlay only |
| `tt-mirror` | Mirror |
| `tt-extend` | Extend |
| `tt-arrange` | Arrange |
| `tt-onlythis` | Only this |
| `tt-nightlight` | Night light |
| `tt-away` | Away |
| `tt-busy` | Busy |
| `tt-sortname` | Name |
| `tt-sortmodified` | Modified |
| `tt-sorttype` | Type |
| `tt-descending` | Descending |
| `tt-ascending` | Ascending |
| `tt-hide` | Hide |
| `tt-manage` | Manage |
| `tt-gohere` | Go here |
| `tt-addstop` | Add stop |
| `tt-saveplace` | Save place |
| `tt-nearby` | Nearby |
| `tt-measure` | Measure |
| `tt-online` | Online |
| `tt-addwidget` | Add widget, Widgets |
| `tt-prevdesk` | Previous desktop |
| `tt-wifi-0` | Wi-Fi, no signal (for the next edition) |
| `tt-wifi-1` | Wi-Fi, weak (for the next edition) |
| `tt-wifi-2` | Wi-Fi, fair (for the next edition) |
| `tt-volume-low` | Volume, low (for the next edition) |
| `tt-volume-high` | Volume, high (for the next edition) |
| `tt-battery-empty` | Battery, empty (for the next edition) |
| `tt-battery-25` | Battery, a quarter (for the next edition) |
| `tt-battery-50` | Battery, half (for the next edition) |
| `tt-battery-full` | Battery, full (for the next edition) |
| `tt-mutering` | Mute a ringing phone (for the next edition) |
| `tt-decline` | Decline a call (for the next edition) |
| `tt-warning` | Warning (for the next edition) |
| `tt-copyto` | Copy to… (for the next edition) |
| `tt-newfolder` | New folder (for the next edition) |
| `tt-deleteforever` | Delete for good (for the next edition) |
| `tt-properties` | Properties (for the next edition) |
| `tt-duplicate` | Duplicate (for the next edition) |
| `tt-copylocation` | Copy location (for the next edition) |
| `tt-link` | Link (for the next edition) |
| `tt-upload` | Upload (for the next edition) |
| `tt-tag` | Tags (for the next edition) |
| `tt-undo` | Undo (for the next edition) |
| `tt-redo` | Redo (for the next edition) |
| `tt-check` | OK, Keep (for the next edition) |
| `tt-add` | Add (for the next edition) |
| `tt-remove` | Remove from a list (for the next edition) |
| `tt-refresh` | Refresh (for the next edition) |
| `tt-newdocument` | New document (for the next edition) |
| `tt-restore` | Restore a window (for the next edition) |
| `tt-noborder` | No border (for the next edition) |
| `tt-menubar` | Menu bar (for the next edition) |
| `tt-keepbelow` | Keep below (for the next edition) |
| `tt-tiletopleft` | Top left quarter (for the next edition) |
| `tt-tiletopright` | Top right quarter (for the next edition) |
| `tt-tilebottomleft` | Bottom left quarter (for the next edition) |
| `tt-tilebottomright` | Bottom right quarter (for the next edition) |
| `tt-forceclose` | Force close (for the next edition) |
| `tt-shortcut` | Shortcut… (for the next edition) |
| `tt-windowrules` | Window rules… (for the next edition) |
| `tt-switchuser` | Switch user (for the next edition) |
| `tt-more` | More (for the next edition) |
| `tt-wired` | Wired network (for the next edition) |
| `tt-repeat-one` | Repeat one (for the next edition) |
| `tt-auto` | Automatic (for the next edition) |
| `tt-balanced` | Balanced power (for the next edition) |
| `tt-performance` | Performance power (for the next edition) |
| `tt-bluetooth-off` | Bluetooth off (for the next edition) |
| `tt-bluetooth-connected` | Bluetooth connected (for the next edition) |
| `tt-sort` | Sort by (for the next edition) |
| `tt-view` | View (for the next edition) |
| `tt-desktopsettings` | Desktop settings (coverage sheet) |
| `tt-run` | Run (coverage sheet) |
| `tt-gonext` | Next (go) (coverage sheet) |
| `tt-goprevious` | Previous (go) (coverage sheet) |
| `tt-error` | Error (coverage sheet) |
| `tt-pointer` | Pointer, select (coverage sheet) |
| `tt-preview` | Preview (coverage sheet) |
| `tt-clear` | Clear (coverage sheet) |
| `tt-powersettings` | Power management (coverage sheet) |
| `tt-openfolder` | Open folder (coverage sheet) |
| `tt-revert` | Revert (coverage sheet) |
| `tt-connect` | Connect (coverage sheet) |
| `tt-bug` | Report a bug (coverage sheet) |
| `tt-zoomin` | Zoom in (coverage sheet) |
| `tt-harddisk` | Hard disk (coverage sheet) |
| `tt-handbook` | Handbook (coverage sheet) |
| `tt-disconnect` | Disconnect (coverage sheet) |
| `tt-filter` | Filter (coverage sheet) |
| `tt-iconview` | Icons view (coverage sheet) |
| `tt-clearfield` | Clear the field (coverage sheet) |
| `tt-otherapps` | Other apps (coverage sheet) |
| `tt-fonts` | Fonts (coverage sheet) |
| `tt-import` | Import (coverage sheet) |
| `tt-workspace` | Plasma workspace (coverage sheet) |
| `tt-newappointment` | New appointment (coverage sheet) |
| `tt-transform` | Transform, scale (coverage sheet) |
| `tt-send` | Send (coverage sheet) |
| `tt-clearall` | Clear all, clear history (coverage sheet) |
| `tt-foldersync` | Sync folder (coverage sheet) |
| `tt-jump` | Go to, jump (coverage sheet) |
| `tt-mailsend` | Send mail (coverage sheet) |
| `tt-menu` | Menu (coverage sheet) |
| `tt-soundcard` | Sound card (coverage sheet) |
| `tt-mouse` | Mouse (coverage sheet) |
| `tt-usbstick` | Removable drive (coverage sheet) |
| `tt-fontface` | Font, text style (coverage sheet) |
| `tt-export` | Export (coverage sheet) |
| `tt-group` | Group (coverage sheet) |
| `tt-detailsview` | Details view (coverage sheet) |
| `tt-system` | System (coverage sheet) |
| `tt-virtualkeyboard` | On-screen keyboard (coverage sheet) |
| `tt-server` | Server (coverage sheet) |
| `tt-disksdevices` | Disks and devices (coverage sheet) |
| `tt-displaycolor` | Display color (coverage sheet) |
| `tt-displays` | Displays (coverage sheet) |
| `tt-account` | User account (coverage sheet) |
| `tt-gtkstyle` | GNOME/GTK app style (coverage sheet) |
| `tt-duplicatewindow` | Duplicate window (coverage sheet) |
| `tt-airplane` | Airplane mode (coverage sheet) |
| `tt-pentablet` | Pen tablet (coverage sheet) |
| `tt-touchpad` | Touchpad (coverage sheet) |
| `tt-remote` | Remote control (coverage sheet) |
| `tt-batterydevice` | Battery (a device's) (coverage sheet) |
| `tt-nobattery` | No battery (coverage sheet) |
| `tt-keepawake` | Keep awake (coverage sheet) |
| `tt-externaldrive` | External drive (coverage sheet) |
| `tt-sdcard` | SD card (coverage sheet) |
| `tt-disc` | Disc (coverage sheet) |
| `tt-audiocd` | Audio CD (coverage sheet) |
| `tt-partition` | Partition (coverage sheet) |
| `tt-mount` | Mount (coverage sheet) |
| `tt-eject` | Eject (coverage sheet) |
| `tt-removable` | Removable devices (coverage sheet) |
| `tt-accessibility` | Accessibility (coverage sheet) |
| `tt-keyboardlayout` | Keyboard layout (coverage sheet) |
| `tt-printer` | Printer (coverage sheet) |
| `tt-vault` | Vault (coverage sheet) |
| `tt-virtualkeyboardoff` | On-screen keyboard off (coverage sheet) |
| `tt-updates` | Updates available (coverage sheet) |
| `tt-uptodate` | Up to date (coverage sheet) |
| `tt-presentation` | Presentation (coverage sheet) |
| `tt-splitnew` | Split view, add pane (coverage sheet) |
| `tt-splitclose` | Split view, close pane (coverage sheet) |
| `tt-zoomout` | Zoom out (coverage sheet) |
| `tt-zoomoriginal` | Actual size (coverage sheet) |
| `tt-development` | Development (coverage sheet) |
| `tt-webcam` | Webcam (coverage sheet) |
| `tt-animations` | Animations (coverage sheet) |
| `tt-cursors` | Cursors (coverage sheet) |
| `tt-effects` | Desktop effects (coverage sheet) |
| `tt-iconsettings` | Icons (settings) (coverage sheet) |
| `tt-windowdecorations` | Window decorations (coverage sheet) |
| `tt-thunderbolt` | Thunderbolt (coverage sheet) |
| `tt-diskhealth` | Disk health (coverage sheet) |
| `tt-selectnone` | Select none (coverage sheet) |
| `tt-keepabove` | Keep above others (coverage sheet) |
| `tt-attachment` | Attachment (coverage sheet) |
| `tt-grid` | Grid (coverage sheet) |
| `tt-touchscreen` | Touchscreen (coverage sheet) |
| `tt-identity` | Identity (coverage sheet) |
| `tt-activities` | Activities (coverage sheet) |
| `tt-filetypes` | File associations (coverage sheet) |
| `tt-goup` | Up (coverage sheet) |
| `tt-godown` | Down (coverage sheet) |
| `tt-replace` | Replace (coverage sheet) |
| `tt-screensaver` | Screen saver (coverage sheet) |
| `tt-wizard` | Wizard (coverage sheet) |
| `tt-upgrade` | Upgrade the system (coverage sheet) |
| `tt-calendarweek` | Week (coverage sheet) |
| `tt-upcoming` | Upcoming days (coverage sheet) |
| `tt-splitnewleft` | Add pane on the left (coverage sheet) |
| `tt-splitcloseleft` | Close the left pane (coverage sheet) |
| `tt-otherprefs` | Other settings (coverage sheet) |
| `tt-smbshare` | Windows network shares (coverage sheet) |
| `tt-printererror` | Printer, error (coverage sheet) |
| `tt-printerwarning` | Printer, needs attention (coverage sheet) |
| `tt-securitylow` | Security, low (coverage sheet) |
| `tt-securitymedium` | Security, medium (coverage sheet) |
| `tt-securityhigh` | Security, high (coverage sheet) |
| `tt-newcontact` | New contact (coverage sheet) |
| `tt-alignleft` | Align left (coverage sheet) |
| `tt-scripts` | Scripts (coverage sheet) |
| `tt-fromtemplate` | New from template (coverage sheet) |
| `tt-move` | Move (coverage sheet) |
| `tt-opacity` | Opacity (coverage sheet) |
| `tt-selectinvert` | Invert selection (coverage sheet) |
| `tt-gofirst` | First (coverage sheet) |
| `tt-golast` | Last (coverage sheet) |
| `tt-newmail` | New message (coverage sheet) |
| `tt-replyall` | Reply to all (coverage sheet) |
| `tt-userprompt` | Sign-in prompt (coverage sheet) |
| `tt-qrcode` | QR code (coverage sheet) |
| `tt-holiday` | Holiday (coverage sheet) |
| `tt-history` | History (coverage sheet) |
| `tt-readermode` | Reader mode (coverage sheet) |
| `tt-windowlist` | Window list (coverage sheet) |
| `tt-zoomfit` | Zoom to fit (coverage sheet) |
| `tt-speakers` | Speakers (coverage sheet) |
| `tt-videocamera` | Video camera (coverage sheet) |
| `tt-laptop` | Laptop (coverage sheet) |
| `tt-multidisk` | Disk array (coverage sheet) |
| `tt-mediaplayer` | Media player (coverage sheet) |
| `tt-filesearch` | File search (coverage sheet) |
| `tt-defaultapps` | Default apps (coverage sheet) |
| `tt-feedback` | Feedback (coverage sheet) |
| `tt-screenedges` | Screen edges (coverage sheet) |
| `tt-touchgestures` | Touch gestures (coverage sheet) |
| `tt-plasmatheme` | Plasma style (coverage sheet) |
| `tt-onlineaccounts` | Online accounts (coverage sheet) |
| `tt-plugin` | Plugins (coverage sheet) |
| `tt-firewall` | Firewall (coverage sheet) |
| `tt-loginsettings` | Login and session (coverage sheet) |
| `tt-proxy` | Proxy (coverage sheet) |
| `tt-networkshare` | Network shares (coverage sheet) |
| `tt-mousebattery` | Mouse battery (coverage sheet) |
| `tt-services` | Background services (coverage sheet) |
| `tt-splash` | Splash screen (coverage sheet) |
| `tt-webshortcuts` | Web search keywords (coverage sheet) |
| `tt-ups` | UPS (coverage sheet) |
| `tt-diskquota` | Disk quota (coverage sheet) |
| `tt-capslock` | Caps Lock (coverage sheet) |
| `tt-keyboardbattery` | Keyboard battery (coverage sheet) |
| `tt-keyboardcolor` | Keyboard backlight (coverage sheet) |
| `tt-mobilenetwork` | Mobile network (coverage sheet) |
| `tt-bookmarkremove` | Remove bookmark (coverage sheet) |
| `tt-openremote` | Open remote file (coverage sheet) |
| `tt-docpreview` | Document preview (coverage sheet) |
| `tt-saveastemplate` | Save as template (coverage sheet) |
| `tt-scan` | Scan (coverage sheet) |
| `tt-clone` | Clone (coverage sheet) |
| `tt-findreplace` | Find and replace (coverage sheet) |
| `tt-editimage` | Edit image (coverage sheet) |
| `tt-faces` | Faces (coverage sheet) |
| `tt-selecttext` | Select text (coverage sheet) |
| `tt-insertrow` | Insert row below (coverage sheet) |
| `tt-gotop` | Top (coverage sheet) |
| `tt-gobottom` | Bottom (coverage sheet) |
| `tt-skipnext` | Skip ahead (coverage sheet) |
| `tt-donate` | Donate (coverage sheet) |
| `tt-whatsthis` | What's this? (coverage sheet) |
| `tt-important` | Mark important (coverage sheet) |
| `tt-junk` | Mark as junk (coverage sheet) |
| `tt-notjunk` | Not junk (coverage sheet) |
| `tt-mailread` | Mark as read (coverage sheet) |
| `tt-mailunread` | Mark as unread (coverage sheet) |
| `tt-replied` | Replied (coverage sheet) |
| `tt-signed` | Signed (coverage sheet) |
| `tt-playlistappend` | Add to playlist (coverage sheet) |
| `tt-unlock` | Unlock (coverage sheet) |
| `tt-build` | Build (coverage sheet) |
| `tt-rebootupdate` | Update and restart (coverage sheet) |
| `tt-shutdownupdate` | Update and shut down (coverage sheet) |
| `tt-tasks` | Tasks (coverage sheet) |
| `tt-treeview` | Tree view (coverage sheet) |
| `tt-equalizer` | Equalizer (coverage sheet) |
| `tt-journal` | Journal (coverage sheet) |
| `tt-shade` | Shade (coverage sheet) |
| `tt-unshade` | Unshade (coverage sheet) |
| `tt-graphics` | Graphics (coverage sheet) |
| `tt-science` | Science (coverage sheet) |
| `tt-networkcard` | Network card (coverage sheet) |
| `tt-database` | Database server (coverage sheet) |
| `tt-textframeupdate` | Update text frame (coverage sheet) |
| `tt-newmaillist` | New message to a list (coverage sheet) |
| `tt-signedverified` | Signed and verified (coverage sheet) |
| `tt-showbackground` | Show background (coverage sheet) |
| `tt-gpueffects` | Graphics effects (coverage sheet) |
| `tt-listtext` | Text list (coverage sheet) |
| `tt-singlepage` | Single page (coverage sheet) |
| `tt-domtree` | Page structure (coverage sheet) |
| `tt-windownext` | Next window (coverage sheet) |
| `tt-zoomwidth` | Zoom to width (coverage sheet) |
| `tt-zoomheight` | Zoom to height (coverage sheet) |
| `tt-capsoff` | Caps Lock off (coverage sheet) |
| `tt-floppy` | Floppy disk (coverage sheet) |
| `tt-phonebattery` | Phone battery (coverage sheet) |
| `tt-cpu` | Processor (coverage sheet) |
| `tt-security` | Security settings (coverage sheet) |
| `tt-startup` | Startup (coverage sheet) |
| `tt-cameraoff` | Camera off (coverage sheet) |
| `tt-quotalow` | Disk quota, low (coverage sheet) |
| `tt-quotahigh` | Disk quota, high (coverage sheet) |
| `tt-quotacritical` | Disk quota, critical (coverage sheet) |
| `tt-airplaneoff` | Airplane mode off (coverage sheet) |
| `tt-inputcombo` | Keyboard and mouse (coverage sheet) |
| `tt-numlock` | Num Lock (coverage sheet) |
| `tt-networklimited` | Network limited (coverage sheet) |
| `tt-mobileavailable` | Mobile networks available (coverage sheet) |
| `tt-mobileoff` | Mobile network off (coverage sheet) |
| `tt-wiredlimited` | Wired, limited (coverage sheet) |
| `tt-wiredlocked` | Wired, secured (coverage sheet) |
| `tt-wifiacquiring` | Wi-Fi connecting (coverage sheet) |
| `tt-wifiavailable` | Wi-Fi networks available (coverage sheet) |
| `tt-updatesimportant` | Important updates (coverage sheet) |
| `tt-updatessecurity` | Security updates (coverage sheet) |
| `tt-invisible` | Invisible (coverage sheet) |
| `tt-bookmarkedit` | Edit bookmark (coverage sheet) |
| `tt-bookmarked` | Bookmarked (coverage sheet) |
| `tt-voicemail` | Voicemail (coverage sheet) |
| `tt-layers` | Layers (coverage sheet) |
| `tt-memory` | Memory (coverage sheet) |
| `tt-equal` | Documents are the same (coverage sheet) |
| `tt-compareleft` | Compare, take left (coverage sheet) |
| `tt-compareright` | Compare, take right (coverage sheet) |
| `tt-encrypt` | Encrypt (coverage sheet) |
| `tt-decrypt` | Decrypt (coverage sheet) |
| `tt-skipprevious` | Skip back (coverage sheet) |
| `tt-adduser` | Add user (coverage sheet) |
| `tt-removeuser` | Remove user (coverage sheet) |
| `tt-favorited` | Favorited (coverage sheet) |

# App icons

Ember's line glyphs for apps are an icon theme of their own: `docs/app-icons.md`.
