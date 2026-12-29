#!/bin/bash
# Plays the built app out of sight, with its own save folder, by sending it the steps in the files given.
# Use: test/run.sh test/enter.txt test/speed.txt
# A step is one line: "+2" waits two seconds, the rest are the commands in test.c (tap, up, key, keyup, state, cards, shot <file>...).
# Clicks are in points of the 1280x800 window; keys are SDL scancodes. What the game answers is printed at the end.
set -euo pipefail
cd "$(dirname "$0")/.."
SDL_INCLUDE="${SDL_INCLUDE:-$(brew --prefix)/include}"
APP="build/PvZ Fusion 4.2.app"
TEST="$PWD/build/test"
mkdir -p "$TEST/home/Library/Application Support"
[ -d "$TEST/test.app" ] || cp -cR "$APP" "$TEST/test.app"
C="$TEST/test.app/Contents"
cp "$APP/Contents/MacOS/pvzf-macos" "$C/MacOS/"
cc -O1 -dynamiclib -arch arm64 -mmacosx-version-min=12.0 -I"$SDL_INCLUDE" -framework AppKit -lobjc -install_name @executable_path/../Frameworks/libpvzkeys.dylib \
    -o "$C/Frameworks/libpvzkeys.dylib" test/test.c "$C/Frameworks/"{libSDL2-2.0.0,libEGL,libGLESv2}.dylib
plutil -replace CFBundleIdentifier -string local.pvzf-macos.test "$C/Info.plist"
codesign --force --sign - "$C/Frameworks/libpvzkeys.dylib" 2>/dev/null
codesign --force --sign - --entitlements tools/entitlements.plist "$TEST/test.app" 2>/dev/null
env SDL_AUDIODRIVER=dummy HOME="$TEST/home" CFFIXED_USER_HOME="$TEST/home" PVZK_CTL="$TEST/control" "$C/MacOS/pvzf-macos" > "$TEST/log.txt" 2>&1 &
game=$!
trap 'kill $game 2>/dev/null || true' EXIT
sleep "${START:-20}" # until the main menu is up
python3 test/steps.py "$TEST/control" "$@"
sleep 1
grep -aE '^\[(state|card|keep|glove|plants?|probe|crash|extras)' "$TEST/log.txt" || true
