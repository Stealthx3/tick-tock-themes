#!/bin/sh
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Inside the lab guest: build the latency image (once), then build and run the
# check against a headless PipeWire with a null sink. From the host:
#   scripts/lab.sh run 'tools/sound-latency/run-in-lab.sh [trials]'
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
trials="${1:-40}"
image=localhost/ticktock-themes-audio:arch
podman image exists "$image" || podman build -t "$image" -f "$here/Containerfile" "$here"
src="${TICKTOCK_SRC:-$HOME/src}"
exec podman run --rm --userns=keep-id -v "$src:/src:Z" -w /src/tick-tock-themes "$image" \
    sh /src/tick-tock-themes/tools/sound-latency/measure.sh "$trials"
