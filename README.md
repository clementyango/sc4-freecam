# SC4 FreeCam

Hold the middle mouse button and drag to rotate and tilt your view in
**SimCity 4 Deluxe**. Double-click the same button to return to the usual angles.

FreeCam builds on [memo33's 3D Camera DLL](https://github.com/memo33/sc4-3d-camera-dll)
and keeps its console commands. You can explore a city without opening the console.

**Windows preview 0.1.0-dev.5** | [Changes](CHANGELOG.md) | [Settings](docs/CONFIGURATION.md) | [Troubleshooting](docs/TROUBLESHOOTING.md)

## Before you start

- Use the Windows digital release **1.1.641**. Steam 1.1.641.0 is the test platform.
- Try a disposable city first. Frame rate can drop during rotation, and some
  buildings look distorted outside their original viewing angles.
- **Reset the view before saving** if you want a normal region thumbnail.
  FreeCam does not reset it automatically.

## Install or upgrade

1. Close SimCity 4. Check both the game's installation folder and the
   SimCity 4 folder in Documents for a `Plugins` directory. Move older copies
   of FreeCam and `memo.3dcamera.dll` outside both. Keep your old INI if customised.
2. Extract the preview ZIP. If you have a source checkout instead, follow
   the [Windows build instructions](docs/DEVELOPMENT.md).
3. Copy `SC4FreeCam.dll` and `SC4FreeCam.ini` directly into
   `Documents\SimCity 4\Plugins`. Avoid nested folders. For a custom user
   directory, use its top-level `Plugins` folder.
4. Start the game, open a city and drag sideways over the map with the wheel
   pressed. The view should turn while the zoom level stays fixed.

**Upgrading from dev.4?** If you reuse your old INI, set
`ToggleKey=Ctrl+Shift+F` under `[Controls]`. An explicit `ToggleKey=F8`
continues to override the game's exit-to-region shortcut.

To uninstall, close the game and remove the FreeCam DLL and INI. You can also
remove `SC4FreeCam.log`. Restore the original camera plugin only after removing
FreeCam.

## Controls

| In a city | Result |
| --- | --- |
| Middle-drag sideways | Rotate around the ground near the centre of the screen |
| Middle-drag up or down | Tilt towards overhead or towards the horizon |
| Start a middle drag diagonally | Rotate and tilt together |
| Double-click the middle button | Restore the default yaw and zoom pitches |
| **Ctrl+Shift+F** | Switch mouse controls off or on. Switching off resets the angles. |
| Right mouse, arrow keys and wheel scrolling | Use the game's pan and zoom controls outside a drag |

Start horizontally to keep the tilt steady. Release the wheel before scrolling
to zoom. Reset preserves your current zoom level and the game's quarter-turn
orientation. The toggle applies to the current city. Set `Enabled=false` to
start each city with mouse controls off.

See [configuration examples](docs/CONFIGURATION.md) for sensitivity, inversion,
smoothing, alternative shortcuts and how to turn off axis assist.

## Optional console commands

Open the console with **Ctrl+X** in a city. The commands use degrees and
remain available when mouse controls are off unless disabled in the INI.

| Command | Result |
| --- | --- |
| `CameraYaw 45` | Set a 45-degree counter-clockwise offset from the native orientation |
| `CameraYaw` | Restore the 22.5-degree offset |
| `CameraPitch 85` | Use a near-overhead view at every zoom |
| `CameraPitch 30 35 40 45 50` | Set individual pitches for zooms 1 through 5 |
| `CameraPitch` | Restore pitches of 30, 35, 40, 45 and 45 degrees |

One to five pitches are accepted. The last number fills any omitted entries.
Yaw wraps around a circle. Console pitch is clamped to 1 through 89.999 degrees,
independently of mouse limits. A vertical drag replaces custom zoom pitches
with a single tilt. A horizontal-only drag preserves them.

## Help and development

- [Troubleshooting](docs/TROUBLESHOOTING.md) covers loading, control conflicts,
  graphical issues, logs and reporting a reproducible problem.
- [Build and test](docs/DEVELOPMENT.md) explains the Windows toolchain,
  automated tests, isolated test profiles and release checks.
- [How FreeCam works](docs/TECHNICAL.md) explains the camera maths, game
  interfaces and the fix for extreme magnification near 135 degrees.
- [Development plan](PLAN.md) separates observed results from future work.

## Credits and licence

Original camera implementation by [memo33](https://github.com/memo33).
FreeCam development was assisted by OpenAI's GPT-6.3 Astra through Codex.

Distributed under the [GNU Lesser General Public License v3.0](LICENSE.txt).
See [third-party notices](Third%20Party%20Notices.txt) for attribution and licence details.

- [gzcom-dll](https://github.com/nsgomez/gzcom-dll) and [Windows Implementation Library](https://github.com/microsoft/wil) (MIT)
- [SC4Fix](https://github.com/nsgomez/sc4fix) and [sc4-growify](https://github.com/0xC0000054/sc4-growify) (MIT)
- [NAM-dll](https://github.com/NAMTeam/nam-dll) (LGPL 3.0)
