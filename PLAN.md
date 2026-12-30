# SC4 FreeCam development plan

Build a mouse-driven camera for SimCity 4 Deluxe 1.1.641, based on
[memo33's 3D Camera DLL](https://github.com/memo33/sc4-3d-camera-dll).
A player should be able to explore a city without typing a command.
Keep upstream history, console commands, licensing and third-party notices.

## Current status

The local 0.1.0-dev.5 preview builds on Windows. Steam testing of dev.4 confirmed
mouse rotation, tilt and the correction for scale changes during horizontal
rotation. The log captured double-click reset and the former F8 toggle.
The new Ctrl+Shift+F shortcut passed Windows input tests and still needs
an in-game check. The INI, original commands, build
script and preview packaging are in place. The CI workflow has yet to run.
Native pan and zoom behaviour, building placement, all zoom levels, save
thumbnails, sprite rendering and long sessions still need broader testing.
No release has been published.

## Milestones

The milestones below are development targets. Live refresh was the first in-game test.

| Target | Work and acceptance test |
| --- | --- |
| 0.1 | Build upstream, inspect the game interfaces and demonstrate continuous yaw during a drag without zooming to refresh. |
| 0.2 | Add simultaneous yaw and pitch, 360 degree wrapping, sensible tilt limits and a stable focus point. Check each of the four native orientations. |
| 0.3 | Verify camera-relative panning, wheel zoom and keyboard movement at all six zoom levels. Reuse native behaviour where it works. |
| 0.4 | Add validated INI settings, optional frame-rate-independent smoothing, double-click reset and a toggle. Retain per-zoom console settings. |
| 0.5 | Investigate flicker, sprite orientation, clipping, terrain refresh and performance, especially at high zoom. Document remaining problems. |
| 0.6 | Test placement, tools, menus, focus loss, switching cities, saves and region thumbnails. Restore runtime changes on shutdown. |
| 0.9 | Test a release candidate, finish documentation, automate builds where practical and prepare a local distribution archive. |
| 1.0 | Release after in-game validation and explicit approval for publication. |

## Control goals

- Drag the middle button horizontally to rotate, vertically to tilt, or diagonally for both.
- Double-click the middle button to reset. Toggle with Ctrl+Shift+F to keep F8 available for exiting to the region.
- Preserve right-drag pan, wheel zoom and arrow keys. Avoid interference with UI and tools.
- Keep CameraYaw and CameraPitch. Provide optional SC4FreeCam.ini settings for
  enablement, sensitivity, inversion, limits, bindings, smoothing and diagnostics.
  Start from working defaults when settings are missing or invalid.

## Engineering and verification

1. Work locally on a feature branch. Initialise pinned dependencies and establish
   a repeatable x86 build. No changes to the installed game executable.
2. Separate camera calculations, settings, input and version-specific integration.
   Prefer game callbacks, keep updates on the game thread and guard unsupported versions.
3. Unit-test the platform-independent logic and exercise invalid settings.
   Use an isolated user directory and disposable test city for game tests.
   Preserve installed plugins and saves. Record observations separately from goals.
4. Check short and sustained drags, reset, disable, alt-tab, city exit, re-entry,
   underground views, roads, zoning, demolition, building placement, save/load,
   region previews and performance. Investigate refresh and picking failures.
5. Update the README with verified controls, installation, troubleshooting,
   upstream credit, AI disclosure and licence. Add a changelog, configuration
   reference and build notes. Capture a real demo after controls work.
6. Package the DLL, example INI, documentation, licence and notices.
   Keep commits local until explicitly authorised to push or publish.

## Later possibilities

Cinematic UI hiding, bookmarks, automatic orbit, continuous zoom, camera paths,
photo mode, in-game settings and WASD are outside the first release.
