#!/bin/sh
# Compile MeghPatra inside Docker. The firmware lands in build/MeghPatra.ino.bin.
#
#   tools/docker/build.sh            build the image (first run only) and compile
#   tools/docker/build.sh --rebuild  rebuild the image first
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
IMAGE=meghpatra-build
FQBN=esp8266:esp8266:nodemcuv2

if [ "$1" = "--rebuild" ] || ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    docker build -t "$IMAGE" "$ROOT/tools/docker"
fi

mkdir -p "$ROOT/build"
docker run --rm -v "$ROOT":/work/MeghPatra "$IMAGE" \
    arduino-cli compile -b "$FQBN" --output-dir /work/MeghPatra/build /work/MeghPatra

echo
echo "Firmware: $ROOT/build/MeghPatra.ino.bin"
