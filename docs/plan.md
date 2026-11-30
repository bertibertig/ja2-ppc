# Plan

## Goal

Jagged Alliance 2 as a native PowerPC application for Mac OS 8.6–9.2.2
that plays exactly like the Windows game. German first, English second.
Reference build: GOG `ja2.exe` 1.12.1 (German), driven under Wine with the
`winref` skill.

Hardware: docs/requirements.md (minimum PowerPC 604/120, 64 MB, 800x600 at
thousands of colors; confirmed by measurement in Phase 8). Acceptance
machine: PowerBook G3 Lombard (333 MHz, Mac OS 9.2.2) through macdbg
(project `ja2`). Emulators (QEMU 9.2.2, DingusPPC 8.6) only for smoke tests
when no real Mac is available, and for 8.6 before releases.

## Architecture (decided 2026-10-28, "Variante B")

The original sources (`../ja2-master`, ~270k lines) are compiled on a Mac
reimplementation of the Standard Gaming Platform (SGP):

- Original files are copied to their mapped paths (`ja2/Build/X` →
  `retro68/X`) and changed only behind `#ifdef JA2_PPC`. All original
  headers are copied, so no compile reads `ja2-master`, which is never
  edited.
- Windows interfaces the original uses are emulated below it instead of
  rewriting the callers: Win32 files/messages/hooks/timers
  (`sgp_win32*.c`), DirectDraw (`sgp_ddraw.c`), Miles Sound System
  (`sgp_mss.c`), Smacker SDK (`sgp_smack.c`), MSVC wide-string runtime
  (`sgp_wchar.c`). SDL2 (sdl2macos9 fork) appears only in `sgp_sdl.c`.
- Every little-endian on-disk format is byte-swapped at its load/save
  site. The x86 assembly (blitters) is ported to C that follows the
  assembly's control flow, quirks included.
- Modules not ported yet are logged stand-ins in
  `retro68/ja2_ppc_unported.c`, grouped by original file.

Details: `../AGENTS.md`, "Port Architecture".

## What the newer PPC ports give back (2026-11-29)

RA2 PPC, Siedler 4 PPC, Thief PPC and Mana PPC took their platform layer
from this port's SGP. They reconstruct binaries instead of compiling
sources, so their game layers do not apply. Their platform layers have
since been measured and fixed on the same PowerBook. These parts come back
to JA2 as milestone m3.4, before the rest of Phase 3 (owner's decision
2026-11-29):

| Part | Source | Why |
|---|---|---|
| Yield control: SDL patches `0002-fullscreen-dirty-rects`, `0003-yield-ticks`, `yield_ticks` in options.cfg, yield during long loads | RA2/S4 `patches/sdl2macos9`, RA2 `sdl.c` | S4: every WaitNextEvent gave other processes 140–270 ms; p95 frame 430 → 80 ms. RA2: the Mac looked frozen to macdbg during loads |
| `HoldMemory` for code and data that run at interrupt time (Sound Manager callbacks, the Time Manager timer) | RA2 `dsound.cpp` | A page fault at interrupt time while the File Manager is busy hangs the Mac (VM is on on the PowerBook) |
| Read-only opens (`fsRdPerm`), file probe cache (open once, directory listing, cache of missing names) | RA2 `win32_file.c` | Retro68 `open` asks for read/write, so a second open fails; RA2's opens in a load fell from 2.0 s to 0.09 s (JA2: ~4,100 opens before the main menu) |
| Pooled allocator under MemMan | RA2 `mac_alloc.cpp` | RA2 map load 110 → 14 s; JA2's tactical maps (Phase 4) allocate in the same way |
| One-copy present (CopyBits from the frame buffer), optional full screen through the Display Manager | RA2/S4 `sdl.c` | S4 at 1024x768: 47.6 ms through SDL, 22.1 ms with one CopyBits |
| Autotest commands (`wait_log`, drags, `pointer`, `tick`, `file`, `expect_exit`, `record_input`), `machw.py --put`, `host_run.sh --asan` | RA2 | RA2 found its random G3 crash with ASan; recorded input turns playtests into scripts |
| `tools/playtest.sh`, `tools/regress.sh`, GitHub playtest-bug template, pre-commit hook against game data | S4, RA2 | Same three test levels as the other ports |

Not taken: Bink, Indeo, GDI text, Win32 dialogs, registry, COM, logic
trace (JA2 compiles the original, so there is no reconstruction to trace).
JA2 is the only port with a Smacker decoder and IMA ADPCM in its Miles
layer; nothing to take there.

## Rendering: SDL2, software, one CopyBits (decision 2026-11-29)

The original renders only in 2D and only through DirectDraw 2. It runs
in exclusive full screen at 640x480x16 with a flip chain (two
`DDSCAPS_VIDEOMEMORY` requests, eleven `DDSCAPS_SYSTEMMEMORY` off-screen
surfaces) and draws every sprite with its own x86 blitters into locked
surfaces. There is no Direct3D in the source. So, unlike Siedler 4 (D3D7
landscape → RAVE in the port), **JA2 has no hardware renderer to port**,
and a 3D API would not help:

- RAVE/OpenGL: no 3D to map. Using RAVE as a 2D compositor would mean
  reading the picture back (S4 measured ~13 MB/s, 62 ms per picture on
  the Rage LT Pro) or uploading every changed sprite as a texture: slower
  than the CPU path.
- DrawSprocket: page flipping in VRAM, but the blitters would then write
  across the bus pixel by pixel, which is the slow direction on the
  PowerBook (S4: CPU writes into VRAM lose to CopyBits). Kept disabled
  (AGENTS.md).
- The one hardware-accelerated 2D operation the Mac offers is CopyBits
  from main memory to the screen, which the ATI driver accelerates. The
  plan keeps all surfaces in main memory, as now, and presents the changed
  rectangles with **one CopyBits each**, straight from the RGB555 frame
  buffer (RA2/S4 `direct_present=copybits`). The SDL blit into the window
  buffer goes away.
- SDL2 stays for the window, events, input and as the fallback present
  path, the same as in every other port. Replacing it would gain nothing:
  the present step already bypasses it.
- Full screen as on Windows: optional `display_mode=switch` (Display
  Manager to 640x480 where the screen offers it, menu bar hidden), as in
  RA2. It is measured against the window on the PowerBook (its LCD scales
  640x480) and decided in Phase 8. The window at 640x480 stays the default
  and is the minimum target's mode.

## Phases

Order (decided 2026-10-29): Phase 7 (sound) is done right after the laptop
work of Phase 3, before Phase 4. Order (decided 2026-11-29): the platform
update m3.4 comes before the rest of Phase 3. The numbers stay as they are,
since findings and code comments refer to them.

| Phase | Content | Exit criterion | Status |
|---|---|---|---|
| 0 | Toolchain (Retro68 GCC 16.1), SDL fork patches, autotest, profiler, emulators, Windows reference | A build runs scripted on the PowerBook, profile CSV and screenshots come back; winref reaches the German main menu | done (m0) |
| 1 | SGP core (files, SLF, containers, random, timer, debug) and video (STCI/PCX/TGA, video objects/surfaces, software DirectDraw, 2D blitters); Smacker intro | SGP self-test and intro movies at ≥14 fps on the PowerBook | done (m1.1, m1.2) |
| 2 | Original game loop and screens: splash, main menu, credits, options, game options, message boxes, fades, intro movies; platform layer for input, timers, sound, movies | `phase2-menus.txt` passes on the PowerBook; every menu screen matches winref except explained differences | done (m2.1) |
| 3 | Laptop: the 57 `Laptop/*.c` files plus what they need from strategic (profiles, clock, events); platform update from the newer ports (m3.4) | All sites, e-mails, IMP, hiring and time passing in the laptop on the PowerBook match winref; a hired merc arrives (event fires) | done (m3.1–m3.6, 2026-11-30); map screen time and broken link with Phase 5 |
| 4 | Tactical: TileEngine (world/map loading, tilesets, render world, lighting), Tactical (soldiers, animations, items, interface), TacticalAI; Z-buffer and remaining blitters; ambience and battle sounds | Omerta (A9), the start sector, loads and shows identical to winref on the PowerBook; mercs walk and shoot; one turn-based fight against the AI | done on QEMU and the host (m4.1–m4.4, 2026-11-30): Omerta 100 % against winref, Gus walks and shoots, the AI's turn; **PowerBook acceptance open** |
| 5 | Strategic: map screen, game clock, events, towns, militia, auto-resolve, quests, meanwhile scenes | From the laptop to the map screen, travel, a town taken, Queen meanwhile scene; scripted on the PowerBook | open |
| 6 | Save games (all structs swapped; files compatible with Windows saves), load screen | A Windows save loads on the Mac and vice versa; laptop `.dat` files and `IMP.dat` swapped | open |
| 7 | Sound complete: IMA ADPCM speech and battle sounds, ambience; 3D/EAX left out (as without a provider on Windows) | Speech, music, effects, ambience and battle sounds accepted by ear on the PowerBook | moved ahead: speech/GAP and 16-bit swap done (m7.1); ambience and battle sounds with Phase 4 |
| 8 | Performance for the 604/120 target: present path, startup, file opens, decoding hot paths; full screen decision | Frame times and load times measured on the PowerBook and scaled to the 604/120; docs/requirements.md confirmed or raised | open (dirty rects and read buffer done) |
| 9 | English build, Mac OS 8.6 test on DingusPPC, release packaging | German and English builds released; 8.6 starts the game | open |

Since Phase 4 (2026-11-30) every original game file is compiled except
the editor (Editor 24 files / 28k lines, not needed for the game), the
animation viewer, the text files of other languages and Windows tools
(`dsutil.c`, `Win Util.c`, `STIConvert.c`, the text code generator). Phase 5 and 6 are about making the compiled strategic
and save-game code run right on the Mac (byte order, map screen flow),
not about bringing in new files.

## Milestones

`mN.x` per phase, as in the other ports (`docs/milestones/`, one folder
per milestone with a README and PowerBook/winref screenshots). A milestone
counts only when its build ran on the PowerBook; emulator and host results
are named as such. Each milestone gets a playtest item in
docs/playtest.md. A private GitHub release per milestone (MacBinary build,
no game data) is made only when the owner asks for it.

| Milestone | Content | Status |
|---|---|---|
| m0, m1.1, m1.2, m2.1, m3.1–m3.3, m7.1 | see docs/milestones/README.md | done |
| m3.4 | Platform update from the newer ports: yield control, HoldMemory, read-only opens, file probe cache, pooled allocator, one-copy present, test tools, macdbg debug channel and QEMU agent VM; startup and laptop measured before/after | done 2026-11-29 (docs/milestones/m3.4) |
| m3.5 | Time passing in the laptop (hourly/daily events), the merc's arrival, MERC hiring, insurance contract | done 2026-11-29 (docs/milestones/m3.5) |
| m3.6 | Phase 3 exit: all sites and IMP against winref on the PowerBook | done 2026-11-30 (docs/milestones/m3.6) |
| m4.1 | First tactical map loads (world, tilesets, render world) | QEMU/host 2026-11-30 (docs/milestones/m4.1); PowerBook open |
| m4.2 | Mercs in the sector: soldiers, animations, interface panels | QEMU/host 2026-11-30 (docs/milestones/m4.2); PowerBook open |
| m4.3 | Movement, items, lighting, ambience | QEMU/host 2026-11-30 (docs/milestones/m4.3); PowerBook open |
| m4.4 | Combat with the AI, battle sounds; Phase 4 exit | QEMU/host 2026-11-30 (docs/milestones/m4.4); PowerBook open |
| m5.x | Map screen, travel, towns, quests | open |
| m6.x | Save/load, Windows saves | open |
| m8.x | Performance and full-screen decision | open |
| m9.x | English build, 8.6, release | open |

## Testing

Three levels, as in the other ports (docs/playtest.md):

| Level | Who | Where | What for |
|---|---|---|---|
| Playtest | owner, by hand | PowerBook or QEMU | Does it play like the original? |
| Regression | Claude, automatic | 32-bit Linux host build (`tools/regress.sh`) | Does everything that worked stay the same? |
| Acceptance | Claude, automatic | PowerBook via macdbg (`tools/machw.py autotest`) | A feature is done only when it runs there like winref |

## Way of working

1. Read the original file first; port into its counterpart under
   `retro68/`, guards only.
2. Close the link boundary: move functions out of `ja2_ppc_unported.c`
   as their files arrive.
3. Debug logic quickly with `tools/host_run.sh` (32-bit headless Linux
   build of the same sources, gdb, ASan, PPM screenshots).
4. Script the feature in `tests/autotest/`, run it on the PowerBook
   (`tools/machw.py autotest`), QEMU only when no real Mac is up.
5. Compare with the Windows reference (`winref` skill,
   `tools/compare_screens.py`); explain every remaining difference.
6. Record the milestone (`docs/milestones/`), add its playtest item, commit
   per milestone, author sascha.bertleff@proton.me, private remote
   `bertibertig/ja2-ppc` only.
