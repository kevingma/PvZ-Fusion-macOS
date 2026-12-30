#!/bin/bash
# Builds the game app, then "build/PvZ-Fusion-Installer.zip" for players. The installer holds none of the game's own files:
# it has the launcher, the add-on and the patches, and downloads the rest.
set -euo pipefail
cd "$(dirname "$0")"
./build.sh
APP="build/PvZ Fusion 4.2.app"
OUT="build/Install PvZ Fusion.app"
R="$OUT/Contents/Resources"
mkdir -p "$OUT/Contents/MacOS" "$R"
rsync -a --delete --exclude /Contents/Resources/game --exclude '/Contents/Resources/music/*.mp3' "$APP/" "$R/app/"
python3 tools/make_patches.py build/downloads "$APP/Contents/Resources" "$R"
cp installer/Info.plist "$OUT/Contents/"
cp src/AppIcon.icns "$R/"
swiftc -O -parse-as-library -target arm64-apple-macos12.0 -o "$OUT/Contents/MacOS/installer" installer/*.swift
codesign --force --sign - "$OUT" 2>/dev/null
codesign --verify --strict "$OUT"
ditto -c -k --keepParent "$OUT" build/PvZ-Fusion-Installer.zip
echo "Done: build/PvZ-Fusion-Installer.zip ($(du -h build/PvZ-Fusion-Installer.zip | cut -f1 | tr -d ' '))"
