# Configure FreeCam

[Player guide](../README.md) | [Troubleshooting](TROUBLESHOOTING.md)

Edit `SC4FreeCam.ini` beside the DLL and restart the game. The file is optional.
Missing or invalid settings use the defaults below. Write booleans as `true` or
`false` (or `1` and `0`). Use a decimal point for fractional values.

## Shortcuts and buttons

Under `[Controls]`, use `ToggleKey=Ctrl+Shift+F` to free F8 for the game's
exit-to-region command. Use `Ctrl+Shift+` followed by one letter A through Z
or a single function key `F1` through `F12`. Use the order shown without spaces.
Letter case does not matter. A bare letter or an incomplete chord falls back
to Ctrl+Shift+F.

The exact shortcut is handled in a city outside modal dialogs. Other mods can
also listen for that shortcut. Choose another letter if both respond.
Switching the controls off resets angles. Switching them on starts from the
current view. Keyboard changes made in the INI apply on the next game launch.

```ini
[Controls]
RotateButton=Middle
DoubleClickReset=true
ToggleKey=Ctrl+Shift+G
```

`Right` replaces normal right-button behaviour on the map. `Left` can block
selection and construction. Keep `Middle` if you build while FreeCam is active.

## Adjust the feel

For a slower rotation with a short glide, change just these lines in the
existing `[Camera]` section. Keep the other values as they are.

```ini
[Camera]
RotationSensitivity=0.15
TiltSensitivity=0.10
SmoothingMs=60
```

For direct control set `SmoothingMs=0`. For unrestricted diagonal movement
set `AxisAssist=false`. If an unusual map edge causes the view to jump,
compare the same drag with `CenterOrbit=false`. This uses the game's own
target and may let elevated terrain drift.

## Complete reference

| Section | Key | Default | Accepted values and effect |
| --- | --- | --- | --- |
| General | Enabled | true | Initial mouse control state each time a city opens |
| General | EnableConsoleCommands | true | Register CameraYaw and CameraPitch |
| General | EnableLogging | false | Add detailed mouse and projection readings to the normal log |
| Controls | RotateButton | Middle | Middle, Right or Left |
| Controls | DoubleClickReset | true | Reset on a double-click of the chosen button |
| Controls | ToggleKey | Ctrl+Shift+F | Ctrl+Shift+letter or one function key F1 through F12 |
| Camera | CenterOrbit | true | Pick the terrain at the centre of the viewport as the pivot |
| Camera | AxisAssist | true | Reduce unintended tilt on mostly horizontal strokes |
| Camera | RotationSensitivity | 0.25 | 0.01 to 5 horizontal degrees per pixel |
| Camera | TiltSensitivity | 0.15 | 0.01 to 5 vertical degrees per pixel |
| Camera | InvertHorizontal | false | Reverse the direction of rotation |
| Camera | InvertVertical | false | Reverse the direction of tilt |
| Camera | MinimumPitch | 15 | 1 to 89 degrees, lower mouse tilt limit |
| Camera | MaximumPitch | 85 | 1 to 89 degrees, upper mouse tilt limit |
| Camera | SmoothingMs | 0 | 0 to 500 milliseconds. Larger values give a slower response. |

If the minimum is greater than or equal to the maximum, both revert to their
defaults. Limits apply when tilting with the mouse. Reset and console commands
can set angles outside them. Smoothing continues briefly after release.
Reset, focus loss and switching FreeCam off cancel unfinished movement.
