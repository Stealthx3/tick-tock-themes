#!/bin/sh
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Replace gtk/breeze-gtk/ with Breeze GTK's sources at another release
# (docs/gtk-theme.md, "Keeping up"). The copy stays unchanged: everything
# Ember adds lives in gtk/ember/. Then build, run the GTK tests, and look at
# the pictures before opening the pull request.
#
# Usage: tools/update-breeze-gtk.sh <tag>      for example v6.8.5
set -eu
tag=${1:?usage: tools/update-breeze-gtk.sh <tag>}
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git clone --quiet --depth 1 --branch "$tag" https://invent.kde.org/plasma/breeze-gtk.git "$work/breeze-gtk"
dest="$root/gtk/breeze-gtk"
rm -rf "$dest"
mkdir -p "$dest"
for part in _colors.scss _functions.scss assets gtk2 gtk3 gtk4 render_assets.py; do
    cp -r "$work/breeze-gtk/src/$part" "$dest/"
done
printf '%s %s\n' "$tag" "$(git -C "$work/breeze-gtk" rev-parse HEAD)" > "$root/gtk/breeze-gtk-version.txt"
git -C "$root" status --short -- gtk/breeze-gtk gtk/breeze-gtk-version.txt
