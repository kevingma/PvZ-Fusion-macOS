#!/bin/bash
# Builds "build/PvZ Fusion 4.2.app": downloads the game, converts it for the Mac and adds what is in src.
# Players don't need this: the installer in the releases does the same without any tools. release.sh makes that installer.
set -euo pipefail
cd "$(dirname "$0")"
ENGINE_SHA=7a471f59d1da3517816dba2c37868294208fc2b4990eea974f66b0fa4e312199
DOWNLOADS=build/downloads
OUT="build/PvZ Fusion 4.2.app"

stop() { echo "$*" >&2; exit 1; }
sha() { shasum -a 256 "$1" | cut -d' ' -f1; }

[ "$(uname -m)" = arm64 ] || stop "This needs a Mac with Apple silicon."
xcrun -f llvm-objdump >/dev/null 2>&1 || stop "Install Apple's command line tools first: xcode-select --install"
SDL_INCLUDE="${SDL_INCLUDE:-$(brew --prefix 2>/dev/null || true)/include}"
[ -f "$SDL_INCLUDE/SDL2/SDL.h" ] || stop "Install SDL2's headers first: brew install sdl2"

mkdir -p "$DOWNLOADS" build/work
python3 tools/fetch.py "$DOWNLOADS"

if [ ! -f build/work/libunity.so ] || [ "$(sha build/work/libunity.so)" != "$ENGINE_SHA" ]; then
    echo "Converting the engine"
    python3 tools/convert_engine.py "$DOWNLOADS/game/libunity.so" build/work/libunity.so build/work
    [ "$(sha build/work/libunity.so)" = "$ENGINE_SHA" ] || echo "Note: the converted engine differs from the one this was tested with."
fi
DATA=game/assets/bin/Data
echo "Writing the new keys into the game's own labels"
python3 tools/relabel.py "$DOWNLOADS/$DATA/data.unity3d" build/work/data.unity3d "$DOWNLOADS/$DATA/Managed/Metadata/global-metadata.dat" build/work/global-metadata.dat >/dev/null

echo "Putting the app together"
C="$OUT/Contents"
R="$C/Resources"
mkdir -p "$C/Frameworks" "$C/MacOS" "$R"
rsync -a --delete "$DOWNLOADS/game" "$DOWNLOADS/music" port/Licenses "$R/"
cp build/work/libunity.so "$R/game/"
cp build/work/data.unity3d "$R/$DATA/"
cp build/work/global-metadata.dat "$R/$DATA/Managed/Metadata/"
cp port/FanMusicCredits.txt "$R/music/"
cp LICENSE "$R/Licenses/LICENSE.txt"
cp port/Credits.txt src/AppIcon.icns "$R/"
cp src/Info.plist "$C/"
cp port/pvzf-macos "$C/MacOS/"
cp port/*.dylib "$C/Frameworks/"
cc -O1 -Wall -dynamiclib -arch arm64 -mmacosx-version-min=12.0 -I"$SDL_INCLUDE" -install_name @executable_path/../Frameworks/libpvzkeys.dylib \
    -o "$C/Frameworks/libpvzkeys.dylib" src/keys.c "$C/Frameworks/libSDL2-2.0.0.dylib"
python3 tools/patch_launcher.py "$C/MacOS/pvzf-macos" @executable_path/../Frameworks/libpvzkeys.dylib
codesign --force --sign - "$C/Frameworks/libpvzkeys.dylib" 2>/dev/null
codesign --force --sign - --entitlements tools/entitlements.plist "$OUT" 2>/dev/null
codesign --verify --deep --strict "$OUT"
echo "Done: $OUT"
