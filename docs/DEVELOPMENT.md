# Build and verify SC4 FreeCam

[Player guide](../README.md) | [Technical reference](TECHNICAL.md) | [Troubleshooting](TROUBLESHOOTING.md)

## Build on Windows

Use Visual Studio 2022 or Build Tools with the C++ desktop workload, MSVC
x86 tools and a Windows SDK. Open an **x86 Native Tools Command Prompt** at
the repository root. The game loads 32-bit DLLs, even on 64-bit Windows.

```bat
git submodule update --init --recursive
powershell -NoProfile -File .\build.ps1
```

The build uses C++20 and statically links the MSVC runtime. It compiles the
DLL, runs the tests, copies the example INI and packages the preview under
`out`. It does not install anything in the game. After a failed build, do
not assume that a ZIP left from a previous run contains the latest DLL.

| Output | Purpose |
| --- | --- |
| `out\SC4FreeCam.dll` | Game plugin, exporting `GZDllGetGZCOMDirector` |
| `out\SC4FreeCam.ini` | Example defaults for this build |
| `out\CameraTests.exe` | Standalone tests. Run from the repository root. |
| `out\SC4FreeCam-preview.zip` | DLL, settings, player and developer guides, plan, changelog, licence and notices |

If `cl.exe` is missing, check the developer prompt. If the pointer-size
assertion fails, select the x86 target. Missing WIL or gzcom headers usually
mean the submodules have not been initialised. A file-in-use error can mean
the game is still running with a DLL loaded from the output location.

For the upstream Linux cross-build route, install clang-cl and lld-link and
prepare the x86 MSVC CRT and Windows SDK under `vendor/xwin` using xwin.
Initialise submodules and run `make`. This builds the Windows DLL and copies
the INI. This route has not been retested for FreeCam.

## What the automated tests cover

- `tests/CameraTests.cpp` checks the terrain projection across all four native
  orientations, yaw wrapping, tilt bounds, smoothing across different time
  steps, cancellation, missing settings and valid and invalid shortcut values.
- `tests/InputTests.cpp` attaches the production Windows subclass to a private
  message-only window. It substitutes a recording camera view. It checks map
  and modal filtering, diagonal movement, double-click reset, focus loss,
  Ctrl+Shift+F, incomplete shortcuts, repeat suppression, legacy bindings,
  axis assist and teardown.
- `tests/CheckCameraLog.ps1` analyses a real in-game diagnostic log separately.
  It needs a wide rotation at one zoom level. It is not run by the build.

A passing test executable cannot establish visual quality, compatibility with
other DLLs or whether the game dispatches a particular shortcut.

## Reproduce a test without touching existing cities

1. Close the game. Create a fresh directory such as `C:\SC4FreeCamTest` with
   a `Plugins` subfolder. Copy the DLL and INI directly into that subfolder.
2. Check the installation-wide Plugins folder as well. A separate user
   directory does not isolate plugins installed globally.
3. Supply these launch options for the test session. Use an absolute path
   without spaces and keep the trailing backslash.

```text
-w -intro:off -CPUCount:1 -r800x600x32 -UserDir:C:\SC4FreeCamTest\
```

4. Confirm that the test directory contains `Regions` and the plugin log
   before opening a disposable city. Check the version on the first log line.
5. Remove test-only launch options afterwards if you saved them in Steam.
   Keep the normal user directory and its saves separate.

### Manual checks for a preview

| Test | Expected observation |
| --- | --- |
| Rotate near a landmark at each zoom and native quarter turn | The landmark near screen centre stays close to it. Scale stays stable at a fixed zoom. |
| Start horizontal, vertical and diagonal strokes | Axis assist filters small vertical drift. A diagonal stroke changes both angles. |
| Press Ctrl+Shift+F, hold it, release modifiers first, then press again | One toggle per press. Disabling resets angles. Enabling allows another drag. |
| Try F8 in a disposable city with the shipped INI | The game handles exit to region. FreeCam does not toggle. |
| Open a dialog, change focus during a drag, leave and re-enter the city | No stuck capture, lingering movement or duplicate input. |
| Pan, scroll, use the keyboard and switch zooms at an unusual angle | Check direction, zoom transitions, sprites and drawing at zooms 5 and 6. |
| Use roads, zoning, placement, underground views and demolition | Compare the cursor preview with the affected tile. |
| Reset, save, inspect the region and reload | Check both thumbnail and city. Repeat in an expendable copy at a custom angle to isolate differences. |
| Compare long rotations with idle views | Record frame rate, resolution, renderer, city size and logging state. |

### Check scale during rotation

Enable detailed logging and restart. Stay at a single zoom and rotate slowly
through 135 or -135 degrees. Run the following from PowerShell in the source
checkout, substituting the actual log path.

```powershell
.\tests\CheckCameraLog.ps1 -Path 'C:\SC4FreeCamTest\Plugins\SC4FreeCam.log'
```

The script requires at least two updates and a sample within five degrees of
either critical heading. Scale must be positive, finite and constant within
0.00001. A mixed-zoom log needs a fresh single-zoom run.

In a Steam 1.1.641.0 test of dev.4 at zoom 1, all 214 updates in a recorded
sample reported 2.613126 world units per pixel. Thirteen were near the critical
headings. This result covers projection scale only. See the
[technical reference](TECHNICAL.md) for the underlying calculation.

## Before sharing a build

- Match the version in `src/version.h`, README, changelog and log header.
- Run the build from a clean checkout with pinned submodules. Check that
  the ZIP contains the working x86 binary, stock INI with logging off, guides,
  licence and notices. Keep saves, local logs and compiler files out of it.
- Record in-game results separately from unit tests. Label remaining limitations
  and link the exact source revision used to build the archive.
- Keep a copy of the previous working build for regression testing.
