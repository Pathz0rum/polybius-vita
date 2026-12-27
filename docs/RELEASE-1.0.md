# Polybius for PS Vita · 1.0

**Stable release** · Rogue Synapse’s 2007 game · Native ARMv7 runtime · `PLYS00601`

[**Download the complete setup kit**](https://github.com/Pathz0rum/polybius-vita/releases/download/v1.0/Polybius-Vita-1.0-Setup.zip) · [**VPK only**](https://github.com/Pathz0rum/polybius-vita/releases/download/v1.0/Polybius-1.0-FullTap.vpk) · [Controls](https://github.com/Pathz0rum/polybius-vita#controls)

> [!WARNING]
> Rapid flashing, moving patterns, brief messages and sudden sounds. **△** enables reduced flashing on the warning screen. This cannot eliminate all risk.

### First install

Use a homebrew-enabled Vita with VitaShell and a computer with [Python 3.9+](https://www.python.org/downloads/). The setup kit includes the VPK, importer, Windows helper and instructions. The game data comes from your own copy of the [original Windows v6.1 ZIP](https://www.indiexpo.net/en/games/polybius).

1. Extract **Polybius-Vita-1.0-Setup.zip**. Keep **POLYBIUS_v6-1.zip** unopened.
2. **Windows** — Drag the game ZIP onto `Import-Windows.cmd` in the extracted folder. **macOS / Linux** — Put the game ZIP beside `import61.py`, open a terminal there and run `python3 import61.py "POLYBIUS_v6-1.zip" private`.
3. After a successful import, copy `private/poly61.bin` to **`ux0:data/poly61/poly61.bin`**. Create the folder if needed.
4. Transfer `Polybius-1.0-FullTap.vpk` to `ux0:download/` and install it in VitaShell.
5. Open **Polybius 6.1** and tap the teal logo. Press **✕** to continue. At the title, tap **START**, release, then press **✕** to play.

### Already installed?

Back up `ux0:data/poly61/`, then install the VPK over the existing bubble. Keep your imported BIN and saves. The package version is **01.07** for upgrade compatibility. Press **R** to change Ship / Screen rotation, reduced flashing or display width.

### Support

Press **L** during a problem. Copy `ux0:data/poly61/runtime.log` before restarting and [open an issue](https://github.com/Pathz0rum/polybius-vita/issues/new?template=bug.yml). The wide logo launch target needs physical Vita confirmation. [Known limits and test results](https://github.com/Pathz0rum/polybius-vita/blob/v1.0/docs/TECHNICAL.md#release-status).

**AI disclosure** — The maintainer credits **GPT-6.3 Astra** with developing the entire Vita port. The original game is by Doc and Rogue Synapse. The maintainer supplied the artwork and performed Vita testing.

Port code under [The Unlicense](https://github.com/Pathz0rum/polybius-vita/blob/v1.0/LICENSE). Original Polybius code and assets **All Rights Reserved**. [Credits and notices](https://github.com/Pathz0rum/polybius-vita/blob/v1.0/NOTICE.md).

VPK SHA-256 — `2a5994f0478c89a4a60bd2d894d2cdd00c461ab81f5c3b631ae847b455a90fab`
