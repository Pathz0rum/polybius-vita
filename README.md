<p align="center">
  <img src="docs/polybius-256x54.png" alt="POLYBIUS" width="483" height="102">
</p>

<h1 align="center">Polybius for PlayStation Vita</h1>

<p align="center">
  <b>Rogue Synapse’s 2007 arcade game, running natively on PS Vita.</b><br>
  Orbit the base, shoot the right numbers and bring it down to zero.
</p>

<p align="center">
  <a href="https://github.com/Pathz0rum/polybius-vita/releases/tag/v1.0.1"><b>Download v1.0.1</b></a> ·
  <a href="#installation">Install</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#updating">Update</a> ·
  <a href="#uninstalling">Uninstall</a> ·
  <a href="docs/SUPPORT.md">Report a problem</a>
</p>

<p align="center">
  <a href="https://discord.gg/AaXA2N4ADt">
    <img src="https://img.shields.io/badge/Discord-Join%20the%20Community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Join our Discord server" />
  </a>
</p>

> [!IMPORTANT]
> **AI disclosure** — The project maintainer credits **GPT-6.3 Astra** with creating the entire Vita port, including its runtime, importer, build tools and documentation. Rogue Synapse created the original game. The maintainer supplied the LiveArea artwork and tested builds on a physical Vita.

> [!WARNING]
> **Photosensitivity** — Polybius contains rapid flashes, moving patterns, brief messages and sudden sounds. Press **△** on the first screen to enable reduced flashing before continuing. It defaults to off and cannot remove all risk.

## About

The port runs the compiled program from **Polybius 6.1** through a native ARM interpreter. VitaSDK and libvita2d handle graphics, input and sound on the handheld. The Windows executable stays on your computer. The game needs a one-time import from your own copy of the original ZIP.

The default **Ship** setting sends your ship around the base. Choose **Screen** to keep your ship in place while the playfield turns. Press **R** during play to switch between them. You can also choose the original 4:3 view or reveal extra space at the sides without stretching the picture.

<p align="center">
  <img src="sce_sys/pic0.png" width="768" alt="Release splash artwork showing the title, central base, orbiting ship and numbered targets">
  <br><sub>Version 1.0 launch artwork</sub>
</p>

## Installation

You need a homebrew-enabled Vita with VitaShell, a computer with Python 3.9 or newer, and the original [Polybius 6.1 Windows ZIP](https://www.indiexpo.net/en/games/polybius). Leave the game ZIP intact.

**Easy Windows setup** - [Download the setup kit](https://github.com/Pathz0rum/polybius-vita/releases/download/v1.0.1/Polybius-Vita-1.0.1-Setup.zip), extract it and drag the original game ZIP onto `Import-Windows.cmd`. After it reports success, go to step 3.

### Manual setup

1. Download [Polybius-1.0.1-FullTap.vpk](https://github.com/Pathz0rum/polybius-vita/releases/download/v1.0.1/Polybius-1.0.1-FullTap.vpk) and [import61.py](https://github.com/Pathz0rum/polybius-vita/releases/download/v1.0.1/import61.py). Put the importer beside `POLYBIUS_v6-1.zip`.
2. Open a terminal in that folder. Run the command below. On macOS or Linux, use `python3` if needed.

   ```sh
   python import61.py "POLYBIUS_v6-1.zip" private
   ```

3. Wait for `Imported 46659 words 13834 instructions`. Create `ux0:data/poly61/` in VitaShell and copy **only** `private/poly61.bin` into it. Keep the generated listing on your computer.
4. Transfer the VPK to `ux0:download/`, select it in VitaShell and confirm installation. You can delete the installer afterward.
5. Open **Polybius** from the home screen and tap the teal logo. Choose your options and press **✕**. Wait for the game logo, tap **START** once, release it, then press **✕** to play.

```text
ux0:data/
└── poly61/
    └── poly61.bin      26,882,716 bytes
```

Already have a working `poly61.bin`? Skip the import and [update in place](#updating). For checksum errors or a missing data message, see [installation help](docs/SUPPORT.md#installation-checks).

## Controls

| Control | During play or at the title | Warning and pause screen |
| :-- | :-- | :-- |
| **D-pad ← →** | Orbit or turn the playfield | Switch Ship / Screen |
| **D-pad ↑ ↓** | Change distance from the base | |
| **Left stick** | Same directions as the D-pad | |
| **✕ Cross** | Fire, confirm or start with credit | Save and continue |
| **START** | Insert a coin after loading | |
| **△ Triangle** | Open Diagnostics in attract mode | Toggle reduced flashing |
| **□ Square** | Original false-off switch when enabled | Toggle 4:3 / full width |
| **R** | Pause and open options | |
| **L** | Mark a problem in the log | |
| **SELECT** | Original exit key | |
| **○ Circle** | | Close the app |

### Playing your first round

Read the number on the base. Shoot a polygon if its number divides the base evenly or matches one of its digits. For example, with **42** on the base, **6** divides it and **4** matches a digit. Catch a numbered polygon with your ship to recover shields. Get the base to zero to advance.

In Diagnostics, use **↑ ↓** to move through entries, **← →** to change values and **✕** to select. Use **Save Changes** before leaving. Press **△** to return to the title.

## Updating

1. Close the game with **R**, then **○**. Back up `ux0:data/poly61/` to keep scores, controls and settings.
2. Install the [latest VPK](https://github.com/Pathz0rum/polybius-vita/releases/latest) over the existing bubble with VitaShell. Leave the data directory in place.
3. Start the game and check your settings. Older two-byte preferences retain the display options and default to Ship rotation.

The port release is **1.0.1**, the original game is **6.1**, and the Vita package reports **01.08** so it can update earlier builds. The title ID is `PLYS00601`.

## Uninstalling

Back up `ux0:data/poly61/` first. Close the game, enter edit mode on the Vita home screen and choose **Delete** from the Polybius bubble menu. Keep the data folder for a later reinstall. For complete removal, delete **only** `ux0:data/poly61/` in VitaShell. This also removes local scores, settings, logs and the imported game.

## Issues and pull requests

Press **L** once when a problem occurs. Copy `ux0:data/poly61/runtime.log` before restarting and [open a GitHub issue](https://github.com/Pathz0rum/polybius-vita/issues/new?template=bug.yml). If the app never starts, describe the last screen you saw. [Reporting guide](docs/SUPPORT.md) · [Known limits](docs/TECHNICAL.md#release-status)

Pull requests are welcome. See [Contributing](CONTRIBUTING.md) and [Building and testing](docs/BUILD.md).

## Credits and licensing

| Component | Credit and terms |
| :-- | :-- |
| Vita runtime, importer, build and test code | [The Unlicense](LICENSE) |
| Original Polybius program, assets, audio and text | Doc and Rogue Synapse, 2007. **All Rights Reserved.** No license to these materials is granted here. |
| LiveArea and splash art | Supplied by Pathz0rum, based on original game screenshots. Excluded from The Unlicense. |
| Toolchain and graphics | [VitaSDK](https://vitasdk.org/) and [libvita2d](https://github.com/xerpi/libvita2d) by xerpi, [MIT notice](libvita2d-LICENSE.txt) |

This is an unofficial fan port. See [rights and artwork credits](NOTICE.md) for source details.
