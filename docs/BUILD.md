# Building for Vita

The [stable VPK](https://github.com/Pathz0rum/polybius-vita/releases/tag/v1.0.1) is ready to install. Building is optional. The executable builds without the original game data.

## Windows and PowerShell

1. Download the [Windows VitaSDK](https://github.com/vitasdk/autobuilds/releases) and a matching hard-float [libvita2d package](https://github.com/vitasdk/packages/releases/tag/master). Extract the library into the SDK's `arm-vita-eabi` folder. Check that its include and lib directories contain `vita2d.h` and `libvita2d.a`. The reference SDK also had libpng and zlib.
2. Clone the repo or unpack the source ZIP. Open PowerShell at the directory containing `main.c`.
3. Set the SDK path to your actual installation directory and build.

```powershell
$env:VITASDK = "C:\vitasdk"
.\build.ps1
```

The installable file is `Polybius-1.0.1-FullTap.vpk` beside the script. Intermediate files go into `build/`. The reference compiler was GCC 15.2.0 with VitaSDK headers a3f08aef and vita-toolchain e0295b43. See [installation](../README.md#installation) for data import.

## Console tests

Use GCC and a fresh scratch directory. Tests write local data. Never run them against your only copy of a save. After importing the game to `private/`, run these commands in PowerShell from the repo root.

```powershell
New-Item -ItemType Directory test-data -ErrorAction Stop
Copy-Item private/poly61.bin test-data/
gcc -O2 -fwrapv -fno-strict-aliasing main.c -lm -o test-data/sim.exe
if ($LASTEXITCODE) { throw "Compilation failed" }
Push-Location test-data
try {
    foreach ($mode in 0..6) {
        ./sim.exe $mode
        if ($LASTEXITCODE) { throw "Failed mode $mode" }
    }
} finally { Pop-Location }
```

Modes 0 through 6 exercise gameplay, Higher Functions, false-off, attract mode, background dispatch, score persistence and a level-clear replay. Mode 4 injects background selections. Mode 6 only supplies controls. The reference run reached level 2 at tick 5,775 with 29,200 points.

## ARM replay

`./build.ps1 -Replay` produces `build/Replay.vpk` for a disposable emulator profile. It shares the retail build's title ID and replaces that app if installed over it. The replay intentionally covers the display in black and writes test logs and raw capture files. Never distribute it as the playable release. See [validation limits](TECHNICAL.md#release-status).
