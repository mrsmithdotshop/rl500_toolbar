RL500 Toolbar

A small always-on-top macOS toolbar (Qt 6) for controlling a ClearView RL500 PTZ camera over UDP using VISCA.

- 8 preset buttons: recall presets 0–7 (`81 01 04 3F 02 pp FF`)
- 4 arrows: pan left/right and tilt up/down while held, stop on release
  (`81 01 06 01 VV WW XX YY FF`, stop = `XX YY = 03 03`)
- Drag the bar by its grip or any empty area. Right-click for Settings / Quit, or click ⚙.
- Settings: camera IP, UDP port (1259 raw / 52381 Sony header), pan/tilt speed, preset button labels.
  Saved with QSettings and remembered between launches, along with the window position.

Build (universal arm64 + x86_64):

    ./build_mac_app.sh

Output: `dist/RL500Toolbar.app` (and `dist/RL500Toolbar.dmg` if `create-dmg` is installed).
Requires Xcode command line tools and Qt 6.12.1 at `~/Qt/6.12.1/macos`. Edit `QT_DIR` in the script for other versions.

The first time the app sends a command, macOS 15+ asks whether it may access the local network. Click Allow,
or the camera will never receive packets. To change your answer later: System Settings → Privacy & Security → Local Network.

This is what the tool bar looks like in use:

<img width="1055" height="51" alt="toolbar" src="https://github.com/user-attachments/assets/4d489301-92ea-49d8-a5f6-e07623a93460" />

This is the settings page:

<img width="535" height="734" alt="settings" src="https://github.com/user-attachments/assets/4a734e46-9b61-4e78-90ed-38b317a2203f" />
