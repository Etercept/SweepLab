#!/bin/bash
# Optional Mac rebuild with Xcode Command Line Tools.
set -euo pipefail
cd "$(dirname "$0")/.."
app="build/SweepLab.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp mac/Info.plist "$app/Contents/"
cp common/sweep.wav mac/SweepLab.icns "$app/Contents/Resources/"
xcrun clang -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 -O2 -fblocks \
  -fno-objc-arc mac/Main.m common/response.c -framework Cocoa \
  -framework AVFoundation -framework CoreAudio -framework AudioToolbox \
  -o "$app/Contents/MacOS/SweepLab"
codesign --force --sign - "$app"
codesign --verify --strict --verbose=2 "$app"
ditto -c -k --keepParent "$app" build/SweepLab-macOS.zip
