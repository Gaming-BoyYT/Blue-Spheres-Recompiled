# BLUE SPHERES RECOMPILED

[Play instructions, features and platform notes](README.md)

## Sonic & Knuckles · 68000 disassembly

The primary target is static analysis of the supplied World cartridge. The earlier experimental native implementation lives under prototype/ and is excluded from the default build. Its approximations are unsuitable as a source of truth.

## Private build workspace

Run builds in a private working copy. Keep your toolchains and generated files in its build directory, and your own inputs in its test roms and reference roms directories. The test harness uses the filenames listed in native/test.cpp and prototype/src/main.cpp. Place the supplied controller sheet in build/buttons.png before building. The pre-insertion art generator reads the standalone World ROM during compilation.

For an existing private workspace, refresh its source files from this directory with the following commands. Only use a destination reserved for builds, since these commands replace matching source files.

```sh
work="../Blue Spheres Local"
mkdir -p "$work"
cp -R Makefile branding.mk assets native prototype ports tools "$work/"
cd "$work"
```

## Reproduce

From this directory, use Python 3 with Capstone 5.0.6 as development tooling. The installed local copy lives under build/tools. For a fresh environment use a virtual environment or install the wheel locally.

```sh
python3 -m pip install --only-binary=:all: --target build/tools capstone==5.0.6
make
make verify
```

The tool accepts a raw image or single-member ZIP via `make ROM="path"`. It verifies SHA-256 on the first 2 MiB before decoding. No target instructions are executed. Keep all generated listings private alongside the supplied inputs.

## Reading the output

- Cartridge code (`build/disasm/sonic-knuckles.lst`) contains reached instructions with addresses, original bytes, mnemonics and operands.
- Blue Spheres (`build/disasm/blue-spheres.lst`) selects boot, special-stage and title/results ranges. Shared functions outside these ranges remain in the cartridge listing.
- Tables (`build/disasm/tables.lst`) identifies serials, modes, transforms, handlers and compressed data pointers.
- References (`build/disasm/edges.tsv`) records source, destination and transfer type. Unresolved (`build/disasm/unresolved.tsv`) records remaining indirect transfers encountered. Unreached code is outside that count.

## Trace through the World ROM

1. Reset vector points to $206. At $344 the mapper register at $A130F1 is cleared. System and serial comparisons read $200100 and $200180. The four 14-byte exclusions at $3C0 redirect Sonic 2 revisions 00–02 and Sonic 3. Sonic 2 enables the extra ROM window and jumps to $300000. Sonic 3 branches to $494.
2. $418 selects mode $2C. The dispatcher at $4B6 uses the table at $4C6 to reach $4C97E. $4CCA6 compares 13-byte prefixes. The supplied Sonic 1 matches the first entry. $4CCDC selects campaign mode and initializes level zero with quadrants 0,1,2,3. The loop counter allows four attempts even though only two printable serials precede the next routine.
3. $4CD18–$4CE6D is the other-cartridge path. It packs serial digits, month, title parity, year, a field from $2001A4, the $200114 comparison and saved system flag into a 27-bit level n. Quadrants use n mod 128, (3n+1) mod 127, (5n+2) mod 126 and (7n+3) mod 125.
4. Mode $34 enters $81C6. $86C8 loads the second layout pointer at $1E407C. $8716 reads ring and difficulty metadata and copies transformed 16 by 16 quadrants into the 32 by 32 grid. The transform table starts at $87BA.
5. Player initialization at $8FAA installs $903E. Follow $9580 for motion and $972E for cell tests. Delayed collision dispatch at $9DF2 uses $9DFC. Blue contact reaches $9E34, then $9EBC and $9F44 for ring conversion and loop detection. Results use mode $30 at $4DA7E.

## Evidence and limits

The supplied combined image was separately compared byte for byte to the concatenated inputs. The second cartridge begins at $200000. The verify target compares the two independently generated base listings, checks six references and checks uninterrupted original-byte coverage of five routines. This tests extraction and traversal. It does not independently validate instruction semantics or reassemble the cartridge.

Traversal starts from vectors, game modes and selected known routines. It follows direct branches and calls, specific dispatch tables and likely object callbacks. The register and slot patterns are heuristics. Labels and boundaries require further review. This is a partial listing, with no claim of full code/data separation, byte-matching assembly, Z80 analysis or native gameplay equivalence.

[Sonic Retro's disassembly](https://github.com/sonicretro/skdisasm/blob/master/sonic3k.asm) informed labels and entry points. [Plutiedev](https://www.plutiedev.com/lockon) describes lock-on mapping. [Sonic 3 A.I.R.](https://github.com/Eukaryot/sonic3air) is a separate engine project. The listings here are generated directly from the user-supplied cartridge.

## Independent decoding and byte comparison

Run `make crosscheck`. This includes verify, then GNU objdump independently decodes each of the 166 contiguous spans selected by the first pass. The comparison checks instruction addresses and lengths across 13,248 instructions. Both tools use the same span starts. Agreement does not prove every entry point is valid.

The GNU tools are available locally under build/gnu/usr. To reproduce elsewhere, provide m68k-linux-gnu-objdump, m68k-linux-gnu-as and m68k-linux-gnu-objcopy on PATH. The local tools came from the [Debian binutils archive](https://deb.debian.org/debian/pool/main/b/binutils/) with these package SHA-256 values.

- binutils-m68k-linux-gnu_2.40-2_amd64.deb `392c64d70047efc5cb4b60235100983a5ff29e9c0425998f1e39856430765d23`
- libbinutils_2.40-2_amd64.deb `fcf55b99e5f8a78f3c8ce9b6957f1024f394cf20c196b100d308a57e43547710`

The second pass writes GNU assembly in build/disasm. It restores explicit operand widths, byte immediate padding and PC-relative references, assembles with -m68000 and compares the .text bytes to the supplied cartridge. The ten matching segments cover 1,844 bytes. External calls and data references retain their original relative distances or absolute addresses. These fragments depend on their original memory layout and are regenerated on each run.

| Start | Local assembly | Bytes |
|---|---|---:|
| $0384 | Exclusions (`build/disasm/CheckLockOnSerial.s`) | 60 |
| $0418 | Startup (`build/disasm/BlueSpheresStartup.s`) | 34 |
| $86C8 | Layout loader (`build/disasm/LoadBlueSpheresChunks.s`) | 242 |
| $9580 | Movement (`build/disasm/MovePlayer.s`) | 430 |
| $972E | Cell collision (`build/disasm/CollideCell.s`) | 386 |
| $9E04 | Ring contact (`build/disasm/TouchRing.s`) | 42 |
| $9E34 | Sphere contact (`build/disasm/TouchBlueSphere.s`) | 84 |
| $9EBC | Ring conversion (`build/disasm/SphereToRings.s`) | 136 |
| $4CCA6 | Campaign test (`build/disasm/CheckCampaignSerial.s`) | 88 |
| $4CD18 | Level selection (`build/disasm/CartridgeLevel.s`) | 342 |

## Native Linux x86-64 test build

Run `./build/blue-spheres-test` from this workspace. Keep the ROMs separate. After a successful selection, the game restores the last verified standalone ROM on launch and opens NO WAY. Linux and Windows remember the absolute file path. Android stores a validated 2 MiB copy in private app storage to survive temporary document permissions. A missing or invalid selection returns to INSERT A ROM. The builds include the pre-insertion artwork.

1. Press **Enter** at INSERT A ROM! or **R** on any title screen to pick standalone Sonic & Knuckles (World). The full ROM hash must match, including when unpacked from ZIP. Combined ROMs are rejected.
2. At NO WAY! hold **A + S + D** together. On SDL controllers hold **A + B + X** or **A + B + Y**.
3. At GET BLUE SPHERES! press **Enter** to launch or press **Down** once and Enter for **CHOOSE A GAME** (PC file picker). You can also click that row. Press **Down** twice for Settings or three times to edit a code. Type 12 digits or use Left/Right to move and Up/Down to edit. Enter checks the code and returns to Start. Enter again launches. The level 1 code is `3659 8960 3263`.
4. Press **Up** to run, Left/Right to turn, Space to jump and Esc to pause. Esc resumes. Select Resume or Quit with Up/Down and Enter or click either action. Quit and failed attempts fade back to the selected stage on the title screen.

Press **F** on the title to pick a PC file. SHA-256 selects a single stage through the existing stage loader. The input is read as data only. Left and right shoulder buttons open the ROM and PC pickers respectively. Right-click opens the shortcuts menu. F2 opens settings and F11 toggles fullscreen.

To rebuild with the local analysis tools installed, use `make -j4 linux-test`. The first build generates ignored `build/tails.inc` using `tools/tails.py` and the supplied Sonic 3 USA ZIP in Downloads. Override the build input with `TAILS_ROM="/path/to/your.zip"`. The extractor validates the image and copies only the tiles, mappings and pattern load cues used by the 11 body and 14 tail frames. Keep the generated data and linked test build private. Arch dependencies include gcc, make, pkgconf, qt6-base, libarchive, sdl2-compat, and the development tools above. The executable uses Qt, libarchive and SDL at runtime. Python and cross-binutils are only used during development.

**F10** toggles the saved widescreen extension and original 4:3 presentation. The title screens and results follow the same toggle. The native stage uses a 320×224 image corrected to 4:3. Widescreen adds up to 192 pixels per side to fit the window, keeping the same player and HUD coordinates. The extra sky comes from the original 64-column background. The extra floor uses a cached projection fitted to the ROM planes. The sides use ROM sprite positions with estimated scales where the original game culls sprites. Minor seams and sprite popping remain possible. F10 restores the unextended view.

### What the test build uses

- tools/lift.py translates the byte-checked MovePlayer and CollideCell assembly into C++ control flow. Native host hooks cover sound requests, sine lookup, and collision responses. The ring search follows $9F44 and $9EBC and reads the direction tables at $A0CA. The prototype movement, flood fill and gameplay renderer are excluded from this target.
- native/graphics.cpp reads Nemesis art, Enigma planes, Kosinski projection records, tile attributes, palettes and sprite mappings from the verified player ROM at runtime. It ports the plane updates, palette rotation, projection, start banner and counters to a software surface. The adjusted side pixels are only used in widescreen.
- tools/driver.cpp and native/sound.cpp follow the two Kosinski uploads at $12CE and the parameter copy from $1348. SegaGenesisRecomp generates native C for the Z80 driver at build time. Untranslated addresses stop audio and log the PC. There is no interpreter fallback. The game loads the driver's working image and reads sound banks from the supplied ROM. YMFM and Sega PSG synthesize the register writes. Audio settings affect the mixed stereo output.
- native/title.cpp decodes the title art, animations and font from the ROM and ports the code routines at $4D36A and $4D488. native/menu.h handles navigation. The title track continues through ROM insertion. The PAUSED text uses custom lettering with stage glove sprites and adapted menu glyphs. White fades port Pal_AddColor2 and Pal_DecColor2 to RGB pixels. Settings reuse the results background and ROM fonts. Left and Right cycle the saved player selection. Sonic and Knuckles use standalone ROM stage art. The local build embeds only the referenced Tails special-stage graphics and mapping tables from the supplied Sonic 3 USA image. The game requires only Sonic & Knuckles at runtime. In duo mode Tails follows visually with shared controls and collision. The results pose still uses Sonic. The results screen uses the palette at $4DE08, Sonic animation $13 and the orbit routine at $4E074. A normal clear waits for input. A perfect clear shows PERFECT after five seconds and exits after another five seconds or on input. Both return to NO WAY. The separate perfect-clear difficulty sequence is incomplete. Native ports of the stage loader, header handling, jumps, ring path and graphics still need frame-by-frame checks against hardware. Collision responses are processed immediately. Exact title timing, transitions, full results logic, sound timing and separate volume controls remain incomplete. This is a local test build.

### Rebuilding the audio dependencies

The local copies are staged under build/ and kept out of Git. To recreate these directories, unpack the following source archives there, renaming their top-level directories as indicated. Commit identifiers come from the downloaded ZIP metadata.

| Source | Directory under build/ |
|---|---|
| [SegaGenesisRecomp](https://github.com/mstan/segagenesisrecomp/tree/2a294bcb7f1b5a940db6bb5093c365cf28dd4bae) including bundled YMFM | segagenesisrecomp-master |
| [Z80 core](https://github.com/mstan/z80-recomp-core/tree/90d6eb4c5cea95d3f131d026a955237fd6f56177) | z80-recomp-core-HEAD |
| [PSG core](https://github.com/mstan/sega-psg-core/tree/f67d01d01e11f3309e70654370526ae5fd1d6687) | sega-psg-core-HEAD |

Review the upstream license files before distribution, especially the PolyForm Noncommercial terms. Keep the ROMs, generated driver files, extracted data and screenshots local.

The smoke test compares the 288×224 interior pixel-for-pixel for 196 frames including three turns. It also checks that sprites cross both edges of the original viewport. An independent worker buffers audio while the UI renders. Tests measure register activity and amplitude for 600 frames each of title and gameplay audio and check the dummy audio queue during a 300 ms UI stall. No physical display, gamepad, or speaker test is implied.

## Windows and Android local test builds

Both packages require the standalone Sonic & Knuckles (World) image. They include the previously extracted Tails frames. Keep these test packages private.

- Extract all of `build/BLUE SPHERES RECOMPILED.zip` and run BLUE SPHERES RECOMPILED.exe. The Windows x64 build includes Qt, SDL and archive runtime DLLs. Use Enter to select the ROM, then hold A+S+D.
- `build/BLUE SPHERES RECOMPILED.apk` is a locally test-signed landscape build for ARM64 Android 9 or later with 4 KiB pages. Tap INSERT A ROM to open the Android document picker, then tap NO WAY to unlock. Tap Start, Choose a Game, Settings or the code line. Tap the left or right half of a setting to change it. Press Up to run, Left or Right to turn and the round button to jump. Tap the pause icon or use Android Back. Use touch on this build. The desktop SDL gamepad backend is excluded on Android.

The cross-build scripts use the staged toolchains in build/cross and generated Linux build inputs. Run `make linux-test` first. Windows uses Arch MinGW GCC 16.2, MSYS2 UCRT64 Qt 6.12.1, SDL2-compat, SDL3 and libarchive. Run `bash ports/compile.sh windows` then `(cd build/cross && python3 ../../ports/windows.py)`. Android uses NDK r27c, Qt 6.6.3 android_arm64_v8a, OpenJDK 17, SDK platform 35 and build tools 35. Place the supplied Jammin touch sheet in `build/buttons.png` and run `bash tools/mobile-art.sh` after the Linux smoke test to prepare and verify the insert art and icon. Run `bash ports/compile.sh android` then `bash ports/apk.sh`. The test key stays under build/cross/apk. These are local development scripts and do not provision a fresh host.

## Browser build and packaging

The staged WebAssembly toolchain uses Qt 6.6.3 wasm_singlethread under build/webtools/6.6.3 and Emscripten 3.1.37 under build/webtools/install. Point build/webtools/.emscripten at LLVM, Binaryen and Node. With generated mobile art, Tails, sound and lifted sources available, run `bash ports/web/build.sh`. The entry point is build/site/index.html. The web build uses the Qt event loop and Web Audio, with keyboard and touch input. The custom file reader streams 1 MiB chunks.

After building all platforms, run `python3 ports/release.py` to stage four archives and checksums in build/release. Do not publish the entire build tree. It contains test data, local signing keys and toolchains.
