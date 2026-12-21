#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app="build/UTM Camera.app/Contents"
icons="build/UTMCamera.iconset"
mkdir -p "$app/MacOS" "$app/Resources" "$icons"
cp macOS/Info.plist "$app/"
for n in 16 32 128 256 512; do
  sips -z "$n" "$n" "${ICON_PATH:-assets/icon.png}" --out "$icons/icon_${n}x${n}.png" >/dev/null
  sips -z "$((2*n))" "$((2*n))" "${ICON_PATH:-assets/icon.png}" --out "$icons/icon_${n}x${n}@2x.png" >/dev/null
done
iconutil -c icns "$icons" -o "$app/Resources/UTMCamera.icns"
swiftc -swift-version 5 -parse-as-library -O macOS/Camera.swift -o "$app/MacOS/UTMCamera"
codesign --force -s - "build/UTM Camera.app"
codesign --verify --strict "build/UTM Camera.app"
