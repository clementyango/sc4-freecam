# Configuration

SC4FreeCam.ini goes next to the DLL. Restart the game to read changes.
Settings can be omitted. Unknown or invalid values use the built-in defaults.

| Section | Key | Default | Effect |
| --- | --- | --- | --- |
| General | Enabled | true | Start each city with mouse controls active. |
| General | EnableConsoleCommands | true | Register CameraYaw and CameraPitch. |
| General | EnableLogging | false | Write detailed input and camera diagnostics to SC4FreeCam.log. |
| Controls | RotateButton | Middle | Middle, Right or Left. Reassigning takes over that game action on the map. |
| Controls | DoubleClickReset | true | Double-click the rotation button to restore the game's default angles. |
| Controls | ToggleKey | F8 | F1 through F12. The chosen key replaces the normal city shortcut. |
| Camera | CenterOrbit | true | Hold the terrain under the centre of the viewport steady during a drag. |
| Camera | AxisAssist | true | Ignore small amounts of vertical movement on mostly horizontal drags. |
| Camera | RotationSensitivity | 0.25 | Horizontal degrees per pixel, 0.01 to 5. |
| Camera | TiltSensitivity | 0.15 | Vertical degrees per pixel, 0.01 to 5. |
| Camera | InvertHorizontal | false | Reverse horizontal movement. |
| Camera | InvertVertical | false | Reverse vertical movement. |
| Camera | MinimumPitch | 15 | Lowest mouse tilt, 1 to 89 degrees. |
| Camera | MaximumPitch | 85 | Highest mouse tilt, 1 to 89 degrees. |
| Camera | SmoothingMs | 0 | Response time in milliseconds, 0 to 500. Try 60 for a gentle glide. |

A minimum greater than or equal to the maximum resets both limits. Horizontal-only
movement preserves separate pitches at each zoom. Vertical movement starts at
the current zoom's pitch and applies the new tilt across zoom levels.

Smoothing uses elapsed time. Larger values take longer to reach the target and
can continue moving the camera briefly after you release the mouse. The default
is direct movement. Reset, focus loss and disabling the camera cancel pending motion.
