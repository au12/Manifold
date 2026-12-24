#!/bin/bash
# Builds dist/FiringOrder.pkg, a standard macOS installer, from "build/Firing Order.app".
# Signed when scripts/apple-sign.sh setup found a Developer ID Installer certificate.
set -euo pipefail
cd "$(dirname "$0")/.."
APP="build/Firing Order.app"
[ -d "$APP" ] || { echo "Run ./build.sh first" >&2; exit 1; }
VERSION="${VERSION:-$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$APP/Contents/Info.plist")}"
WORK="build/pkg"
rm -rf "$WORK"
mkdir -p "$WORK/root/Applications" "$WORK/packages" dist
ditto "$APP" "$WORK/root/Applications/Firing Order.app"
chmod 755 pkg/scripts/*/*

# Never let Installer "relocate" the app onto another copy with the same bundle ID.
pkgbuild --analyze --root "$WORK/root" "$WORK/app.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$WORK/app.plist"
pkgbuild --quiet --root "$WORK/root" --component-plist "$WORK/app.plist" --identifier com.au12.firingorder.app --version "$VERSION" \
  --install-location / --ownership recommended --scripts pkg/scripts/app "$WORK/packages/App.pkg"
pkgbuild --quiet --nopayload --identifier com.au12.firingorder.launch --version "$VERSION" --scripts pkg/scripts/launch "$WORK/packages/Launch.pkg"
sed "s/__VERSION__/$VERSION/g" pkg/Distribution.xml > "$WORK/Distribution.xml"
SIGN=()
if [ -n "${SIGN_IDENTITY:-}" ]; then
  SIGN=(--sign "$SIGN_IDENTITY")
  if [ -n "${APPLE_SIGN_KEYCHAIN:-}" ]; then SIGN+=(--keychain "$APPLE_SIGN_KEYCHAIN"); fi
fi
productbuild --quiet --distribution "$WORK/Distribution.xml" --resources pkg/resources --package-path "$WORK/packages" \
  --version "$VERSION" ${SIGN[@]+"${SIGN[@]}"} dist/FiringOrder.pkg
echo "dist/FiringOrder.pkg $VERSION"
