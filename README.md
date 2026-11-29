# Jagged Alliance 2 PPC Mac Port

This repository is focused on porting the historical Jagged Alliance 2 source
to a native classic PowerPC Macintosh application for Mac OS 9. The target is
built with [Retro68](https://github.com/autc04/Retro68), using InterfaceLib,
QuickDraw, and the classic PowerPC PEF format.

The port compiles the original game sources (a VC6 Win32/DirectX project)
on a Mac OS 9 reimplementation of the Standard Gaming Platform: SDL2 for the
window and input, QuickDraw `CopyBits` for the picture, the Sound Manager
for sound, the File Manager for the game's SLF archives.

**Status (milestone m3.4, 2026-11-29): not a playable game yet.** The
intro films, all menus (options, game settings, credits) and the whole
laptop work like the Windows original: e-mail, the web sites (AIM, MERC,
Bobby Ray, IMP, florist, funeral, insurance), files, history, personnel,
finances, hiring a merc with the video conference and speech. Tactical
combat, the strategic map and save games are not ported yet (docs/plan.md,
phases 4-6); those screens show a notice and return to the main menu.
German first, English later.

## Port Attribution

This port is being implemented with assistance from an AI coding agent. The
AI-generated changes are reviewed and tested in the project environment, but
the port is experimental and is not an official Strategy First or Jagged
Alliance 2 release.

## Source and Data

The historical source is included for educational purposes under the terms of
`SFI Source Code license agreement.txt`.

The original JA2 game data is not included in this repository. Use a legally
owned installation (German data, see below). The build expects the installation
root to contain `Ja2.ini` and `Data/`. Do not commit or redistribute the
copyrighted data archives.

## Set up your own copy

The current builds are **German** and need the **German game data**.
**The GOG version alone is not enough:** GOG sells Jagged Alliance 2 in
English only (store page, installers and language packs: English, checked
2026-11-29). You need one of these:

- the **German retail version** (CD, 1999, plus the official German patches
  if you like; the port reads only `Ja2.ini` and `Data/`), or
- the **GOG version plus the German files** from a German version or a German
  language patch. These archives in `Data/` must be the German ones:
  `GERMAN.SLF` (texts), `BINARYDATA.SLF`, `MERCEDT.SLF`, `NPCDATA.SLF`
  (German texts and merc data), `SPEECH.SLF`, `NPC_SPEECH.SLF` (German
  speech), `BATTLESNDS.SLF`, `Intro.slf` (German battle sounds and intro
  films). The other archives (maps, tile sets, graphics, music) are the
  same in both languages and can stay from GOG.

The game data is copyrighted and is not part of this repository or its
releases. An English build (for the plain GOG data) is planned for phase 9.

You also need a **PowerPC Mac** with Mac OS 8.6–9.2.2 (tested: PowerBook G3
333 MHz, Mac OS 9.2.2), 64 MB RAM or more, a screen larger than 640x480 at
thousands of colours, about 1 GB free disk space (HFS or HFS+). Details:
docs/requirements.md.

Steps:

1. **Get the data.** German CD: copy `Ja2.ini` and the `Data` folder from an
   installed copy. GOG: download the offline installer
   (`setup_jagged_alliance_2_*.exe`), install it on Windows (or under Wine)
   or unpack it with [innoextract](https://constexpr.org/innoextract/)
   (`innoextract --output-dir ja2-gog setup_jagged_alliance_2_*.exe`), then
   replace the eight archives above with the German ones. In the end
   `Data/` holds 23 `.slf` archives (about 930 MB) including `GERMAN.SLF`.
2. **Copy it to the Mac** into one folder, for example
   `Macintosh HD:Games:JA2`: `Ja2.ini` and the complete `Data` folder
   (keep the names; upper/lower case does not matter). Any way works that
   copies plain files: a network share, FTP, a CD-R, or `hcopy` from
   hfsutils into an emulator's disk image.
3. **Get the app** from the [latest release](https://github.com/bertibertig/ja2-ppc/releases/latest):
   `JA2PPC.bin` is a MacBinary file. Open it on the Mac with StuffIt
   Expander (or transfer it with a MacBinary-aware tool) so that it
   becomes the application `JA2PPC`, and put it into the same folder as
   `Ja2.ini` and `Data`. Put the release's `options.cfg` beside it too
   (optional; the defaults are the same).
4. **Memory:** the app asks for 32 MB (Finder: *Get Info > Memory*). Leave
   virtual memory on or off as you like.
5. **Start `JA2PPC`.** The game runs in a 640x480 window; Command-Q quits.
   One-button mouse: Control-click is the right mouse button. For full
   screen set `display_mode=switch` in `options.cfg` (not tested yet).

The German build is only tested with the German archives; the plain
English GOG data is for the English build (phase 9).

The game writes `Ja2.set` (settings) and `Data/Temp` into that folder.
Problems: open an issue with what you did and what you saw (template
*Playtest-Bug*).

## Build it yourself

### Prerequisites

- [Retro68](https://github.com/autc04/Retro68) with the
  `powerpc-apple-macos` target built, CMake 3.10 or later, GNU Make, Ninja
- The SDL2 fork for classic Mac OS: `git submodule update --init --recursive`
  (`retro68/third_party/sdl2macos9`)
- The German game data as above
- For tests: a PowerPC Mac with [macdbg](https://github.com/bertibertig/macppc-debug-interface)'s
  MacDbgAgent, and/or QEMU (`qemu-system-ppc`) with a Mac OS 9.2.2 disk image

Machine-specific paths are kept out of the repository. Copy
`local.env.example` to `local.env` (git-ignored) and set the Retro68
toolchain root, the JA2 data directory, the emulator directory and the
macdbg checkout there; the scripts in `tools/` read it automatically. Run
`. tools/local-env.sh` in your shell to load them for manual commands.

### Builds

```bash
tools/build-german-debug.sh        # retro68/build-german-debug: debug log, macdbg channel
```

By hand (release: no debug log):

```bash
cmake -S retro68 -B retro68/build-german-release -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$RETRO68_TOOLCHAIN/powerpc-apple-macos/cmake/retroppc.toolchain.cmake \
  -DJA2_DATA_DIR="$JA2_DATA_DIR" -DJA2_LANGUAGE=german -DJA2_DEBUG_BUILD=OFF
cmake --build retro68/build-german-release
```

Options: `JA2_LANGUAGE=english|german`, `JA2_DEBUG_BUILD` (writes
`JA2PPC-Debug.log` beside the app), `JA2_PROFILE` (frame profiler,
`JA2PROF.csv`), `JA2_MACDBG_DIR` (macdbg client: live log, checkpoints,
variables, remote commands; GPL-3, so only for local builds, never for
distributed binaries), `JA2_MACDBG_PROFILE`. Each build creates
`JA2PPC.bin` (MacBinary), `JA2PPC.APPL`, `JA2PPC.dsk` and, with
`JA2_DATA_DIR`, a `JA2PPC Bundle/` with the data for local tests.

## Testing

| Level | Command | Where |
|---|---|---|
| Regression | `tools/regress.sh [--emu]` | 32-bit Linux host build running the autotest scripts (`tests/regress.txt`); `--emu` also in the QEMU VM |
| Emulator | `tools/os9-emu.sh agent-start`, then `tools/machw.py --target qemu-os9 autotest tests/autotest/<x>.txt` | Mac OS 9.2.2 in QEMU with MacDbgAgent; every macdbg tool works there |
| Hardware | `tools/machw.py autotest tests/autotest/<x>.txt` | the real PowerBook G3 through macdbg (MAC_HARDWARE.md) |
| Windows original | `tools/winref.sh start`, `tools/winref.sh run tests/autotest/<x>.txt` | GOG `ja2.exe` under Wine on a private X display |
| Playtest | `tools/playtest.sh`, `tools/playtest.sh report` | by hand in the QEMU VM, input recorded and replayable (docs/playtest.md) |

Autotest scripts (`tests/autotest/`, commands in `retro68/ja2_autotest.c`)
run unchanged in all of them. Compare screens with
`tools/compare_screens.py`. Performance: `ja2-profile` skill, only on real
hardware. Git hook against committing game data:
`git config core.hooksPath tools/hooks`.

## Documentation

`docs/` — plan and milestones, findings, todo, requirements, playtests;
`AGENTS.md` — porting rules and the platform layer; `MAC_HARDWARE.md` —
the PowerBook and macdbg setup.
