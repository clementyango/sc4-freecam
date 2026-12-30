# Changelog

## 0.1.0-dev.5

- Changed the default toggle to Ctrl+Shift+F so F8 remains available for exit to region.
- Added Ctrl+Shift+letter bindings and retained explicit F1 through F12 bindings.
  Replace the old ToggleKey line if you are keeping a customised INI.
- Added shortcut tests, configuration examples, a technical reference and troubleshooting steps.
- Frame rate drops during rotation remain a known issue.

## 0.1.0-dev.4

- Added mouse rotation and tilt, double-click reset and a keyboard toggle.
- Fixed extreme magnification and black frames caused by rotation changing the projection scale.
- Added terrain-centred rotation and a tolerance for small vertical movements.
- Added an optional INI for bindings, sensitivity, limits, inversion, smoothing and logging.
- Preserved memo33's CameraYaw and CameraPitch commands.
- Added explicit renderer redraws and restoration of the original angle tables on city exit.
- Added Windows build automation and camera, configuration and input tests.
