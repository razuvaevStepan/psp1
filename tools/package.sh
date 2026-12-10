#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test -s EBOOT.PBP
mkdir -p release/PSP/GAME/PulseShift/assets/music
cp EBOOT.PBP release/PSP/GAME/PulseShift/
cp assets/music/*.pcm release/PSP/GAME/PulseShift/assets/music/
