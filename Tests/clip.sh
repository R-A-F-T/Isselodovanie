#!/bin/sh
# Runs without UE. When ffmpeg is available, also encode and decode a motion test.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/ural-clip.XXXXXX")
trap 'rm -rf "$work"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/clip.cpp -o "$work/check"
if command -v ffmpeg >/dev/null && command -v ffprobe >/dev/null; then
    ffmpeg -v error -f lavfi -i testsrc2=size=640x360:rate=10 -frames:v 30 -threads 1 -q:v 3 "$work/frame-%03d.jpg"
    "$work/check" "$work/test.mov" "$work"/frame-*.jpg
    frames=$(ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,width,height,nb_frames -of csv=p=0 "$work/test.mov")
    [ "$frames" = mjpeg,640,360,30 ]
    duration=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$work/test.mov")
    [ "$duration" = 3.000000 ]
    ffmpeg -v error -xerror -i "$work/test.mov" -f null -
    echo "PASS QuickTime JPEG 640x360, 30 frames decoded, 3 seconds"
else
    "$work/check"
fi
