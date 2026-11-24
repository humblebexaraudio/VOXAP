#!/usr/bin/env bash
# Builds dist/VoxAP-<version>-macOS.pkg from a Release build.
#
#   cmake -B build -G Xcode && cmake --build build --config Release
#   ./installer/macos/make_installer.sh
#
# Optional signing and notarization (paid Apple Developer account):
#   APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE=voxap-notary   # from: xcrun notarytool store-credentials voxap-notary
set -euo pipefail
cd "$(dirname "$0")/../.."

VERSION="${VERSION:-1.0.0}"
ART="${ART:-build/VoxAP_artefacts/Release}"
GUIDE="docs/VoxAP User Guide.pdf"
WORK="build/installer"
OUT="dist"
PKG="$OUT/VoxAP-$VERSION-macOS.pkg"
APP_CERT="${APP_CERT:-}"
INST_CERT="${INST_CERT:-}"
NOTARY_PROFILE="${NOTARY_PROFILE:-}"

for f in "$ART/AU/VoxAP.component" "$ART/VST3/VoxAP.vst3" "$GUIDE"; do
    [ -e "$f" ] || { echo "Missing $f — do a Release build first (and run docs/make_user_guide.py)."; exit 1; }
done

rm -rf "$WORK"
mkdir -p "$WORK/au" "$WORK/vst3" "$WORK/guide" "$WORK/pkgs" "$WORK/resources" "$OUT"
cp -R "$ART/AU/VoxAP.component" "$WORK/au/"
cp -R "$ART/VST3/VoxAP.vst3"     "$WORK/vst3/"
cp "$GUIDE"                      "$WORK/guide/"

if [ -n "$APP_CERT" ]; then
    echo "Signing plug-ins with: $APP_CERT"
    codesign --force --deep --options runtime --timestamp -s "$APP_CERT" "$WORK/au/VoxAP.component"
    codesign --force --deep --options runtime --timestamp -s "$APP_CERT" "$WORK/vst3/VoxAP.vst3"
fi

# One package per part, so "Customize" can pick them. Bundles are marked
# non-relocatable so they always land in the standard plug-in folders.
make_pkg () {   # root  install-location  identifier  output
    local plist="$WORK/$(basename "$4" .pkg).plist"
    pkgbuild --analyze --root "$1" "$plist" >/dev/null
    local i=0
    while /usr/libexec/PlistBuddy -c "Print :$i" "$plist" >/dev/null 2>&1; do
        # Newer macOS versions leave this key out, so add it when it's missing.
        /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$plist" 2>/dev/null \
            || /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$plist"
        i=$((i + 1))
    done
    pkgbuild --root "$1" --component-plist "$plist" --install-location "$2" \
             --identifier "$3" --version "$VERSION" "$4"
}
make_pkg "$WORK/au"    "/Library/Audio/Plug-Ins/Components" "com.humblebexar.voxap.au"    "$WORK/pkgs/au.pkg"
make_pkg "$WORK/vst3"  "/Library/Audio/Plug-Ins/VST3"       "com.humblebexar.voxap.vst3"  "$WORK/pkgs/vst3.pkg"
pkgbuild --root "$WORK/guide" --install-location "/Applications/Humble Bexar Audio" \
         --identifier "com.humblebexar.voxap.guide" --version "$VERSION" "$WORK/pkgs/guide.pkg"

cp installer/macos/resources/* "$WORK/resources/"
sed "s/@VERSION@/$VERSION/g" installer/macos/distribution.xml > "$WORK/distribution.xml"

# No arrays here: macOS's built-in bash 3.2 treats an empty array as an
# "unbound variable" under set -u, so signed and unsigned are spelled out.
if [ -n "$INST_CERT" ]; then
    productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK/pkgs" --sign "$INST_CERT" "$PKG"
else
    productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK/pkgs" "$PKG"
fi

if [ -n "$NOTARY_PROFILE" ] && [ -n "$INST_CERT" ]; then
    echo "Notarizing…"
    xcrun notarytool submit "$PKG" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$PKG"
fi

echo "Built $PKG"
