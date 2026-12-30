# Troubleshooting

[Player guide](../README.md) | [Settings](CONFIGURATION.md) | [Developer tests](DEVELOPMENT.md)

## Start here

1. Test in an open city with any tutorial or modal dialog dismissed. The
   region map has no FreeCam controls.
2. Check that `SC4FreeCam.dll` is directly inside a Plugins folder. Check both
   installation and user directories for duplicate or older camera plugins.
3. Look for `SC4FreeCam.log` beside the DLL. Its first line identifies the
   loaded build. Save a copy before restarting because the log is overwritten.

## Symptoms

| Symptom | What to check |
| --- | --- |
| No log | Confirm the active user directory, DLL location and folder write access. An unwritable log folder also prevents log creation. |
| Version or camera table warning | Check the executable's file version for 1.1.641. Try a clean profile with only FreeCam. A conflicting camera modification can also fail the checks. |
| Unable to attach to game window | Return to the region and reopen a disposable city with the game in the foreground. |
| F8 still toggles FreeCam | Check the log header and the INI beside that exact DLL. Replace an old `ToggleKey=F8` with `ToggleKey=Ctrl+Shift+F` and restart. |
| A drag does nothing | Try the centre of the terrain. Check `Enabled`, `RotateButton` and the toggle. The first five pixels distinguish a drag from a click. |
| Tilt stops responding on a sideways drag | Start a fresh diagonal stroke or disable `AxisAssist`. |
| Selection or right-drag panning stops working | Reset `RotateButton=Middle`. FreeCam takes over the assigned map button. |
| Movement continues briefly after release | Set `SmoothingMs=0` for an immediate stop. |
| The frame rate drops during rotation | This is a known preview issue. Compare with logging off. Please include both moving and stationary FPS when reporting it. |
| Buildings stretch, disappear or look stale | Reset the angles. Try a normal zoom change, especially at zooms 5 and 6. The game has pre-rendered building views. |
| The view swings away from a hillside | Start with visible terrain at screen centre and `CenterOrbit=true`. Without a valid pick, the game target is used. |
| The region thumbnail looks unusual | Reset before saving. The upstream alternative is to hold Alt while pressing Save for a fast save. |
| Camera refresh or restoration fails | Stop testing, restart the game and preserve the log. Compare with a clean test profile before using a valued city. |

## Read the log

Set `EnableLogging=true` under `[General]`, restart, reproduce the problem
once and copy the relevant lines. Switch logging back off afterwards.
The default log includes the header, information and errors. Detailed mode
also records per-update diagnostics and can grow quickly.

- `City controls attached.` confirms the game window accepted the input handler.
- `Map button down.` confirms the configured press reached the map and mouse
  capture succeeded. `FreeCam on` and `FreeCam off` report toggle changes.
- `Orbit pivot` gives the initial world point. `Center shift` compares the
  terrain under the centre after an update with that point. Values are world
  units, not pixels. These lines require a successful terrain pick.
- `Scale` reports world units per pixel. Compare readings at the same zoom.
  `Zoom` describes the camera table entry, followed by yaw and pitch in degrees.
  The last two game zooms share a pitch entry.

## Report a problem

Include enough information for someone else to repeat it. Remove unrelated
personal details from screenshots and logs. A short clip with the zoom
indicator visible is particularly useful for movement issues.

```text
FreeCam version and game file version
Windows version, renderer and screen resolution
Relevant plugins and non-default INI settings
Starting zoom, terrain or city type, and selected tool
Steps, including mouse button and drag direction
Expected result and observed result
Does reset fix it? Does it also happen with only FreeCam installed?
Relevant log excerpt or short recording
```
