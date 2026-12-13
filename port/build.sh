#!/bin/sh
# Configures and builds the port on Linux, then puts what a player's folder holds into port/bin-linux: Frogger,
# libdxcompiler.so and the compiler folder. Intermediate files stay in build/linux beside port (or $FROGGER_BUILD_DIR).
# Needs clang, lld, cmake 3.25 or newer, ninja, git and the development packages SDL builds against (X11, Wayland,
# ALSA/PulseAudio/PipeWire); port/README.md lists them. Run it again after changing the sources.
set -e
port="$(cd "$(dirname "$0")" && pwd)"
if [ ! -f "$port/assets/default.xbe" ]; then
    echo "port/assets/default.xbe is missing: extract it from your disc image first:"
    echo "  python3 tools/xiso.py extract <your disc image.iso> port/assets default.xbe"
    exit 1
fi
build="${FROGGER_BUILD_DIR:-$port/../build/linux}"
cd "$port"
[ -f "$build/build.ninja" ] || cmake --preset linux-release -B "$build"
cmake --build "$build" "$@"
out="$port/bin-linux"
mkdir -p "$out/compiler"
cp "$build/Frogger" "$build/libdxcompiler.so" "$out/"
# the compiler folder as built; a work folder from earlier starts (the game's translated code) is kept
for item in "$build"/compiler/*; do
    [ "$(basename "$item")" = work ] && continue
    rm -rf "$out/compiler/$(basename "$item")"
    cp -r "$item" "$out/compiler/"
done
echo "BUILD OK: $out/Frogger"
