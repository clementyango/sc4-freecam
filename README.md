# SC4 FreeCam

Rotate and tilt the camera in SimCity 4 Deluxe by dragging the mouse.

SC4 FreeCam is a fork of [memo33's 3D Camera DLL](https://github.com/memo33/sc4-3d-camera-dll).
It keeps the original console commands and adds mouse controls.

**Development preview 0.1.0-dev.4.** Test with a disposable city. See the
[development plan](PLAN.md) for outstanding checks.

## Installation

Use the Windows digital edition of SimCity 4 Deluxe, version 1.1.641.
The initial test platform is the Steam release on Windows.

1. Close the game. Move any existing copy of memo33's camera DLL or an older FreeCam build outside both Plugins folders.
2. [Build the plugin](docs/DEVELOPMENT.md) or extract a preview archive.
3. Place `SC4FreeCam.dll` and `SC4FreeCam.ini` directly inside `Documents\SimCity 4\Plugins`.
4. Launch the game and open a city.

Keep only one camera DLL installed. To uninstall, close the game and remove
the FreeCam DLL and INI.

## Controls

| Input | Action |
| --- | --- |
| Hold the scroll wheel and drag sideways | Rotate |
| Hold the scroll wheel and drag up or down | Tilt |
| Drag diagonally with the wheel held | Rotate and tilt together |
| Double-click the wheel | Reset yaw and the five zoom pitches |
| F8 | Toggle mouse controls. Switching off restores default angles. |
| Right mouse, arrow keys and wheel scrolling | Original game pan and zoom controls outside a drag |

Start with a sideways stroke to keep tilt steady. Start diagonally for free
movement on both axes. Release the wheel before scrolling to zoom.

Adjust sensitivity, inversion, tilt limits, bindings and smoothing in
[SC4FreeCam.ini](SC4FreeCam.ini). See the [settings guide](docs/CONFIGURATION.md)
for ranges and defaults.

## Console commands

Press Ctrl+X in a city. Angles are in degrees.

| Command | Result |
| --- | --- |
| `CameraYaw 45` | Set a 45-degree heading offset |
| `CameraYaw` | Restore the 22.5-degree offset |
| `CameraPitch 85` | Use a near-overhead view at every zoom |
| `CameraPitch 30 35 40 45 50` | Set individual pitches for zooms 1 through 5 |
| `CameraPitch` | Restore pitches of 30, 35, 40, 45 and 45 degrees |

When given fewer than five pitches, the last value fills the remaining entries.

## Limitations and troubleshooting

- Buildings can look distorted at unusual angles. The game uses pre-rendered building views.
- Check for stale graphics at zooms 5 and 6. Try changing zoom if the scene does not fully refresh.
- **Reset before saving** to keep the region thumbnail at its normal angle. The upstream workaround is to hold Alt when pressing Save for a fast save.
- If nothing happens, check the game version, the plugin location and `SC4FreeCam.log` next to the DLL. Set `EnableLogging=true` and restart to record camera updates.

## Development and credits

[Build and test guide](docs/DEVELOPMENT.md) · [Changelog](CHANGELOG.md) · [Plan](PLAN.md)

Original camera implementation by [memo33](https://github.com/memo33).
FreeCam development was assisted by OpenAI's GPT-6.3 Astra through Codex.

Distributed under the [GNU Lesser General Public License v3.0](LICENSE.txt).
See [third-party notices](Third%20Party%20Notices.txt) for attribution and licence details.

- [gzcom-dll](https://github.com/nsgomez/gzcom-dll) and [Windows Implementation Library](https://github.com/microsoft/wil) (MIT)
- [SC4Fix](https://github.com/nsgomez/sc4fix) and [sc4-growify](https://github.com/0xC0000054/sc4-growify) (MIT)
- [NAM-dll](https://github.com/NAMTeam/nam-dll) (LGPL 3.0)
