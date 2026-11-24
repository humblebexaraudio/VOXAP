#!/usr/bin/env bash
# Builds a signed .ipa of the VoxAP app (which contains the AUv3) for iPhone / iPad.
#
#   TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh                    # development, for your own devices
#   TEAM_ID=ABCDE12345 METHOD=app-store ./installer/ios/build_ios.sh   # for TestFlight / the App Store
#
# Needs Xcode with your Apple account signed in (Xcode › Settings › Accounts).
set -euo pipefail
cd "$(dirname "$0")/../.."

: "${TEAM_ID:?Set TEAM_ID to your Apple Developer team ID (Xcode › Settings › Accounts)}"
METHOD="${METHOD:-development}"
BUILD="build-ios"
OUT="dist/ios"

cmake -B "$BUILD" -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_XCODE_GENERATE_SCHEME=ON \
      -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM="$TEAM_ID" \
      -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE=Automatic

xcodebuild -project "$BUILD/VoxAP.xcodeproj" -scheme VoxAP_Standalone -configuration Release \
           -destination "generic/platform=iOS" -archivePath "$OUT/VoxAP.xcarchive" \
           -allowProvisioningUpdates archive

mkdir -p "$OUT"
sed -e "s/@METHOD@/$METHOD/" -e "s/@TEAM_ID@/$TEAM_ID/" installer/ios/ExportOptions.plist > "$OUT/ExportOptions.plist"
xcodebuild -exportArchive -archivePath "$OUT/VoxAP.xcarchive" -exportOptionsPlist "$OUT/ExportOptions.plist" \
           -exportPath "$OUT" -allowProvisioningUpdates

echo "Built $(ls "$OUT"/*.ipa)"
