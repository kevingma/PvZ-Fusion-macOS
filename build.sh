#!/bin/bash
# Builds "build/PvZ Fusion 4.2.app" from the Mac port's 4.0.5 app, the English 4.2 Android builds and the add-on in src.
# Use: ./build.sh [path to the port's "PvZ Fusion.app"]
set -euo pipefail
cd "$(dirname "$0")"

PORT="${1:-/Applications/PvZ Fusion.app}"
PORT_VERSION=4.0.5-release-4
APK_URL=https://github.com/silvershadowkat/pvzf-android-translation/releases/download/v4.2-release-16/PvZ-Fusion-4.2-English-prerelease16-ENAI.apk
APK_SHA=fb00e2ae1a31959cf1a2eefeb4334be60543a57cf326f02c814e936bfddae4ee
ENGLISH_URL=https://github.com/Tproplay/Pvz-Fusion-Translation-Lite/releases/download/v4.2/PvZ-Fusion-4.2-English-Android.apk
ENGINE_SHA=7a471f59d1da3517816dba2c37868294208fc2b4990eea974f66b0fa4e312199
ID=local.pvzf-macos.42
OUT="build/PvZ Fusion 4.2.app"

stop() { echo "$*" >&2; exit 1; }
sha() { shasum -a 256 "$1" | cut -d' ' -f1; }

[ "$(uname -m)" = arm64 ] || stop "This needs a Mac with Apple silicon."
xcrun -f llvm-objdump >/dev/null 2>&1 || stop "Install Apple's command line tools first: xcode-select --install"
SDL_INCLUDE="${SDL_INCLUDE:-$(brew --prefix 2>/dev/null || true)/include}"
[ -f "$SDL_INCLUDE/SDL2/SDL.h" ] || stop "Install SDL2's headers first: brew install sdl2"
[ -d "$PORT" ] || stop "Install $PORT_VERSION of the Mac port first, or give its path: https://github.com/ganiyevuz/PvZ-Fusion-macOS/releases"
found=$(plutil -extract CFBundleShortVersionString raw "$PORT/Contents/Info.plist")
[ "$found" = "$PORT_VERSION" ] || stop "This was made for $PORT_VERSION of the Mac port; $PORT is $found."

mkdir -p build/downloads build/game build/work
APK=build/downloads/PvZ-Fusion-4.2-English-prerelease16-ENAI.apk
if [ ! -f "$APK" ] || [ "$(sha "$APK")" != "$APK_SHA" ]; then
    echo "Downloading the 4.2 Android build (1 GB)"
    curl -fL --retry 3 --progress-bar -o "$APK" "$APK_URL"
    [ "$(sha "$APK")" = "$APK_SHA" ] || stop "The Android build isn't the file this was made for."
fi
echo "Downloading the English text (570 MB)"
python3 tools/fetch.py "$ENGLISH_URL" build/downloads

echo "Unpacking the game"
unzip -q -o "$APK" 'lib/arm64-v8a/*' 'assets/*' -d build/game
if [ ! -f build/work/libunity.so ] || [ "$(sha build/work/libunity.so)" != "$ENGINE_SHA" ]; then
    echo "Converting the engine"
    python3 tools/convert_engine.py build/game/lib/arm64-v8a/libunity.so build/work/libunity.so build/work
    [ "$(sha build/work/libunity.so)" = "$ENGINE_SHA" ] || echo "Note: the converted engine differs from the one this was tested with."
fi
echo "Writing the new keys into the game's own labels"
python3 tools/relabel.py build/downloads/data.unity3d build/work/data.unity3d build/downloads/global-metadata.dat build/work/global-metadata.dat >/dev/null

echo "Putting the app together"
C="$OUT/Contents"
GAME="$C/Resources/game"
mkdir -p "$C/Frameworks" "$C/MacOS" "$GAME"
cp "$PORT/Contents/Info.plist" "$C/"
cp "$PORT/Contents/MacOS/pvzf-macos" "$C/MacOS/"
cp "$PORT/Contents/Frameworks/"*.dylib "$C/Frameworks/"
cp -R "$PORT/Contents/Resources/AppIcon.icns" "$PORT/Contents/Resources/Credits.txt" "$PORT/Contents/Resources/Licenses" "$PORT/Contents/Resources/music" "$C/Resources/"
for f in lib_burst_generated libil2cpp libmain libonnxruntime libonnxruntime4j_jni; do cp "build/game/lib/arm64-v8a/$f.so" "$GAME/"; done
cp build/work/libunity.so "$GAME/"
cp -R build/game/assets "$GAME/"
cp build/work/data.unity3d build/downloads/resources.resource "$GAME/assets/bin/Data/"
cp build/work/global-metadata.dat "$GAME/assets/bin/Data/Managed/Metadata/"
plutil -replace CFBundleIdentifier -string "$ID" "$C/Info.plist"
plutil -replace CFBundleName -string "PvZ Fusion 4.2" "$C/Info.plist"
plutil -replace CFBundleShortVersionString -string 4.2 "$C/Info.plist"
plutil -replace CFBundleVersion -string 4.2 "$C/Info.plist"

cc -O1 -Wall -dynamiclib -arch arm64 -mmacosx-version-min=12.0 -I"$SDL_INCLUDE" -install_name @executable_path/../Frameworks/libpvzkeys.dylib \
    -o "$C/Frameworks/libpvzkeys.dylib" src/keys.c "$C/Frameworks/libSDL2-2.0.0.dylib"
python3 tools/patch_launcher.py "$C/MacOS/pvzf-macos" @executable_path/../Frameworks/libpvzkeys.dylib
codesign --force --sign - "$C/Frameworks/libpvzkeys.dylib" 2>/dev/null
codesign --force --sign - --entitlements tools/entitlements.plist "$OUT" 2>/dev/null
codesign --verify --deep --strict "$OUT"
defaults write "$ID" CheckForUpdates -bool NO # the port's own update check would offer 4.0.5
echo "Done: $OUT"
