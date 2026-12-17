#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
name="Stumpwizards Guitar Toy Box"
for ext in app vst3; do
  dest="out-mac/$name.$ext"
  mkdir -p "$dest/Contents/MacOS" "$dest/Contents/Resources"
  cp "Mac/$ext.plist" "$dest/Contents/Info.plist"
  cp Mac/Stumpwizard.icns "$dest/Contents/Resources/"
  flags=(-bundle)
  if [[ $ext == app ]]; then
    flags=(-DSTUMPWIZARD_STANDALONE -DSTUMPWIZARD_MAC_PATCH_BAY -framework AVFoundation -framework AudioToolbox)
  fi
  xcrun clang++ -std=c++17 -O2 -fvisibility=hidden -fno-objc-arc -fblocks \
    -arch x86_64 -arch arm64 -mmacosx-version-min=12.0 -I. -Ithird_party \
    Plugin.cpp Mac/RackMac.mm -framework Cocoa "${flags[@]}" -o "$dest/Contents/MacOS/$name"
  codesign --force --sign - "$dest"
  codesign --verify --strict "$dest"
done
