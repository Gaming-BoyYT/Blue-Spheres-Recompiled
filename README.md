# BLUE SPHERES RECOMPILED

A vibe-coded port of Blue Spheres for Linux, Windows, Android and Web. Lock on any game or file for a custom level, enter stage codes, play in widescreen and choose Sonic, Tails, Knuckles or Sonic & Tails. Requires Sonic & Knuckles. Made with AI for fun. If vibe coding isn’t your thing, that’s okay!

## Play

1. Supply your standalone Sonic & Knuckles (World) ROM or a single-ROM ZIP. A combined lock-on dump cannot be used as the base. The game remembers the last valid selection. The web version stores a copy in this site's browser storage. Clear site data to forget it.
2. Hold A + S + D on NO WAY or tap the screen. Start plays the current level. Choose a Game lets you select another game, a photo, an executable, an archive or another file. Files are read locally as data and never launched.
3. Up starts running. Left and Right turn, Space jumps and Esc pauses. Touch players can use the D-pad, jump and pause buttons. F10 switches between widescreen and 4:3.

Custom lock-on uses the first eight bytes of SHA-256 as a big-endian number modulo 128,016,000 to select a stage. Identical bytes give the same stage even after renaming. Different files can land on the same stage. Original Genesis cartridge-specific lock-on is separate research and isn't exposed by this picker.

## Builds

- **Linux x64** — Extract and run BLUE SPHERES RECOMPILED. Built on Arch with Qt 6 Widgets, SDL2 and libarchive.
- **Windows x64** — Extract the whole ZIP before running the EXE. Keep the DLLs and platforms folder beside it.
- **Android ARM64** — Test-signed APK for Android 9 or newer on 4 KiB page devices. An earlier build triggered an unresolved antivirus warning. Keep device protections enabled.
- **Web** — Serve the contents of the Web ZIP over HTTPS or localhost. For GitHub Pages, put the five files together with index.html at the publishing root. Use a trusted origin since scripts on the same origin share access to browser storage. Browser sound starts after interaction.

No complete ROM is included. These test builds contain extracted title and special-stage art, a contributed touch sheet credited to Jammin, and translated game and sound-driver code. Review redistribution permissions and third-party license requirements before public release.

## Development

See [build instructions and technical notes](DEVELOPMENT.md). Keep the private build workspace separate from this source directory.
