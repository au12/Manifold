#!/bin/bash
# Builds "build/Firing Order.app" for Apple Silicon and Intel. Needs Xcode or the Command Line Tools,
# and the web app in dist/ (node tools/build-web.mjs, from the top of the repo).
set -euo pipefail
cd "$(dirname "$0")"
VERSION="${VERSION:-$(cat ../../VERSION)}"
BUILD="${BUILD:-1}"
ARCHS="${ARCHS:-arm64 x86_64}"
APP="build/Firing Order.app"
[ -f ../../dist/engine.wasm ] || { echo "Build the web app first: node tools/build-web.mjs" >&2; exit 1; }

FLAGS=()
for a in $ARCHS; do FLAGS+=(--arch "$a"); done
swift build -c release "${FLAGS[@]}"
BIN="$(swift build -c release "${FLAGS[@]}" --show-bin-path)"

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp "$BIN/FiringOrder" "$APP/Contents/MacOS/FiringOrder"
cp Resources/Info.plist "$APP/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :CFBundleShortVersionString $VERSION" "$APP/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :CFBundleVersion $BUILD" "$APP/Contents/Info.plist"
ditto ../../dist "$APP/Contents/Resources/web"
rm -f "$APP/Contents/Resources/web/sw.js"

ICONSET="$(mktemp -d)/AppIcon.iconset"
mkdir -p "$ICONSET"
for s in 16 32 128 256 512; do
  sips -z $s $s Resources/AppIcon.png --out "$ICONSET/icon_${s}x${s}.png" >/dev/null
  sips -z $((s * 2)) $((s * 2)) Resources/AppIcon.png --out "$ICONSET/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/AppIcon.icns"
codesign --force --sign - --identifier com.au12.firingorder "$APP"
echo "Built $APP $VERSION"
