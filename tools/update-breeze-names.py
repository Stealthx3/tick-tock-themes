#!/usr/bin/env python3
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
"""Writes icons/breeze-names.txt: the Breeze icons Ember must not hide.

KDE looks a name up in one icon theme at a time, and in each theme it drops
the name's last parts until something matches. So Ember's `folder` would
answer for Breeze's `folder-red`, and its `edit-find` for `edit-find-replace`,
before Breeze is asked at all. Ember's icon theme therefore links to Breeze's
own file for each of those names (cmake/EmberGlyphs.cmake).

Left out: names Ember has itself, and `-symbolic` names, where dropping the
last part is right (edit-copy-symbolic is Ember's Copy).

Usage: tools/update-breeze-names.py [<breeze icon folder>...]
Several folders (two Breeze versions) give the names of all of them. Run it
again after a change to icons/freedesktop.txt or ember-apps/aliases.txt, and
for a new Breeze.
"""
import os
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
HEAD = """\
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Breeze's icons that Ember's shorter names would hide, as folder in Breeze's
# icon theme (one per drawn size). Written by tools/update-breeze-names.py,
# which says why; never edit it by hand.
"""


def names(file):
    with open(os.path.join(ROOT, "icons", file), encoding="utf-8") as lines:
        return {os.path.basename(line.split("\t")[0]) for line in lines if line.strip() and line[0] != "#"}


def hidden(name, own):
    """Whether one of Ember's names is `name` without its last parts."""
    while "-" in name:
        name = name.rsplit("-", 1)[0]
        if name in own:
            return True
    return False


def main():
    own = names("freedesktop.txt") | names("ember-apps/aliases.txt")
    found = set()
    for breeze in sys.argv[1:] or ["/usr/share/icons/breeze"]:
        if not os.path.isdir(os.path.join(breeze, "actions")):
            sys.exit(f"{breeze} is not Breeze's icon theme")
        for context in sorted(os.listdir(breeze)):
            for size in sorted(os.listdir(os.path.join(breeze, context))) if os.path.isdir(os.path.join(breeze, context)) else []:
                # 24 is 22 with a margin, and @2x and @3x are links: any size draws sharp.
                if not size.isdigit() or size == "24":
                    continue
                for file in os.listdir(os.path.join(breeze, context, size)):
                    name, suffix = os.path.splitext(file)
                    if suffix != ".svg" or name.endswith(("-symbolic", "-symbolic-rtl")) or name in own:
                        continue
                    if hidden(name, own):
                        found.add(f"{context}/{size}/{name}")
    with open(os.path.join(ROOT, "icons", "breeze-names.txt"), "w", encoding="utf-8") as out:
        out.write(HEAD + "".join(row + "\n" for row in sorted(found)))
    print(f"{len(found)} files, {len({row.split('/')[2] for row in found})} names")


if __name__ == "__main__":
    main()
