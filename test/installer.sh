#!/bin/bash
# Runs the installer from release.sh's last build in throwaway folders, with real downloads, and never touches Applications:
# without a window, then its real window off screen in light mode, and in dark mode without internet. Pictures go in build/test/installer.
set -euo pipefail
cd "$(dirname "$0")/.."
T="$PWD/build/test/installer/$(date +%H%M%S)"
APP="build/PvZ Fusion 4.2.app"
for n in plain light dark; do mkdir -p "$T/$n/home/Library/Caches" "$T/$n/home/Library/Application Support" "$T/$n/apps"; done
cp -cR "build/Install PvZ Fusion.app" "$T/installer.app"
xattr -rw com.apple.quarantine "0083;00000000;Safari;" "$T/installer.app/Contents/Resources" # as after a browser download
swiftc -O -parse-as-library -target arm64-apple-macos12.0 -D WINDOW_TEST -o "$T/installer.app/Contents/MacOS/window" installer/*.swift test/installer_window.swift 2>/dev/null
try() { n=$1; shift; env HOME="$T/$n/home" CFFIXED_USER_HOME="$T/$n/home" WINDOW_TEST_FOLDER="$T/$n/apps" WINDOW_TEST_LOOK="$n" "$@" > "$T/$n/log.txt" 2>&1 || true; }
M="$T/installer.app/Contents/MacOS"
try plain "$M/installer" --install-to "$T/plain/apps" &
try light "$M/window" &
try dark sandbox-exec -p '(version 1)(allow default)(deny network-outbound (remote ip))' "$M/window" &
wait
for n in plain light; do
    diff -r "$T/$n/apps/PvZ Fusion 4.2.app" "$APP" >/dev/null && echo "$n: same as the built app" || echo "$n: FAILED: $(tail -1 "$T/$n/log.txt")"
done
[ "$(xattr -lr "$T/plain/apps/PvZ Fusion 4.2.app" | grep -c quarantine)" = 0 ] && echo "download mark: cleared" || echo "download mark: FAILED"
codesign --verify --deep --strict "$T/plain/apps/PvZ Fusion 4.2.app" && echo "signature: ok"
echo "without internet: $(tail -1 "$T/dark/log.txt")"
echo "$T"
