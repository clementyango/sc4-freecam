# How SC4 FreeCam works

[Player guide](../README.md) | [Settings](CONFIGURATION.md) | [Build and test](DEVELOPMENT.md)

The stable point of reference is the patch of ground at the centre of the
window. The player changes heading and elevation around it. The game still
owns zoom levels, quarter turns, scrolling and the renderer.

The names below match the C++ source. The binary layout describes the
32-bit 1.1.641 Windows build. It is an observation about that build, not a
published game API.

## From one drag to one frame

1. `CameraDllDirector` checks the executable and registers for city and console
   messages. Configuration is read from the DLL directory once at startup.
2. At city entry, `CameraInput` installs a Windows subclass on the active game
   window. It handles a press only if the game's window manager reports the 3D
   view or a direct child. Steam testing showed that open ground belongs to a
   child window. Accepting only the parent silently discarded genuine drags.
3. `CameraView::Center` asks the game for the terrain below the viewport centre.
   A successful pick becomes a fixed pivot for the gesture. A failed or
   non-finite pick leaves the normal game target in use.
4. `CameraMotion::Drag` adds pixel deltas to a pending angular displacement.
   A window timer batches mouse messages. `Advance` converts elapsed time to a
   fraction of that displacement. Camera work runs on the window thread.
5. `CameraView::Apply` writes the angles, projects the pivot back onto the
   target plane, asks the game to update its position and requests a redraw.
   A short-lived view reference prevents a renderer from one city being reused
   in another.
6. Release ends mouse capture. Direct movement consumes the last delta
   immediately. With smoothing, the timer finishes the remaining movement.
   Loss of focus, interrupted capture, reset and shutdown cancel pending input.

### Input ownership

The original game and other window subclasses receive unclaimed messages through
`DefSubclassProc`. The toggle is checked even while mouse control is disabled so
the player can turn it back on. It requires the configured key and exact
modifiers. Modal windows keep their keys. A held key repeats with bit 30 set
in the Windows key message, so only the first press toggles. FreeCam remembers
a consumed press until release in case either modifier is released first.

The default changed from F8 because that key already returns to the region.
Letter shortcuts use Ctrl and Shift together to keep ordinary typing available.
An explicitly configured function key remains available for older INIs.

Mouse capture keeps the drag coherent if the cursor leaves the viewport.
Releasing capture can synchronously deliver `WM_CAPTURECHANGED`. Clearing the
drag flag first distinguishes a normal release from an interruption.
Wheel events during a drag are consumed to prevent an accidental roll from
changing zoom. A click that never becomes a drag can start a double-click
reset. Timing and distance for the second press come from Windows.

## Motion and units

| Value | Meaning and reason |
| --- | --- |
| 5 client pixels | A movement on either axis must reach this distance before a click becomes a drag. Small hand movements still allow a reset. |
| 3 to 1 | With axis assist, a stroke that starts at least three times as wide as it is tall starts in yaw-only mode. |
| More than 8 pixels and over half the horizontal displacement | Both conditions must hold for vertical motion to unlock. The different entry and exit thresholds avoid rapid switching. |
| 0.25 and 0.15 degrees per pixel | Initial horizontal and vertical sensitivities. A 360-pixel horizontal stroke turns 90 degrees. A 100-pixel upward stroke adds 15 degrees before clamping. |
| 15 to 85 degrees | Default mouse range. Shallow views magnify alignment problems. Near-vertical views can expose rendering artefacts. These are adjustable preferences. |
| 10 ms | Requested timer interval while movement is pending. Windows schedules delivery, so the interval does not guarantee a frame rate. |
| 0.001 degrees | Finish the remaining smoothed movement below this threshold. A separate epsilon keeps the engine away from exact cardinal projections. |

### Why pending rotation stays unwrapped

A rapid 250-degree stroke should turn through 250 degrees in the direction
of the mouse. Wrapping the pending movement first would reverse it into a
110-degree turn. Only the displayed yaw is wrapped using the remainder
modulo 360. The sign flips once on conversion to game radians.

Upward mouse motion has a negative Windows Y delta. Subtracting it increases
pitch. The target is clamped before smoothing so hitting a limit cannot build
up a backlog. Horizontal motion preserves any custom per-zoom pitches.
A vertical change starts from the current zoom's pitch and fills all five
entries to retain the chosen tilt while zooming.

With smoothing time `tau` and elapsed milliseconds `dt`, the applied fraction
is `1 - exp(-dt / tau)`. At one time constant, about 63% of the movement has
been applied. Two 16 ms steps therefore give the same result as one 32 ms
step up to rounding. Zero smoothing or a failed timer applies all motion.

### Keeping the terrain under the centre still

The engine looks at a target on a reference plane. A visible hillside can
sit well above it. Rotating around the target alone makes the hillside slide
across the screen. `OrbitTarget` projects the picked terrain point onto that
plane along the new viewing direction.

```text
heading  = (nativeOrientation + 1) * pi / 2 + signedYawRadians
distance = (pivot.y - planeY) / tan(pitchRadians)
target.x = pivot.x - cos(heading) * distance
target.y = planeY
target.z = pivot.z - sin(heading) * distance
```

X and Z span the ground and Y is height. At a pitch of 45 degrees a height
difference of 100 world units produces a horizontal distance of 100. If both
points already have the same height, the target is the pivot. Reusing one
pick throughout the drag avoids compounding terrain-picking errors.

### Why the old view zoomed while turning

In the first working mouse build the reported zoom index stayed constant,
yet trees filled the screen and the image could turn black. SimCity 4 computes
projected tile width using `sin(abs(yaw)) + cos(yaw)`. At 135 degrees the
terms cancel. Simply holding the zoom index steady cannot preserve scale.

The renderer needs the changing heading for picking and drawing. Only the two
yaw reads in the width calculation are directed to a second, stock yaw table.
The terrain and renderer still receive live pitch. The live camera gets its
yaw directly, so FreeCam leaves the camera constructor alone. At the stock
22.5-degree offset the original width references are restored.

## Integration reference for maintainers

### Game interfaces and IDs

The director, event identifiers and camera lookup follow
[memo33's implementation](https://github.com/memo33/sc4-3d-camera-dll).
These IDs are values passed to game interfaces, separate from memory addresses.

| ID | Purpose |
| --- | --- |
| `0x23B41621` | Director identity shared with upstream. Install only one camera DLL. |
| `0x26D31EC1` and `0x26D31EC2` | Post-city initialisation and pre-city shutdown. Scope input and commands to an open city. |
| `0x230E27AC` | Cheat issued. Ignore unrelated command IDs. |
| `0x4A3A1EF5` and `0x6E88F96F` | Pitch and yaw commands respectively. |
| `0x6104489A` | Application window under the game's main window. |
| `0x9A47B417` and `0xFA47B3F9` | 3D view child ID and requested interface ID. Release the returned view reference after use. |

### Camera layout

Offsets are in bytes from the current camera control. Unnamed padding in the
C++ layout represents fields the plugin does not interpret.

| Offset | Access | Meaning |
| --- | --- | --- |
| `0x44` | Read and write | Three floats for the look-at target. Its Y coordinate supplies the reference plane. |
| `0x108` | Read | Zero-based zoom index. Clamp array lookups to the fifth entry. |
| `0x10C` | Read | Native quarter-turn orientation. The plugin preserves it on reset. |
| `0x118` | Write | Signed yaw offset in radians, identified upstream. |
| `0x11C` | Game-managed | Current pitch. The game rebuilds it from the zoom table. |
| `0x134` | Diagnostic read | Projection scale in world units per pixel. Compare this at a fixed zoom during rotation. |

### Absolute addresses

Upstream supplied the angle tables and position update entry point. The
target, orientation, scale field and tile-width reads were traced during
FreeCam's Steam investigation. The static layout assertions check the C++
data structure. They cannot establish compatibility with a different game.

| Address | Purpose |
| --- | --- |
| `0x400000` | Expected executable base. The absolute addresses below assume this mapping. |
| `0xABCFC4` and `0xABCFD8` | Five renderer yaw floats followed by five pitch floats. Both arrays receive live angles. |
| `0xABACB8` and `0xABACCC` | Second yaw and pitch arrays. Preserve stock yaw for scale and write pitch for camera updates. |
| `0x7F8304` and `0x7F8311` | Two indexed yaw loads in the tile-width calculation. Validate both instructions and their table operands before changing the references. |
| `0x7CCF80` | Camera position update. Mode 2 updates the projection and sends change notifications. Mode 0 corrects a displaced target without repeating the full angle update. |

Mode 2 can reapply the game's scroll limits. If either horizontal coordinate
moves by more than 0.01 world units, FreeCam reapplies the desired target
and requests mode 0. The tolerance avoids chasing float noise. A full redraw
follows. Frame drops during rotation remain an open issue.

### Compatibility, restoration and limits

- Read the file version before accessing fixed addresses. Require version
  1.1.641, the expected module base, stock table contents and both expected
  scale reads. A mismatch prevents normal camera registration. These checks
  cover specific assumptions, not every possible DLL conflict.
- Data pages are made writable for the table update and their previous
  permissions are restored. The two scale operands share a code page.
  Changing them temporarily requires write access and an instruction-cache
  flush. The installed executable on disk stays unchanged.
- Reset uses the original float constants to avoid round-trip conversion
  errors. On city exit the view may already be unavailable, so cleanup
  restores shared tables and scale references without dereferencing it.
  Failed updates cancel movement and leave cleanup armed. Check the log
  if restoration fails.
- Never assume another executable revision uses these addresses. Keep
  support restricted until the layout, update convention, table contents
  and input path have been independently checked for that revision.

See [verification steps](DEVELOPMENT.md) for the regression test and the
remaining in-game checks.
