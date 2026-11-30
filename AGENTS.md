# JA2 PPC Development Instructions

These instructions apply to every interaction that changes or evaluates the
JA2 PPC codebase.

## Repository

Use the private JA2 PPC repository and no other remote for this port:

```text
https://github.com/bertibertig/ja2-ppc
```

Create issues, push branches, and open pull requests only against this
repository. Do not use the upstream `dariusk/ja2` repository for port work.

## Toolchain And Target Platform

Use Retro68 (`powerpc-apple-macos` toolchain) as the only compiler for the
PPC target, and use macdbg (MacDbgAgent on the Mac, the `macdbg` MCP tools
or `tools/machw.py`; see `MAC_HARDWARE.md`) as the only way to run and debug
builds on real hardware. Do not
introduce a second compiler or a second deployment path for the PPC target.

The supported OS range is **Mac OS 8.6 through 9.2.2**. Do not assume a
System-9-only Toolbox surface: any API, compatibility shim, or build option
that is version-gated (for example `BUILDING_FOR_PRE9`, or optional
`DrawSprocket`/`InputSprocket` availability checks) must be exercised on an
8.6 install, not only validated on 9.x.

Hardware target (minimum): PowerPC 604 at 120 MHz (or a 603e at about
160 MHz or more with L2 cache), 64 MB RAM, 800x600 at thousands of colors
(1 MB VRAM), about 1 GB free disk space, Mac OS 8.6. Reference machine: Power
Mac 7600/120, emulated by DingusPPC (`os9-emu` skill). See "Rendering And
Performance" below for how this compares to the original x86 requirements
and for the display-depth policy that follows from real hardware differing
in supported color depth.

## Porting Rule

The PPC port must preserve the original x86 source organization 1:1, but the
PPC implementation tree is rooted at `retro68/`. Do not mirror the original
repository's `ja2/Build/` path beneath `retro68/`.

- Keep the original file names and subsystem boundaries. Map the original
  source path relative to `ja2/Build/` into the corresponding path under
  `retro68/`. For example, `ja2/Build/Utils/Cinematics.c` belongs at
  `retro68/Utils/Cinematics.c`, and `ja2/Build/Intro.c` belongs at
  `retro68/Intro.c`.
- Do not place a reimplementation at a path such as
  `retro68/ja2/Build/Utils/Cinematics.c` merely to match the original tree.
- Port code into the PPC counterpart of the original source file instead of
  accumulating game logic in a central platform or shell file.
- Preserve the original ownership of state, call flow, and lifecycle functions.
- Add a PPC source file only when there is no suitable original counterpart;
  document the platform-specific reason and keep the file narrowly scoped.
- Keep platform-specific Mac OS 9, SDL2/QuickDraw, Sound Manager, file, and
  event code behind the smallest practical platform interface.

## Port Architecture

The port compiles the original game sources on top of a Mac OS 9
reimplementation of the Standard Gaming Platform, instead of hand-writing
each screen. Original game files are copied into their mapped `retro68/`
paths and changed only behind `#ifdef JA2_PPC`; the SGP lives under
`retro68/Standard Gaming Platform/` with the original file names. All
little-endian on-disk formats (SLF, STCI, maps, `.edt`, save games) are
byte-swapped explicitly at their load/save sites. `ja2-master/` is never
edited.

### Game layer (Phase 2, 2026-10-28)

- The app starts through the original `sgp.c` (`SDL_main`, since
  SDL2main owns `main`), `gameloop.c` and the `SCREENS.C` table. Ported
  game files: `Init.c`, `jascreens.c`, `Sys Globals.c`, `GameSettings.c`,
  `GameVersion.c`, `JA2 Splash.c`, `Intro.c`, `MainMenuScreen.c`,
  `Credits.c`, `GameInitOptionsScreen.c`, `Options Screen.c`,
  `MessageBoxScreen.c`, `Fade Screen.c`, most of `Utils/` (fonts, cursors,
  text, music and sound control, timers, cinematics) and
  `TileEngine/Render Dirty.c`, `sysutil.c`. The hand-written shell is gone.
- Every original header is copied to its mapped path, so no compile reads
  `ja2-master`. Game files build with `PRECOMPILEDHEADERS` (the x86 build
  used "JA2 All.h") and `-std=gnu99` (GCC 16 defaults to C23, where `()`
  means `(void)`), Latin-1 input and 16-bit `wchar_t`.
- `ja2_ppc_unported.c`: logged stand-ins for the modules not ported yet
  (tactical, strategic, laptop, save/load), grouped by original file, with
  the original initial values. Screens without a port show a notice and
  return to the main menu. Remove a group when its file is ported.
- Text: `.edt` files and other wide-text loads hold little-endian 16-bit
  characters; swap them at the load site (`Encrypted File.c`,
  `Text Utils.c`). Where the German 1.12.1 release (GOG `ja2.exe`) has
  newer text than `_GermanText.c`, the port uses the release's text behind
  `JA2_PPC` (game options screen, Ironman messages).

### Laptop layer (Phase 3, 2026-10-29)

- All 57 `Laptop/*.c` files are ported, with what a new game needs from
  the strategic and tactical layers: `Strategic/` Game Clock, Game Events,
  Game Event Hook, Game Init, Campaign Init, Hourly Update, Quests,
  Strategic Status, Strategic Mines, Strategic Turns, `strategic.c`,
  `strategicmap.c`; `Tactical/` Soldier Profile, Merc Hiring, Items,
  Weapons, ArmsDealerInvInit, Arms Dealer Init, Faces, Dialogue Control,
  Interface, Interface Items, Overhead, Tactical Save, and for hiring
  Soldier Create, Soldier Add, Soldier Control, Animation Data/Control/
  Cache, `Strategic/` Assignments and Merc Contract; for time passing and
  arrivals (m3.5) `Strategic/` Strategic Merc Handler, Strategic Event
  Handler, Strategic Movement and `Tactical/Squads.c`; `Utils/message.c`,
  `Event Pump.c`; `TileEngine/environment.c`; `HelpScreen.c`.
- Since Phase 4 `InitTacticalEngine` (Overhead.c) and
  `InitAnimationSystem` (with the `.jsd` structure files) run in full.
- `prof.dat` records are swapped by `SwapMercProfileLE` (Soldier
  Profile.c, 716 bytes, size-asserted); reuse it for `IMP.dat` and save
  games. AIM bios are wide text, swapped at the load in `AimMembers.c`.
  Also swapped: `ja2pal.dat` counts (Soldier Control.c), `ja2bin.dat`
  (Animation Control.c), `ANIMPROF.DAT` tile flags (Animation Data.c).
- Time passes only on the map and tactical screens (`UpdateClock`), as on
  Windows; Phase 3 tests use the autotest `warp` as the map screen's time
  compression (it stops quotes started meanwhile, as entering the laptop
  does) and `landed` for the end of the game start (first tactical entry,
  `fDidGameJustStart`), until Phases 4/5 provide both.
- Tests that depend on the game's random rolls reseed `rand()` with the
  autotest/host-script command `seed N` at a fixed point (e.g. right
  before the intro is skipped, ahead of `InitNewGame`).
- The laptop's own files (finances, history, files `.dat` in `Temp`) are
  written and read by the port in native order; they become a byte-order
  question only for Windows save-game compatibility (Phase 6).
- `tools/update_unported.py` keeps `ja2_ppc_unported.c` in step after
  files are added to `JA2_GAME_SOURCES`: it links the host build, drops
  stand-ins the new files define and adds stand-ins (original signature,
  original initializers) for what they call. Review the generated `0`
  results that matter (soldier IDs are `NOBODY`, not 0).

### Tactical layer (Phase 4, 2026-11-30)

- All remaining `.c` files of TileEngine, Tactical, TacticalAI and
  Strategic, plus `gamescreen.c`, `Loading Screen.c`, `SaveLoadGame.c`,
  `SaveLoadScreen.c` and Utils `Animated ProgressBar.c`, `Event Manager.c`,
  `PopUpBox.c`, `MapUtility.c`, `Debug Control.c`, are compiled (126 files,
  only the editor is left out). `.C` files (`PATHAI.C`, `QARRAY.C`) belong
  in `JA2_UPPERCASE_C`. `ja2_ppc_unported.c` keeps only `AniEditScreen`,
  the registry stub and the autotest hooks.
- Map loading swaps at every load site (`LoadWorld` and helpers,
  `structure.c`, `lighting.c`, `World Items.c` with `SwapWorldItemLE`/
  `SwapObjectTypeLE`, `Soldier Create.c` with `SwapBasicSoldierCreateLE`/
  `SwapSoldierCreateLE`, exit grids, doors, schedules, ambience, edge
  points); see docs/findings.md "Tactical layer".
- The Z-buffer blitters (`vobject_blitters.c`) and the `renderworld.c`
  asm are C, checked against the assembly; the 8-bit-destination
  blitters are not ported (the game draws into 16-bit surfaces only; none
  was called in the Phase 4 runs).
- Autotest commands for tactical scripts (both runners,
  `ja2_test_hooks.h`): `check`/`waitcheck`/`if KEY OP N`, `state`,
  `move_at`/`click_at merc|enemy|grid N|rel DX DY`. `click_at` holds the
  button 150 ms (the tactical UI polls it per frame). In turn-based mode
  the original needs two clicks: aim/path, then fire/go.

### Platform layer

- `sgp_win32_msg.c`: window messages (`PeekMessage`/`GetMessage`/
  `DispatchMessage` to the original WindowProcedure), the keyboard and
  mouse hooks of `input.c`, multimedia timers (`timeSetEvent` as a Time
  Manager task, so `Timer Control.c`'s 10 ms clock runs as on Windows) and
  INI files.
- `sgp_sdl.c`: the only SGP file that uses SDL. Turns SDL events into those
  hooks with Windows virtual-key and scan codes (German layout;
  Control-click = right button for one-button mice), presents each flipped
  frame, Command-Q quits. Present (m3.4, from RA2 PPC): one `CopyBits` per
  changed rectangle from a PixMap over the RGB555 front buffer straight
  into the window port (`direct_present=copybits`, default; QuickDraw
  converts to the screen depth); `direct_present=sdl` keeps the old
  SDL_BlitSurface + UpdateWindowSurfaceRects path. Screenshots come from
  the front buffer. Optional `display_mode=switch`: Display Manager to
  640x480, menu bar and Control Strip hidden, restored on quit.
- Yielding (m3.4): SDL patch 0003 lets `WaitNextEvent` give the Finder
  `yield_ticks` (600) when idle; `SGPPlatformLoadYield` calls
  `WaitNextEvent(0, ...)` every `load_yield_ticks` (12) during file opens
  and reads, so macdbg and the Finder stay alive during long loads.
- Interrupt-time memory (m3.4): `SGPHoldApplication` holds code and data
  with `HoldMemory` when virtual memory is on; Sound Manager buffers come
  from `SGPHeldMalloc`. Never touch unheld memory from a Sound Manager
  callback or the Time Manager task.
- Allocator (m3.4): `sgp_alloc.c` replaces Retro68's one-NewPtr-per-block
  malloc with 16-byte size classes up to 1 KB from 256 KB chunks (Mac
  build only).
- `sgp_mss.c`: the Miles 2D API under the original `soundman.c`, on the
  Sound Manager (one reused channel per sample/stream, PCM 8/16-bit;
  streams read the WAV from the SLF library in 64 KB buffers). 16-bit PCM
  is swapped by this layer: a swapped copy per `AIL_set_named_sample_file`
  (soundman.c's cache hands the same image to every play), in place per
  stream buffer. IMA ADPCM
  (speech, most battle sounds) is decoded here as Miles did: samples at
  load, streams per buffer (`tools/imatest.c` checks it against FFmpeg).
- `sgp_smack.c`: the Smacker SDK calls of the original `Cinematics.c` on
  `retro68/Smacker/smacker.c`; frames go into `FRAME_BUFFER` as on Windows,
  audio to a Sound Manager channel, skipped frames keep picture and sound
  in sync.
- `sgp_wchar.c`: MSVC's wide-string runtime (`swprintf` without size,
  `%s` = wide, `%S` = narrow, two-argument `wcstok`).
- `sgp_win32.c` also carries MSVC's `rand()` and `qsort()` (mapped in
  `sgp_platform.h`): the game sorts records with equal keys, and only the
  Visual C++ algorithm gives the Windows order (AIM index by price).
- `win32-include/`: stand-ins for `<windows.h>`, `<tchar.h>` etc. that
  include `sgp_win32.h`. Port files include Mac/SDL headers before
  `sgp_win32.h`; its `ShowCursor`/`ShowWindow` macros clash with the
  Toolbox otherwise.
- Debugging: `tools/host_run.sh [--gdb] [--asan] [--build-only]` builds the same sources as a
  32-bit headless Linux program (`tools/host/sgp_host.c`: scripted input,
  PPM screenshots, ~10 ms per frame; `SGP_HOST_AUTOTEST=<script>` runs
  the same autotest scripts as the PowerBook, which `tools/regress.sh`
  uses). It finds logic errors quickly; byte
  order and Toolbox issues only show on the Mac.

### Standard Gaming Platform layer (Phase 1, 2026-10-28)

- Ported so far: `FileMan.c`, `LibraryDataBase.c`, `Container.c`,
  `Random.c`, `timer.c`, `DEBUG.C` (Mac reimplementation on `DebugLog`),
  with their headers, plus `builddefines.h` and `Language Defines.h`
  (language from `JA2_LANGUAGE`).
- `sgp_win32.h/.c`: the Win32 subset the SGP calls (CreateFile/ReadFile/
  SetFilePointer, Find*, directories, attributes, file times), on stdio
  with 64 KB buffers and the File Manager. Since m3.4 (from RA2 PPC):
  read-only opens use `HOpenDF` with `fsRdPerm` (a second open of an open
  SLF works), a probe cache remembers missing paths, folder listings
  (indexed `PBGetCatInfo`) and parks 8 closed read handles; every write,
  create, delete, move or attribute change calls `FileCacheInvalidate`. Game paths stay in Windows form
  and map below the application folder (`..\\Ja2.ini`, `Data\\...`).
- `sgp_platform.h` (included by `Types.h` under JA2_PPC): MSVC-compatible
  `rand()`/`RAND_MAX` 0x7fff (the original `Random()` and save games
  depend on it), `fopen` routed through the same path mapping, `_stricmp`
  family.
- `sgp_endian.h`: `SGPReadLE16/32`, `SGP_SWAP_LE16/32` for every load site.
  The GCC/PPC struct layout of the on-disk headers matches MSVC (checked
  with compile-time size asserts); only the byte order is converted.
- Include spellings from the case-insensitive x86 tree are aliased by
  `tools/gen_case_includes.py` (CMake configure step); SGP sources use
  `-iquote` only, so Mac headers such as `<Timer.h>` are never shadowed.
- Verification (Phase 1): an SGP self-test, replaced in Phase 2 by the
  original screens and the comparison with the Windows reference.

### SGP video layer (Phase 1, 2026-10-28)

- Ported: `himage.c`, `STCI.c`, `PCX.C`, `impTGA.c`, `shading.c`,
  `vobject.c`, `vobject_blitters.c`, `vsurface.c`, `video.c`,
  `DirectDraw Calls.c`, `Mutex Manager.c` (critical sections are no-ops:
  single-threaded), `Compression.c` (stub: no STI in the data uses zlib).
- `sgp_ddraw.h/.c`: software DirectDraw. Surfaces are memory buffers
  (RGB555 for 16 bpp); `IDirectDraw*` methods are C functions with
  DirectDraw semantics. `gfDontUseDDBlits` stays FALSE as on Windows (the
  original's software fallback fills rectangles one pixel larger). The
  primary surface is a real flip chain; `Flip` swaps the buffers and hands
  the new front buffer to `gpSGPDDPresent`, which `sgp_sdl.c` draws into
  the SDL window. Only changed areas are presented: the flip chain records
  the rectangles BltFast/Blt write (Lock = whole surface; covered ones are
  dropped, overlapping ones merged, more than 32 fall back to the whole
  screen) and the present converts and copies this frame's and the
  previous frame's rectangles (two-buffer chain). `video.c`'s RefreshScreen (dirty regions,
  mouse buffer, restore after flip) is the original full-screen path.
- Blitters: every x86 `__asm` block in `vobject_blitters.c` is wrapped in
  `#ifdef JA2_PPC`. The C versions use the macros in `sgp_blit_c.h`, which
  follow the assembly's control flow exactly (incl. its clipping quirks).
  Ported: the 2D set (transparent, shadow, trans-shadow, mono
  shadow, outline, mirror, half, 16-bit copies, fills, shadow rects) and,
  in Phase 4, the Z-buffer/tactical set. The 8-bit-destination blitters
  log `SGP: blitter X is not ported yet` and return FALSE.
  Phase 2 added `Blt16BPPBufferPixelateRectWithColor` (disabled buttons).
  Phase 3 added `Blt8BPPDataTo16BPPBufferOutlineShadow` (item shadows;
  its clipped variant, with its own top-skip quirk, came in Phase 4).
- Verification: `tests/autotest/phase2-menus.txt` plus
  `tools/compare_screens.py` against the Windows reference (winref skill).

## Original Source Requirement

Before implementing, translating, or modifying any feature, always reference
the original x86 source code first. The original source tree is located at:

```text
../ja2-master/ja2/Build/
```

(relative to the repository root: `ja2-master/` is a sibling checkout).

Trace the original entry points, state transitions, assets, constants, and
error handling before writing the PPC version. Use the matching original file
as the primary porting location and compare behavior against it after changes.

## Mac OS 9 Documentation

The authoritative local Apple and Inside Macintosh documentation is located
at:

```text
resources/os9docs-master/
```

The project-specific condensed reference is:

```text
MAC_OS9_GAME_DEVELOPMENT.md
```

Consult these references before using Toolbox APIs or relying on classic Mac
behavior, especially for QuickDraw, Event Manager, Memory Manager, Resource
Manager, File Manager, Sound Manager, timing, callbacks, resource forks,
Pascal strings, and 32-bit PowerPC ABI details.

## Rendering Backend (SDL2)

The platform shell renders through SDL2, using the
[`laulandn/sdl2macos9`](https://github.com/laulandn/sdl2macos9) fork (the
only SDL2 fork targeting classic Mac OS 7/8/9 m68k/PPC via Retro68), not
directly through QuickDraw. See `retro68/JA2_PPC_SDL2_MIGRATION_PLAN.md` for
the full migration plan, dependency audit, build integration approach, and
staged replacement order. Since Phase 2 the only SDL user is
`retro68/Standard Gaming Platform/sgp_sdl.c`.

- SDL2 on classic Mac OS does not replace QuickDraw; the backend
  (`SDL-main/src/video/macosclassic/`) is implemented on top of `NewCWindow`,
  `GWorld`/`PixMap`, `CopyBits`, and `WaitNextEvent`. Treat SDL2 as the
  required game-code rendering interface (`SDL_Surface`, `SDL_BlitSurface`,
  `SDL_UpdateWindowSurface`, `SDL_PollEvent`); do not add new direct
  QuickDraw GWorld/CopyBits call sites in game code once a screen has been
  migrated. The QuickDraw-specific guidance in "Rendering And Performance"
  below still applies to the SDL2 backend fork itself.
- Movies: the original played its `.SMK` files with RAD's Smacker SDK
  straight into the 16-bit frame buffer. The port decodes the same files
  from `Intro.slf` with `retro68/Smacker/smacker.c` (verified bit-identical
  to FFmpeg with `tools/smktest.c`) at their native 15 fps, behind the
  original `Cinematics.c` (`sgp_smack.c`), into the RGB555 frame buffer.
  Do not reintroduce QuickTime or a host conversion step.
- Color depth is fixed at 16-bit `SDL_PIXELFORMAT_RGB555` for every game
  surface (menu, credits, cursor compositing, decoded intro frames),
  regardless of the actual display depth SDL2 detects from the active
  `GDevice` (16 or 32-bit). Only the final present step
  (since m3.4 a `CopyBits` from the RGB555 front buffer into the window
  port, or `SDL_BlitSurface` onto `SDL_GetWindowSurface()` with
  `direct_present=sdl`) may convert to the real display format; do not hand-roll RGB555 byte-order/packing code in game
  code. This is the documented fix for the PowerBook G3 Lombard mismatch
  (16-bit LCD panel, 32-bit VGA output).
- Vendor the SDL2 fork under `retro68/` and build it as a wrapped external
  target (`ExternalProject_Add`/`add_custom_command` driving its own
  `Makefile.r68ppc`), since its CMake files have no RetroPPC/`macosclassic`
  support. Import the resulting `libSDL2.a`/`libSDL2main.a` as `IMPORTED`
  CMake targets rather than compiling SDL2 sources directly.
- Disable `SDL_MACOSCLASSIC_DRAWSPROCKET`, `SDL_MACOSCLASSIC_AGL`, and
  `SDL_MACOSCLASSIC_INPUTSPROCKET` unless a specific feature explicitly
  needs fullscreen mode switching, OpenGL, or joystick input. JA2 is a 2D
  sprite game and should run windowed to avoid DrawSprocket's exclusive
  fullscreen context entirely. Disabling AGL still requires linking
  `retro68/sdl2_gl_stub.c` and using the `target_link_sdl2_classic()`
  CMake helper in `retro68/cmake/SDL2Classic.cmake`; see that module and
  `retro68/JA2_PPC_SDL2_MIGRATION_PLAN.md` ("Verified additional
  build/link requirements") for the exact reasons (unconditional
  `SDL_VIDEO_OPENGL`/`SDL_THREAD_MACOSCLASSIC`, archive link order, and the
  `SIZE` resource every SDL2-linked application target needs).
- The fork's `macos8addons/` compatibility shims and its
  `BUILDING_FOR_PRE9` code path exist for the 8.6-9.2.2 target range in
  "Toolchain And Target Platform" above; keep them enabled and verify them
  on an 8.6 install rather than assuming 9.x coverage is sufficient.
- The SGP draws its own mouse cursor into the frame (video.c's mouse
  buffer); the system cursor stays hidden.

## Rendering And Performance

The PPC port must remain practical on the minimum target above: a PowerPC
604 at 120 MHz (or a 603e at 160 MHz or more with L2 cache) with 64 MB of RAM
and 800x600 at thousands of colors. The original x86 requirements were:

- Windows 95 or 98
- Intel Pentium 133 MHz
- 32 MB RAM
- SVGA graphics adapter
- 373 MB free disk space

How the PPC target maps onto them (decided 2026-10-28):

- CPU: a 604/120 matches a Pentium 133 in integer throughput. A 603e at
  100-120 MHz is clearly slower (16 KB caches, often no L2, slow bus as in
  the Performa 5200/6200), so it is not a supported target.
- RAM: the application asks for a 32 MB partition (`SIZE` in `ja2_mac.r`)
  and Mac OS 8.6 itself needs about 12-16 MB, so 32 MB of RAM would only
  work with heavy virtual-memory paging. Windows 95 got by with 32 MB
  because it pages transparently.
- Display: the game runs windowed at 640x480, which needs a larger screen
  for the menu bar, hence 800x600. VRAM only holds the screen: 800x600 at
  16-bit needs 938 KB, so 1 MB is the minimum; all game surfaces (SDL
  surfaces, GWorlds) live in main memory, so more VRAM does not help the
  game. The DingusPPC reference machine uses 2 MB, the smallest it emulates.
- Disk: the port copies the complete `Data/` tree (about 930 MB) instead of
  running parts from CD.
- Reaching this target needs the planned performance work. On the G3/333
  test machine the main menu first ran at 15.8 fps (2026-10-28) because the
  SDL fork's `WaitNextEvent(..., sleep=1)` blocked a full tick per poll; the
  port-local patch in `retro68/patches/sdl2macos9/` cut the event pump from
  ~50 ms to 0.04 ms per frame. The remaining per-frame cost is the full
  640x480 present (RGB555 blit 11-21 ms + `SDL_UpdateWindowSurface` 19-37 ms
  on the G3), which a 604/120 makes roughly 3-4x slower: present only dirty
  rectangles there. The SDL fork is built with `-O2` and without its
  `MAC_DEBUG` stderr tracing (`retro68/cmake/SDL2Classic.cmake`).

The following QuickDraw-level guidance applies to the SDL2 backend fork's
internals, not to new game-code rendering call sites — see "Rendering Backend (SDL2)" above
for the game-code interface and the fixed 16-bit color-depth policy.

Prefer the smallest redraw and decode work that preserves original behavior.
Avoid repeatedly opening archives, decoding full-screen STCI images, or
allocating frame-sized buffers in response to hover, checkbox, or button
changes. Decode static backgrounds once into an off-screen GWorld and use the
cache for the screen's lifetime. Render only the affected controls after the
first presentation.

On the System 9/Infinite Mac path, a full GWorld-to-window `CopyBits` works
for initial presentation, but clipped or small window `CopyBits` redraws can
corrupt the destination to white even when the source GWorld is valid. Do not
use clipped window `CopyBits` to restore checkbox or button regions. Instead,
redraw the changed control locally with an opaque backing that matches its
panel before rendering its frame and selected state. Keep cached GWorld pixels
immutable after they are decoded and prepared.

After any GWorld blit, explicitly select the destination color window with
`SetGWorld((CGrafPtr)gWindow, GetMainDevice())` before drawing QuickDraw text
or controls. Use a transparent text transfer mode such as `TextMode(srcOr)`
for overlays, restore the expected transfer mode afterward, and reset the
foreground color after helpers that change it. Add diagnostics for cache
creation, archive decode, GWorld/window pixel samples, blits, redraw paths,
and Toolbox allocation or locking failures when adding a new screen.

Cursor handling follows the documented Cursor Manager lifecycle. Call
`InitCursor` once when establishing the normal system cursor. Every
`HideCursor` call must have exactly one matching `ShowCursor`; do not hide the
cursor repeatedly from a frame or mouse-poll function. `SetCursor` accepts the
classic one-bit `Cursor` structure and cannot reproduce a red game cursor.
For a colored JA2 cursor, follow the original game's mouse-buffer model:
decode the cursor sprite into an off-screen cursor buffer, composite it with
the frame, and restore the previous cursor area from a valid backing surface.
Do not paint a software cursor directly into the window and do not restore it
by raw writes into a window PixMap. Consult the local `Quickdraw.h` Cursor
Manager documentation and `pdf/animated_cursor.pdf` before changing cursor
ownership or animation.

## Verification

- Build the affected Retro68 target after each feature change.
- Prefer the German debug configuration for current PPC validation:
  `retro68/build-german-debug/` with `JA2_LANGUAGE=german` and
  `JA2_DEBUG_BUILD=ON`.
- After running a debug build on the original Mac through macdbg, retrieve
  `JA2PPC-Debug.log` from the Mac (`project_logs`, macdbg `get`, or the
  `.hw-out/` copy from `tools/machw.py autotest`) before diagnosing the
  result. Inspect the
  downloaded log for startup, asset lookup, rendering, input, and shutdown
  diagnostics. The log is written beside the application by debug builds.
- Before every debug deployment and run, delete the existing remote
  `JA2PPC-Debug.log` so each run starts with a bounded, unambiguous log. Do not
  diagnose from an appended log containing earlier runs.

### Cam Link Visual Inspection

When a PPC Macintosh is connected to the host through an Elgato Cam Link 4K,
use the capture device to inspect the actual display output rather than relying
only on run status or debug logs. This applies to the PowerBook G3 and
any other connected PPC Macintosh.

1. Identify the capture node and supported formats:

   ```sh
   v4l2-ctl --list-devices
   v4l2-ctl --all -d /dev/video0
   ```

   The Cam Link commonly exposes `/dev/video0` for video and `/dev/video1` for
   metadata, but always use the node reported by `v4l2-ctl`.

2. Confirm that the video node is not already owned by OBS or another capture
   application:

   ```sh
   fuser -v /dev/video0
   ```

   Do not terminate an unrelated capture process. Have it release the device
   before starting a direct `ffmpeg` capture.

3. Start `ffmpeg` and the run at the same time so the recording includes the
   startup, splash, menus, and any user-selected screen transitions:

   ```sh
   ffmpeg -y -f v4l2 -framerate 30 -video_size 1024x768 \
     -i /dev/video0 -t 30 -an -c:v libx264 -preset ultrafast -crf 18 \
     /tmp/opencode/powerbook-capture.mp4
   ```

   Run the capture command in parallel with macdbg `project_run` (or use
   `tools/machw.py autotest --capture N`, or macdbg `video_start`/`video_stop`),
   using the PPC binary and target under test. Adjust `-t` when a longer
   interaction sequence is required.

4. Extract inspection frames from the recording without changing the source
   application output:

   ```sh
   mkdir -p /tmp/opencode/capture-frames
   ffmpeg -y -i /tmp/opencode/powerbook-capture.mp4 -vf fps=1/5 \
     /tmp/opencode/capture-frames/frame-%02d.png
   ```

   Read the PNG frames to inspect splash-to-menu transitions, mirrored-display
   output, video frames, Credits, New Game, and other affected screens. Compare
   visible output with the downloaded `JA2PPC-Debug.log` timestamps and state
   transitions.

- Add diagnostic logging for feature entry, state transitions, asset lookup,
  allocation, decoding, Toolbox errors, and failure or fallback paths.
- Keep generated build artifacts out of source changes unless explicitly
  requested.
- Do not claim a migrated subsystem is complete when the PPC implementation is
  still a placeholder; expose the boundary and its status in diagnostics.
