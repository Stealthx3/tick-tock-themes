#!/bin/sh
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Inside the latency image: start a private PipeWire with a null sink, then
# time each backend. Prints RESULT lines.
set -eu
trials="${1:-40}"
build=build-lab/sound-latency
cmake -S tools/sound-latency -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$build" >/dev/null
export XDG_RUNTIME_DIR="$(mktemp -d)"
cat > "$XDG_RUNTIME_DIR/null-sink.conf" <<CONF
context.objects = [
  { factory = adapter
    args = { factory.name = support.null-audio-sink node.name = tt-null media.class = Audio/Sink
             audio.position = [ MONO ] audio.rate = 48000 monitor.channel-volumes = true
             node.driver = true priority.session = 2000 } }
]
CONF
mkdir -p "$XDG_RUNTIME_DIR/conf/pipewire/pipewire.conf.d"
cp "$XDG_RUNTIME_DIR/null-sink.conf" "$XDG_RUNTIME_DIR/conf/pipewire/pipewire.conf.d/"
export XDG_CONFIG_HOME="$XDG_RUNTIME_DIR/conf"
dbus-run-session -- sh -c '
  pipewire >"$XDG_RUNTIME_DIR/pw.log" 2>&1 &
  sleep 1
  wireplumber >"$XDG_RUNTIME_DIR/wp.log" 2>&1 &
  pipewire-pulse >"$XDG_RUNTIME_DIR/pp.log" 2>&1 &
  sleep 2
  echo "== PipeWire $(pipewire --version | tail -1)"
  pw-metadata -n settings 2>/dev/null | grep -E "clock\.(rate|quantum|min-quantum)" || true
  b='"$build"'/ticktock-sound-latency
  for fq in 1024 256 64; do
    pw-metadata -n settings 0 clock.force-quantum $fq >/dev/null
    sleep 0.5
    echo "== graph quantum forced to $fq frames at 48 kHz"
    "$b" pipewire '"$trials"' $fq | grep -E "RESULT|not heard"
    QT_AUDIO_BACKEND=pipewire "$b" qt '"$trials"' 2>&1 | grep -E "RESULT|not heard|status" | sed "s/^/[QT_AUDIO_BACKEND=pipewire] /"
    QT_AUDIO_BACKEND=pulseaudio "$b" qt '"$trials"' 2>&1 | grep -E "RESULT|not heard|status" | sed "s/^/[QT_AUDIO_BACKEND=pulseaudio] /"
  done
  pw-metadata -n settings 0 clock.force-quantum 0 >/dev/null
  pw-dump 2>/dev/null | grep -o "\"node.name\": \"[^\"]*\"" | sort -u | head -20
'
