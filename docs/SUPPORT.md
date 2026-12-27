# Reporting a problem

[Open a bug report](https://github.com/Pathz0rum/polybius-vita/issues/new?template=bug.yml) · [Search existing issues](https://github.com/Pathz0rum/polybius-vita/issues) · [Installation](../README.md#installation)

## Capture the problem

1. If the game is responsive, tap **L** once while the bug is visible. Let it run for a few seconds. This writes a scene marker, not a screenshot.
2. Exit with **R** then **○**. If it crashed, go directly to VitaShell.
3. Copy **`ux0:data/poly61/runtime.log` before launching again**. If you already reopened the app, copy `runtime.previous.log` too. Only one previous log is retained. Logs also rotate at about 2 MiB.
4. Review the logs for private information. Drag the files into the issue form or attach a ZIP containing just the logs. Include a screenshot for display problems if useful. Never attach the original game, `poly61.bin`, `listing.txt` or your entire data directory.
5. Include the Vita model or emulator version, firmware, port version, display settings, level, exact inputs and what happened. If no log was created, include the last visible screen and any error code.

For example, “PS Vita 2000, v1.0, Ship, 4:3. At level 1 I held Right after resuming. The ship stayed still but the base rotated. I tapped L while it was happening.”

## Installation checks

| Symptom | What to check |
| :-- | :-- |
| Python is missing | Install [Python 3](https://www.python.org/downloads/) and open a new terminal. On Windows try `py -3`. |
| Wrong executable or missing ZIP entry | Use the original v6.1 ZIP with `POLYBIUS v6-1/POLYBIUS 6-1.EXE` inside. A GitHub source ZIP cannot supply the game. |
| Pack mismatch | Start with a clean ZIP. Ignore partial output. Transfer the BIN only after the importer reports success. |
| Missing data | Check `ux0:data/poly61/poly61.bin`. It must be 26,882,716 bytes. Look for a duplicate folder or a hidden second extension. |
| Logo does nothing | Report where you tapped and whether the Vita opened the warning screen. A shell launch failure may leave no new log. |
| No credit | Wait until the title has loaded. Tap START, release, then press ✕. |
| Controls changed | Back up the folder first. With the app closed, move only `control.dat` out of the data folder to reset the original key mapping. |
| The whole screen spins | Press R, select Ship with D-pad Left or Right, then press ✕. |

## Reading the log

The v1.0 executable identifies itself as **build 4**. A successful import normally shows `pack OK files=209` and `bitmap textures=85 expected=85`. A `MARK` is followed by camera and scene information. The `fps_x10` value is ten times the presentation rate. A game update and a displayed frame are different measurements.
