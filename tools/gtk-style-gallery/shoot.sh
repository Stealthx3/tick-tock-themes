#!/bin/sh
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Pictures of Ember's controls in Qt and GTK side by side, for comparing the
# GTK theme with the Qt style (docs/gtk-theme.md, "Matching the Qt style").
# Run it under a fresh X server, in a container or the lab, never in a
# person's session:
#
#   xvfb-run -a -s "-screen 0 1920x1200x24 -br" tools/gtk-style-gallery/shoot.sh \
#       <out> <prefix> <qt-style-gallery> [<gtk font>]
#
# <prefix> is an install prefix with share/themes/TickTockEmber,
# share/color-schemes/TickTockEmber.colors and the Qt style plugin
# (lib/qt6/plugins or lib/<triplet>/qt6/plugins). Fonts are Plasma's as the
# Ember global theme sets them (Inter Medium 11.5 pt); <gtk font> is what GTK
# is given, by default the same. Needs openbox, xcompmgr, xdotool and
# ImageMagick's import.
set -eu
out="$1"
prefix="$2"
qtgallery="$3"
gtkfont="${4:-Inter Medium 11.5}"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$out"
home="$(mktemp -d)"
export HOME="$home" XDG_CONFIG_HOME="$home/.config" XDG_CACHE_HOME="$home/.cache"
export XDG_DATA_DIRS="$prefix/share:/usr/local/share:/usr/share"
export NO_AT_BRIDGE=1 GTK_A11Y=none GDK_BACKEND=x11 GSETTINGS_BACKEND=memory
mkdir -p "$XDG_CONFIG_HOME/openbox" "$XDG_CONFIG_HOME/gtk-3.0" "$XDG_CONFIG_HOME/gtk-4.0"

# Qt: Plasma's platform theme reads kdeglobals: Ember's colors, fonts and
# widget style, as the Ember global theme leaves them.
{
    cat "$prefix/share/color-schemes/TickTockEmber.colors"
    printf '\n[General]\nColorScheme=TickTockEmber\nfont=Inter,11.5,-1,5,500,0,0,0,0,0,0,0,0,0,0,1\n'
    printf 'menuFont=Inter,11.5,-1,5,500,0,0,0,0,0,0,0,0,0,0,1\ntoolBarFont=Inter,11.5,-1,5,500,0,0,0,0,0,0,0,0,0,0,1\n'
    printf 'smallestReadableFont=Inter,9,-1,5,500,0,0,0,0,0,0,0,0,0,0,1\n'
    printf '\n[KDE]\nwidgetStyle=TickTockEmber\n\n[Icons]\nTheme=breeze-dark\n'
} >"$XDG_CONFIG_HOME/kdeglobals"
# GTK: what kde-gtk-config and the follower write.
for v in 3 4; do
    printf '[Settings]\ngtk-theme-name=TickTockEmber\ngtk-icon-theme-name=breeze-dark\ngtk-font-name=%s\ngtk-application-prefer-dark-theme=true\n' \
        "$gtkfont" >"$XDG_CONFIG_HOME/gtk-$v.0/settings.ini"
done

# No title bars, and a compositor for menus' clear corners.
cat >"$XDG_CONFIG_HOME/openbox/rc.xml" <<'EOF'
<?xml version="1.0"?>
<openbox_config xmlns="http://openbox.org/3.4/rc">
  <applications><application class="*"><decor>no</decor><position force="yes"><x>20</x><y>20</y></position></application></applications>
</openbox_config>
EOF
openbox --config-file "$XDG_CONFIG_HOME/openbox/rc.xml" >/dev/null 2>&1 &
xcompmgr >/dev/null 2>&1 &
sleep 1

plugins=""
for d in "$prefix"/lib/qt6/plugins "$prefix"/lib/*/qt6/plugins "$prefix"/plugins; do
    [ -d "$d" ] && plugins="$d${plugins:+:$plugins}"
done

shot_window() { # <name pattern> <file>
    id="$(xdotool search --sync --onlyvisible --name "$1" | head -n 1)"
    import -window "$id" "$2"
}
shot_screen() { # <file>: everything drawn, trimmed to it, the screen clear
    import -window root "$1.full.png"
    screen="$(convert "$1.full.png" -format '%[pixel:p{0,0}]' info:)"
    convert "$1.full.png" -trim +repage -transparent "$screen" "$1"
    rm -f "$1.full.png"
}
# Run a gallery until it prints "ready" (or a tool tip position), then shoot.
run_gtk() { # <file> <args...>
    file="$1"
    shift
    fifo="$home/fifo"
    rm -f "$fifo"
    mkfifo "$fifo"
    timeout 30 python3 "$here/gallery.py" "$@" >"$fifo" 2>"$file.log" &
    pid=$!
    while read -r line; do
        case "$line" in
        tooltip-at*)
            set -- $line
            xdotool mousemove $((20 + $2)) $((20 + $3))
            sleep 1.5
            ;;
        ready)
            sleep 0.3
            case "$file" in
            *menu*|*tooltip*) shot_screen "$file" ;;
            *) shot_window "GTK controls" "$file" ;;
            esac
            break
            ;;
        esac
    done <"$fifo"
    kill "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
    xdotool mousemove 1900 1180
}

# Qt Widgets under TickTockEmber, through Plasma's platform theme; offscreen,
# where its window is surely the active one (the selection is dimmed in
# inactive windows).
QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_PLUGIN_PATH="$plugins" "$qtgallery" --shot "$out" >"$out/qt.log" 2>&1 || true

run_gtk "$out/gtk3-gallery.png" --gtk 3
run_gtk "$out/gtk3-gallery-menu.png" --gtk 3 --menu
run_gtk "$out/gtk3-gallery-tooltip.png" --gtk 3 --tooltip
run_gtk "$out/gtk4-gallery.png" --gtk 4
run_gtk "$out/gtk4-gallery-menu.png" --gtk 4 --menu
run_gtk "$out/gtk4-gallery-tooltip.png" --gtk 4 --tooltip

# libadwaita: dark, Ember's colors and controls imported as the follower does.
cp "$prefix/share/themes/TickTockEmber/libadwaita/ember.css" "$XDG_CONFIG_HOME/gtk-4.0/ticktock-ember-libadwaita.css"
printf '@import url("ticktock-ember-libadwaita.css");\n' >"$XDG_CONFIG_HOME/gtk-4.0/gtk.css"
ADW_DEBUG_COLOR_SCHEME=prefer-dark ADW_DEBUG_ACCENT_COLOR=yellow run_gtk "$out/adw-gallery.png" --gtk 4 --adw
ADW_DEBUG_COLOR_SCHEME=prefer-dark ADW_DEBUG_ACCENT_COLOR=yellow run_gtk "$out/adw-gallery-menu.png" --gtk 4 --adw --menu
rm -f "$XDG_CONFIG_HOME/gtk-4.0/gtk.css"

kill %1 %2 2>/dev/null || true
rm -rf "$home"
ls "$out"
