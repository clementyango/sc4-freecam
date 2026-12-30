# Building and testing

## Windows

Use Visual Studio 2022 or Build Tools with the C++ x86 tools and Windows SDK.
Open an **x86 Native Tools Command Prompt** at the repository root and run

```bat
git submodule update --init --recursive
powershell -NoProfile -File .\build.ps1
```

The script builds the DLL, runs the tests and creates an archive under
`out`. It does not install the DLL. Both the game and the DLL are 32-bit.
The MSVC runtime is statically linked.

For the upstream cross-compilation route, install clang-cl and lld-link on
Linux and use xwin to prepare an x86 MSVC CRT and Windows SDK under
`vendor/xwin`. Initialise submodules, then run `make`. This path builds
the Windows plugin only and has not been retested for FreeCam.

## How the camera works

The director registers the original console commands and attaches input when
the city opens. CameraInput handles input on the game window thread, groups
movement using a Windows timer and cancels pending input on focus loss.
CameraMotion converts pixel deltas to degrees and tracks remaining movement
across the yaw wrap. With smoothing enabled each update applies a fraction
of the remaining motion equal to 1 - exp(-elapsed / smoothingMs).

At the start of a drag, the view picks a terrain point in the centre of the
viewport. The camera has a target at offset 0x44, usually on a different plane
from that terrain point. OrbitTarget projects the same point along each new
view direction onto the target plane. The native update may constrain scrolling
near a map edge. If it moves the target, a position update restores the intended
pivot. Without a terrain hit, FreeCam uses the existing game target.

CameraView isolates version-specific details inherited from memo33. The stock
1.1.641 camera derives its heading from its native quarter-turn orientation plus
a yaw offset at 0x118. Its zoom index at 0x108 selects one of five pitch values.
The projection update at 0x7ccf80 uses mode 2, followed by a renderer redraw.
FreeCam changes the live yaw and two data tables in memory.
The game's tile width calculation depends on sin(abs(yaw)) + cos(yaw),
which vanishes at 135 degrees. During free rotation, two angle references in
that calculation use the stock yaw table. Rendering and picking still see the
live heading. The plugin checks the build, table contents and both instructions
before registration, restores memory permissions after writes and restores the
stock references and tables on reset or city exit. No game files are patched.

## Test scope

CameraTests checks yaw wrap, diagonal input, tilt limits, cancelled movement,
elapsed-time smoothing and invalid settings. InputTests binds the real Windows
subclass to a private message-only window with a substitute camera view. These
tests cannot establish rendering quality, city picking or game performance.

For a Steam test, close the game and use a fresh directory with a Plugins
subdirectory. Copy the DLL and INI there. Supply a full path ending with a
backslash to the game. For example, using a disposable directory without spaces

```text
-w -intro:off -CPUCount:1 -r800x600x32 -UserDir:C:\SC4FreeCamTest\
```

Confirm that the log and Regions directory appear inside the test folder before
loading a disposable city. Enable logging to compare input and camera updates.
Check the [milestone plan](../PLAN.md) for the in-game test matrix.

## Checking for zoom changes during rotation

Enable logging and test at a single zoom. Drag horizontally through a wide
arc past 135 or -135 degrees. From PowerShell run the following command with
the path to the new log.

```powershell
.\tests\CheckCameraLog.ps1 -Path .\out\Play\Plugins\SC4FreeCam.log
```

The script checks that projection scale stays positive and constant, and
requires samples near the angles that previously collapsed the projection.
In the Steam 1.1.641 test of 0.1.0-dev.4 at zoom 1, all 214 recorded updates
reported a scale of 2.613126. Thirteen were within five degrees of +/-135.
That is evidence for this camera path only. Sprite alignment, placement,
region thumbnails and extended play still need testing.
