#!/bin/bash
# Builds a universal (arm64 + x86_64) RL500Toolbar.app with Qt bundled inside.
set -e
cd "$(dirname "$0")"

QT_DIR="$HOME/Qt/6.12.1/macos"
CMAKE="$(command -v cmake || echo "$HOME/Qt/Tools/CMake/CMake.app/Contents/bin/cmake")"
APP="build/RL500Toolbar.app"

"$CMAKE" -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$QT_DIR/lib/cmake" \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
"$CMAKE" --build build --config Release -j

"$QT_DIR/bin/macdeployqt" "$APP" -verbose=1
codesign --deep --force --sign - "$APP"

rm -rf dist && mkdir -p dist && cp -R "$APP" dist/
echo "Built: $(pwd)/dist/RL500Toolbar.app"

# Optional installer image (requires: brew install create-dmg)
if command -v create-dmg >/dev/null; then
  create-dmg --volname "RL500Toolbar Installer" --volicon "resources/camera.icns" \
    --window-size 600 400 --icon-size 128 \
    --icon "RL500Toolbar.app" 150 200 --app-drop-link 450 200 \
    "dist/RL500Toolbar.dmg" "dist/RL500Toolbar.app"

  # Give the .dmg file itself the camera icon in Finder (stored as file metadata).
  osascript -l JavaScript \
    -e 'ObjC.import("AppKit")' \
    -e 'function run(a){ var img=$.NSImage.alloc.initWithContentsOfFile(a[0]); return $.NSWorkspace.sharedWorkspace.setIconForFileOptions(img, a[1], 0); }' \
    "$(pwd)/resources/camera.icns" "$(pwd)/dist/RL500Toolbar.dmg"
fi
