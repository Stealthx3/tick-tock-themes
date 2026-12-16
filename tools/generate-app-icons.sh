#!/bin/sh
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Runs tools/generate-app-icons.js in a Debian container with Inkscape, Node
# and the Inter font, so the result does not depend on the machine.
#   tools/generate-app-icons.sh [<the artbook's app-glyphs.js>]
set -eu
file=""
if [ $# -gt 0 ]; then
    file="/artbook/$(basename "$1")"
    set -- -v "$(dirname "$(readlink -f "$1")"):/artbook:ro"
fi
cd "$(dirname "$0")/.."
image=localhost/ticktock-glyphs:trixie
if ! podman image exists "$image"; then
    podman build -t "$image" - <<'EOF'
FROM docker.io/library/debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends inkscape nodejs fonts-inter && rm -rf /var/lib/apt/lists/*
EOF
fi
exec podman run --rm --network none "$@" -v "$PWD:/src" -w /src -e HOME=/tmp "$image" node tools/generate-app-icons.js $file
