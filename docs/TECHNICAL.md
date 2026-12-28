# Runtime and compatibility

## Release status

The stable 1.0.1 package uses the Build 4 ARM executable with the FullTap LiveArea. The same executable logs its internal build number, 4. Vita package 01.08 updates the earlier builds. The game reports version 6.1.

- **Host** - The stock archive imported successfully. All seven command-line modes passed, including a controls-only run to level 2 at tick 5,775 with 29,200 points. Rotation tests covered new and old preferences, mode changes, persistence and Diagnostics saves.
- **Package** - A clean build matched every file inside the selected VPK byte for byte. The release asset is the original FullTap VPK.
- **Emulator** - Earlier Vita3K tests verified boot and replay scenes, including the ship and enemies after switching to triangle-based strokes. The ad0 LiveArea launch path has not been verified in Vita3K.
- **Hardware** - During development the maintainer observed 60 FPS on a physical Vita after optimizations. A sustained frame rate in all scenes, FullTap launch behavior, suspend and audio recovery, and late-game accuracy remain unconfirmed.
- **Reference** - A Windows boot capture and static analysis inform this port. The control replay is not an identical-input comparison with Windows.

### Known differences


1. The replay is evidence for early gameplay and a level transition. There is no identical-input Windows playthrough or certified equivalence for movement, enemy collisions, scoring, timers, menu behavior, late game, rare events or all secrets.
2. Objects use CPU transforms and hardware-accelerated vita2d/GXM draws. Projected triangles and lines use a painter's sort. Full retained-mode depth, limb pivots, material flags, light behavior, blending, texture filtering, UV wrapping and near-plane clipping are incomplete. Some setup opcodes are ignored. Object visibility uses approximate bounds. These can affect shot lifetime and game logic. Some dense scenes may exhaust the temporary vertex pool and skip draws.

3. The 960 x 544 renderer draws unique mesh edges as 1.25-pixel strips made of triangles. This avoids the missing native lines seen on hardware. Timing uses a fixed update clock with limited catch-up. Flash intensity, subliminal timing and audio envelopes may differ.
4. Analog directions are digitalized. The original keymapper exposes more PC keys than the handheld can enter. After a long interruption the app returns to the warning screen.
5. The 528 x 128 launch image uses an ad0 liveitem targeting psla:eboot. If a tap fails before launch, report the Vita model and firmware even if no runtime log exists.

[Report a problem](SUPPORT.md) | [Build and test](BUILD.md)

## Scope and evidence


This is a native ARM interpreter specialized for the program shipped in POLYBIUS_v6-1.zip. It is an experimental homebrew port. No original BASIC source tree was available. Public searches for Rogue Synapse, Sinnesloschen, Polybius 5/6 and DarkBASIC Classic did not yield a verifiable source release or an earlier source tree suitable for a direct port. The included manual calls the game 6-0 and references an older 5-0 directory. The executable filename and supplied package identify 6-1. The build deliberately preserves the program's own version strings.

Reference links include the [distribution page](https://www.indiexpo.net/en/games/polybius), the [DarkBASIC Classic discussion](https://forum.thegamecreators.com/thread/229494) and [DDrawCompat configuration](https://github.com/narzoul/DDrawCompat/wiki/Configuration). Behavioral details below come from the original archive, the disassembly and local tests.

| Input | SHA-256 |
|---|---|
| ZIP | FD38897264ED6ED5B8C5FA9350DB994293131BB1535070248AA71F1206BD22BE |
| EXE | E446E0A756C41D0BDBF35263A661CB1DE4E5F878FDEB7401A8CB0E74F614B13E |
| Imported BIN | 1EFACE19A28937E0823A34A8CB56B91FB8AC85EB55D2C16DB441156743C90DCA |

## Binary analysis

GNU objdump identified a 32-bit i386 PE. The README, Direct3D retained-mode imports, embedded _exefile.dat and runtime interpreter identify the DarkBASIC Classic family. The precise compiler revision is unknown. Imports include DPLAYX, DDRAW, DINPUT, d3drm, d3dxof, WINMM, MSACM32, WININET, OLE and Win32 system libraries. A d3drm DLL is included. The separate display mode tool is unnecessary on Vita.

The executable overlay begins at 0x17F000. Each entry has a little-endian 32-bit name length including terminator, name bytes, 32-bit byte count and payload. The importer reads records in memory and never writes the embedded absolute paths. There are 85 uncompressed 24-bit BMP images, 48 3DS files and 65 WAV files. The converter reads 3DS object, vertex, face and UV chunks. PCM is preserved or widened to signed 16 bits. Three mono Microsoft ADPCM files are decoded using their supplied coefficients. Eleven external DAT files hold arrays, controls and scores. Numeric arrays are little-endian 32-bit values with the first dimension varying fastest. String arrays use CRLF lines with empty elements.

The compiled program is 387,668 bytes. Word offsets 1024, 1362, 1406 and 3597 start the integer constants, float constants, strings and instruction stream. The parallel source-line table starts at word 50257. There are 46,659 non-terminal words and 13,834 instructions. These line numbers do not recover comments or original identifiers. The importer emits a private symbolic listing with instruction offset, line, numeric opcode and operands. I/F/S are persistent integer, float and string slots. Lowercase a/b/c are temporary slots. Branch addresses subtract 37000.

The x86 dispatcher at 0x452E30 uses the table at 0x456459 for opcodes 1–675. The FOR handler at 0x441480 increments before its inclusive end test. The decoder was checked against this and the paired negative-step loops. At 0x4477B0 and 0x447B50, instructions 331 and 341 use cosine and sine respectively. The conversion constant at 0x520820 is **0.01745**, retained for simulation. The renderer uses ordinary degree conversion. Handler 390 at 0x447AA0 calls 0x4EBCD1, then takes a signed division remainder. The recovered 32-bit state starts at 1, multiplies by 214013 and adds 2531011. Bits 16–30 modulo bound plus one give RND. Random-call ordering can still diverge through timing, sound status or rendering queries.

## Game behavior by program offset

- **1640–2944** runs the play loop. The angle changes by two degrees per digital step. Forward and back change radius by three points clamped to 50–100. Horizontal radius scales from 155, vertical from 115 or 155 in rotating-screen mode. In that mode the camera roll follows the angle minus 90. Paralysis gates input via I86.
- **2946–3265** gates firing at ten updates and tracks one shot, object 31. Inward shots step 15 units toward the center. Outward shots step 20. Position tests use the interpreted arithmetic and object coordinates.
- **3266–6455** updates 30 slots. Reset at 6151 copies four fields from the current pattern bank. Slots 1–25 and 26–30 use different projectile paths. At 4620 a squared-distance sum followed by a square root is tested against 7. The damage routines at 6267 and 6373 subtract 20 and 6. A negative shield triggers the loss path. The program decrements the ship counter and tests for a negative value.
- **7286–8508** controls numbered shapes. A hit requires distance below 8 and radius above 20. Catching one adds 20 shield up to the configured maximum and reverses the number sequence. Divisor, digit and square-root cases execute as separate compiled branches. A normal divisor pays ten times the polygon number internally. A square root pays 100 times that number and sets the base to the root. Matching the tens digit subtracts ten times the digit. An invalid hit increments the base, capped at 99. High-score comparison multiplies the internal score by 100.
- **17192–18761** handles level change, a 100-object transition, a fresh target of 10 plus RND(88), and five rotating pattern banks. The 20-entry background order wraps. I61/I62/I71 begin at 20/50/1000 for level one, 20/30/500 for level two, 30/20/50 for three, 30/20/10 for four and 30/10/5 for five. In-level changes occur at ages 1300, 1600, 2000 and 2500. The firing test at 4237 uses I71 as the random bound.
- **19147–21574** implements game over, vector-style text from alphabetfin.dat, initials, ranking and file updates. Attract dispatch starts at 21575. Diagnostics starts at 29923, code entry at 36282, higher functions at 36903 and false-off at 45312. The logo sequence at 21912 tests up, down, left, right, fire before calling 46375. The port executes the embedded sequence; no replacement menu logic was supplied for it.

## Effects and sound

The background dispatcher at 15282 selects coded routines through 17055. These modify object transforms, material colors, UV offsets, visibility, lighting and backdrop. The strobe path at 17056 changes lighting and backdrop RGB. The optional Vita reduction suppresses object 500, fixes the clear color to black, suppresses ambient tint changes and attenuates rendered colors. Fast motion, changing textures and text flicker remain.

The low-contrast textures are original bitmaps. In numerical order they read “obey”, “stay asleep”, “consume”, “conform”, “submit”, “do not question authority”, “no imagination”, “work 8 hours play 8 hours sleep 8 hours”, “games corrupt”, “be normal”, “no ideas”, “surrender”, “cooperate”, “honor apathy”, “reward indifference”, “no thought” and “obey authority”. Routine 15740 decrements a counter and, when eligible, tests RND(50) for zero. A hit selects 401 plus RND(16), shows object 500 and resets the counter to 50. Other calls hide it. This is one dispatch interval, subject to surrounding branches. The visible toggle writes I38. No direct read of I38 was found in this trigger, so its effect should not be assumed from the manual alone.

Audio IDs are bound by the program at 18762. Sound 1 is player fire, 2 shield hit, 3 ship explosion, 17/18 base changes, 19/20 level cues, 50 heartbeat and 551–562 the entrainment set. Instructions 3003, 3004 and 3007 play, stop and loop. The original volume path at 0x45D640 multiplies by 2.55. Vita software mixing uses stereo 48 kHz, interpolation, headroom and saturation. It can clip with overlapping voices. Loop boundaries, volume and pitch are not proven sample accurate.
