# Findings

What was learned while porting, grouped by area. Each entry: symptom →
cause → resolution (file). Measurements name the machine.

## Toolchain and build

- **GCC 16 defaults to C23**, where `f()` means `f(void)`. The original
  declares many functions with `()` and calls them with arguments
  ("too many arguments to InitializeFileDatabase"). → All original and
  port files build with `-std=gnu99` (`retro68/CMakeLists.txt`).
- **GCC 14+ turns MSVC-tolerated code into errors**: implicit `int`,
  pointer/int conversions, incompatible pointer types, `return` without
  value. → `-Wno-error=` for exactly these four in original files; implicit
  function declarations stay errors, because a missing prototype on PPC can
  truncate a returned pointer.
- **Precompiled headers**: the x86 projects defined `PRECOMPILEDHEADERS`
  and compiled every file through "JA2 All.h"/"Utils All.h". The non-PCH
  include lists in the sources had rotted. → Game files build with
  `-DPRECOMPILEDHEADERS`.
- **Case-insensitive includes**: the sources spell headers in several
  cases and even with Windows paths (`"LAPTOP\files.h"`,
  `"\JA2\Build\utils\Font Control.h"`). → `tools/gen_case_includes.py`
  creates symlink aliases, including names that contain backslashes.
- **Headers from ja2-master shadowing ported ones**: an original header
  includes its siblings from its own directory first. → All 312 game and
  SGP headers are copied to `retro68/`; only `retro68/` is on the include
  path.
- **Latin-1 sources**: `_GermanText.c` is ISO-8859-1; GCC assumes UTF-8.
  → `-finput-charset=ISO-8859-1`; `wchar_t` is 16-bit (Retro68 default,
  `-fshort-wchar` on hosts).
- **`INT16 x[] = L"..."`**: MSVC accepted wide literals for signed short
  arrays; GCC does not (`wchar_t` is unsigned). → These arrays are guarded
  as `CHAR16` (`GameVersion.c/.h`, `_GermanText.c`, `_EnglishText.c`,
  `Text.h`).
- **Duplicate `main`**: SDL2main defines `main()` and calls `SDL_main`;
  `sgp.c` does not include `SDL.h`, so its `main` clashed. Retro68's
  XCOFF linker then crashed with SIGSEGV inside `multiple_definition`
  instead of reporting it (found with gdb on `powerpc-apple-macos-ld`).
  → `sgp.c` defines `SDL_main` under JA2_PPC.
- **Win32 macros vs. Toolbox**: `sgp_win32.h` defines `ShowCursor` and
  `ShowWindow` as macros; QuickDraw/MacWindows declare functions of the
  same names. → Port files include Mac/SDL headers before `sgp_win32.h`.
- **More MSVC tolerances in the laptop files** (Phase 3), each fixed
  behind JA2_PPC in the original file: an empty `enum {}` (`laptop.c`),
  the address of a cast `&((CHAR16)uiKey)` as a one-character string
  (`IMP Begin Screen.c`, now a terminated two-character buffer), a
  `static` definition after an `extern` declaration in the header
  (`pStringS`, `message.c`), `void EndTurn()` declared without and defined
  with a `UINT8` parameter (`Overhead.h`), and `#include "Stdio.h"`
  (`win32-include/Stdio.h`).
- `gzCreditNames` & co. are defined in a header and in `_GermanText.c`
  with different sizes; `-fcommon` merges them as MSVC did (linker
  warning only).

## Win32 semantics the game depends on

- **MSVC `swprintf(buffer, format, ...)`** has no size argument; in wide
  formats `%s` is a wide string and `%S` a narrow one (1,226 calls).
  glibc/newlib follow C99. → `sgp_wchar.c` implements the MSVC behaviour;
  numbers go through `vsnprintf`.
- **`rand()`**: `RAND_MAX` 0x7fff and MSVC's LCG; `Random()` overflows
  with newlib's 2^31 range. → `sgp_platform.h` (Phase 1).
- **Input** arrives through `SetWindowsHookEx` keyboard and mouse hooks;
  `KeyChange` tells numeric-keypad keys from the navigation block by the
  scan code in `lParam`. → `sgp_sdl.c` produces Windows virtual-key codes
  and PC set-1 scan codes (German layout) and calls the hooks.
- **The game clock** (`guiBaseJA2Clock`) is advanced by a 10 ms
  multimedia timer callback on its own thread (`CALLBACKTIMER`). Menus wait
  on it (main menu: 4 s splash). → `timeSetEvent` is a Time Manager task
  on the Mac. A SIGALRM version on the host ran at a tenth of real time
  (`usleep` swallowed signals); the host now services timers from the
  message pump.
- **`qsort` order**: MSVC's `qsort` is not stable and neither are the
  C libraries' (glibc uses merge sort, newlib its own quicksort). The AIM
  index sorts 40 mercs by price with many equal prices; host, Mac and
  Windows showed three different orders. → `SGPQsort` in `sgp_win32.c`
  is the Visual C++ 6 runtime's algorithm (middle pivot, explicit stack,
  selection sort up to 8 elements); the host now shows the Windows order
  for all 40 positions.
- **Disabled buttons** are drawn by `Blt16BPPBufferPixelateRectWithColor`.
  The assembly compares bytes (`cmp [esi+ebx],0`) and resets the pattern
  index to 0 at each line start, so the first pixel of every line reads
  `Pattern[0][0]`. Verified against the Windows screen (checkerboard).
- **CD checks**: the GOG build has none; `NOCDCHECK` is already defined
  for non-Russian builds. The CD-location code in `GameSettings.c` is
  replaced behind JA2_PPC.

## Byte order (big-endian PPC vs. little-endian data)

Swapped so far: SLF library header and directory, STCI headers, ETRLE
offsets, 16-bit STCI pixels, PCX header (Phase 1); `.edt` text
(`Encrypted File.c`, `Text Utils.c`), `Ja2.set` (`GameSettings.c`), 16-bit
WAV samples (`soundman.c`, `sgp_mss.c` streams) in Phase 2.
Phase 3: `prof.dat` (170 x 716-byte `MERCPROFILESTRUCT`, encrypted with
`JA2EncryptedFileRead`, swapped after decryption by `SwapMercProfileLE`),
AIM bios (`AimMembers.c`, wide text). E-mail, files, help and the other
laptop texts go through `LoadEncryptedDataFromFile`, which already swaps.
- `line.c` (SGP) wrote 16-bit line and pixel colours as low byte, high
  byte: on the PPC the gold border of the hover help came out green.
  → Bytes taken from the colour in memory order (LineDraw, PixelDraw,
  Draw*Run).
- Symptom of a missed site: credits text rendered as "AAAA…" on the Mac,
  correct on the little-endian host build.
- The GCC/PPC layout of the on-disk structs matches MSVC's default
  packing (natural alignment); only the byte order differs.

## Data and text

- **The German GOG 1.12.1 exe has newer text than the source release**
  (Build 01.20.17 vs. "Build 04.12.02"): "Ironman" instead of "Mit
  Zeitlimit", German Ironman messages where the source has English.
  86 of 2,227 German literals are not found verbatim in the exe (most
  differ only in line breaks or are demo texts). → Visible ones replaced
  behind JA2_PPC; full sync open (todo).
- **Sound formats**: music (`Music.slf`) is PCM 22 kHz stereo 16-bit;
  `Sounds.slf` PCM 8/16-bit, 11–44 kHz; `Speech.slf`, `Npc_Speech.slf`
  and most of `BattleSnds.slf` are **IMA ADPCM** (format 0x11, 4-bit,
  22 kHz). The Miles subset handles PCM only so far.
- Music is streamed by Miles from the SLF library through a raw Win32
  handle (`"\\\\<handle>"` filename trick in `SoundPlayStreamedFile`).
  The handle is shared with FileMan; `sgp_mss.c` seeks absolutely for
  every read.
- `Intro.slf` movies are Smacker SMK2/SMK4 at 15 fps; the port's decoder
  is bit-identical to FFmpeg (`tools/smktest.c`).

## Platform (Mac OS 9, Retro68, SDL fork)

- Retro68 stdio refills only 1 KB per File Manager call; a 64 KB
  `setvbuf` on library files cut the menu music load from 10.4 s to
  1.2 s and enabled full-rate movies (Phase 0/1).
- The SDL fork's event pump called `WaitNextEvent(sleep=1)` per poll
  (50 ms per frame). Fixed by `retro68/patches/sdl2macos9/0001-*.patch`
  (0.04 ms).
- LaunchAPPL's `execute_binary` returns after 45 s while the app keeps
  running; `tools/machw.py` polls `JA2AUTOTEST.log`.
- QEMU boots sometimes stop with "ATI Video Accelerator, Fehler 41" before
  the game starts; `tools/os9-emu.sh reset` and a rerun fix it.

## Original-code pitfalls found in Phase 2

- `InitializeGameVideoObjects` (save buffer, extra buffer) is called from
  `InitTacticalEngine` in `Tactical/Overhead.c`. A stand-in that skipped
  it made the main menu crash in `RestoreExternBackgroundRect` (NULL
  buffers). Stand-ins must run the ported parts of the original body.
- `InitNewGame` drives the screen flow (`SetPendingNewScreen(LAPTOP_SCREEN)`,
  `gubScreenCount`); without it the game stays on INIT_SCREEN after the
  intro.
- `LoadAllItemNames` opens `BINARYDATA\ITEMDESC.EDT` three times per item;
  this is the bulk of the startup time (below).

## Original-code pitfalls found in Phase 3

- The laptop reads soldiers through `MercPtrs[]` and the team ranges in
  `gTacticalStatus` (`PrintNumberOnTeam`); both are set by `InitOverhead`.
  A stand-in `InitTacticalEngine` left them NULL (crash on laptop entry).
  → Overhead.c is ported; its `InitTacticalEngine` runs the ported steps.
- The AIM merc page draws item pictures from `guiGUNSM`/`guiP*ITEMS`,
  loaded by `InitializeTacticalInterface` (Interface.c), not by the laptop.
- The laptop clock ("Tag 1, 01:00") and every daily/hourly strategic event
  (Speck's mail, Bobby Ray restocks, insurance, mines) come from
  `SetupNewStrategicGame` in `strategicmap.c`; with its stand-in the clock
  string stayed empty.
- Hiring needs a real soldier: `TacticalCreateSoldier` →
  `CreateSoldierCommon` → `EVENT_InitNewSoldierAnim` reads the animation
  profiles (`InitAnimationSystem`) and `CreateSoldierPalettes` the palette
  replacements (`LoadPaletteData`). With both loaded a 1-day AIM hire for
  Gus works on the host ($45,000 − $15,320, Personnel shows him in
  transit).
- Which AIM mercs start "on assignment" is rolled in `InitNewGame`
  (`StartSomeMercsOnAssignment`, 5 % per experience level), and the
  random numbers consumed before it depend on frame timing. A start seed
  does not make that repeatable; the `seed N` script command right before
  the intro is skipped does.
- Host runs started in parallel share the bundle's `Data/Temp`; the
  laptop's `finances.dat` then collects the deposits of two games ($90,000
  instead of $45,000). Run host instances one at a time per bundle.

## Measurements

| What | Where | Result |
|---|---|---|
| Main menu event pump before/after SDL patch | PowerBook | 50 ms → 0.04 ms per frame |
| Intro movies, native Smacker (Phase 1 shell) | PowerBook | 14.4–14.9 fps of 15, no audio drops |
| Intro movie, original Cinematics.c on SGP | QEMU | 14.2 fps of 15, no audio drops |
| Startup to splash | QEMU | ~2.3 s to frame 1, then ~11 s in `InitializeJA2` (item names) |
| Full present (blit + update) | PowerBook | 11–21 ms + 19–37 ms per frame (Phase 0) |
| Laptop frame, full present | PowerBook | 61 ms mean (blit 11.4 + present 20.2), 16 fps |
| Laptop frame, changed rectangles only | PowerBook | 6 ms mean, 164 fps |
| Laptop program-open animation (18 frames) | PowerBook | 0.61–0.64 s → 0.18–0.26 s |
| Same animation, GOG 1.12.1 under Wine | Linux host | ~0.05 s (3 frames of a 60 fps capture) |
| Launch → main menu (init 13.2 s → 4.7 s) | PowerBook | 16.7 s → 7.5 s (own read buffer, 2026-10-29) |
| Intro skipped → laptop | PowerBook | 1.5 s → 0.9 s |
| Laptop program load after the animation | PowerBook | Finanzen 573 → 388 ms, Personal 536 → 265 ms (file access 110–170 ms) |
| Map screen → Omerta loaded (Space to tactical screen) | PowerBook | 8.4 s (phase4-omerta, 2026-12-02) |
| Tactical idle in Omerta, uncapped (profile build) | PowerBook | 6.2 ms mean, p95 9.2 ms; present 1.0 ms |
| Tactical scrolling with the arrow keys | PowerBook | 19.4 ms mean, p95 39.5 ms; present 7.6 ms mean, 12.2 ms p95 |
| Tactical idle after scrolling (tree-heavy view, 3D cursor) | PowerBook | 14.4 ms mean, p95 17.1 ms; present 9.2 ms |
| Free memory in the 32 MB partition, Omerta loaded | PowerBook | 3.7 MB in tactical, 2.7 MB minimum during the map load |

## Comparison with Windows (Phase 2)

`tools/compare_screens.py`, 5 bits per channel, one step tolerance:

| Screen | Match | Remaining difference |
|---|---|---|
| Main menu, hover, return | 100 % (host) | – |
| Game options | 100 % (QEMU) | – |
| Options | 98.4 % | volume sliders (the reference's saved `Ja2.set`) |
| Credits | 96–99 % | scroll position at capture time |

## Sound byte order (2026-10-29)

- Main-menu button clicks sounded like static on the PowerBook. The swap
  of 16-bit PCM samples sat in soundman.c's `SoundProcessWAVHeader`, whose
  only call is commented out in the original; Miles played little-endian
  data natively, so nothing else converted it. → `sgp_mss.c` swaps a copy
  in `AIL_set_named_sample_file` (the cache hands out the same image on
  every play). 8-bit sounds, music streams and IMA speech were correct.

## Laptop window animation (2026-10-29)

- The title bar that zooms from the program icon to the window
  (`DisplayTitleBarMaximizeGraphic`, laptop.c) moves one of 18 steps per
  game-loop frame, without a timer, on Windows too. Its duration is the
  frame time: ~0.05 s on a current PC, ~0.6 s on the PowerBook, where every
  frame converted and copied the full 640x480 picture (~32 of 45 ms).
  → The software DirectDraw presents only the changed rectangles
  (`sgp_ddraw.c`, `sgp_sdl.c`); the laptop redraws the same small areas
  many times per frame, so covered rectangles are dropped and overlapping
  ones merged, else every animation step overflowed to a full present.
- The profiler's CSV (`JA2ProfShutdown`) had no caller since Phase 2; it
  is written by `SGPPlatformShutdown` after `WinMain` returns. The frame
  history holds 4096 frames.

## Loading times (2026-10-29)

- `CreateFile` gave every file a 64 KB stdio buffer (for streaming). The
  game reads many files in small pieces at scattered offsets (the item
  texts: three opens and reads per item at startup); every read after a
  seek refilled 64 KB, about 90 MB of disk reads for a 280 KB file.
  → `sgp_win32.c` reads through its own buffer: 4 KB after an open or
  seek, 64 KB while reads continue sequentially, large requests direct.
- Still open: ~4,100 opens before the main menu, many of them probes
  (`FileExistsNoDB`, `CreateFile`'s existence check) that fail before the
  library lookup; the speech libraries' directories (SPEECH.SLF 6.4 MB)
  are read completely at startup, as on Windows.
- `tools/os9-emu.sh` skipped nothing for empty directories (`Data/Temp`
  after a host run) and aborted the deploy; fixed.

## Comparison with Windows (Phase 3)

QEMU (PPC) screenshots of `tests/autotest/phase3-laptop.txt` against the
same clicks in winref, `tools/compare_screens.py`:

| Screen | Match | Remaining difference |
|---|---|---|
| Mailbox, AIM home, AIM sort | 100 % | – |
| Files, history, personnel, finances (with hover help) | 100 % | – (99.8 % before the `line.c` fix) |
| AIM index | order identical (MSVC `qsort`) | "Im Dienst" marks: random per game, as on Windows |
| AIM merc page, video conference | visual check | depends on the random availability of the merc |


## Platform update from the newer ports (m3.4, 2026-11-29)

PowerBook G3, same script and machine state, `b3227ac` vs. m3.4
(details and tables: docs/milestones/m3.4).

- **Present:** one `CopyBits` per changed rectangle from a PixMap over the
  RGB555 front buffer into the window port (RA2 PPC's path) instead of
  SDL_BlitSurface + UpdateWindowSurfaceRects: idle laptop frames per second
  +20–50 % (mailbox 1206 → 1476, files 448 → 597, AIM conference 67 → 100).
  The real screen (macdbg `screenshot`) is correct, colours included.
- **Yield interval:** `yield_ticks` 10/60/600 differ by < 5 % in the laptop,
  so RA2/Siedler 4's 600 buys JA2 nothing, and it starves MacDbgAgent: no
  WaitNextEvent for up to 10 s, macdbg's 8–10 s connect timeout fails
  mid-run. JA2 uses 60.
- **Startup:** launch → main menu 7.1 s (before 7.2–7.6 s, two runs each;
  one cold first run measured 8.3 s, so compare repeated runs only). The
  load yield every 12 ticks costs about 0.3 s (6.8 s without) and keeps the
  Finder and the agent responsive; kept.
- **Virtual memory:** on (Mac OS 9.2.2 default); code 2475 KB and data
  2469 KB held with `HoldMemory` (result 0).
- **Memory:** macdbg `mem_history`: 29.4 MB partition, 18.7 MB free on the
  difficulty screen; free memory falls during loading (pool chunks are kept),
  watched in docs/todo.md.
- **macdbg client:** `MDB_Init` costs nothing measurable; the live log,
  checkpoints, variables and `dbg_cmd` remote input work on the PowerBook
  and in the QEMU agent VM.


## Time passing and arrivals (m3.5, 2026-11-29)

- **No time passes in the laptop on Windows either:** `UpdateClock`
  (Game Clock.c) only advances on GAME_SCREEN and MAP_SCREEN. The player
  leaves the laptop for the map screen and compresses time there. Until
  Phase 5 the tests use the autotest `warp` (the original `WarpGameTime`,
  events processed) as the stand-in for that time compression.
- **Arrival needs squads and groups:** `MercArrivesCallback` puts the merc
  into a squad (`AddCharacterToAnySquad`, Tactical/Squads.c), and squads
  are movement groups (Strategic/Strategic Movement.c). With both stand-ins
  the merc stayed "Transit" forever; with Squads.c alone `GetGroup` returned
  NULL and `InitSquads` crashed. Both are ported now, with Strategic Merc
  Handler.c (daily merc update, contracts) and Strategic Event Handler.c
  (early-morning and NPC events). `GivenMvtGroupIdFindVehicleId` (Vehicles.c
  stand-in) returns -1, the original "no vehicle".
- **"Game just started" ends in tactical:** `gTacticalStatus.fDidGameJustStart`
  is cleared only when the tactical screen is first entered after the
  helicopter drop (gamescreen.c). While it is set, every hire gets the first
  day's arrival time (day 1, 07:00) and the chopper insertion; a M.E.R.C. hire
  on day 3 said "kommt am 1 um ca. 07:00". The autotest command `landed` does
  what gamescreen.c does, so later hires arrive the next day as on Windows
  (Haywire: "am 3. um ca. 19:00").
- **Quotes during a warp:** arrival and contract quotes start during the
  warp. The laptop runs the dialogue queue only on the AIM and M.E.R.C. pages,
  so on other pages the quote box froze half closed and blocked input.
  Entering the laptop from the map screen stops any speech
  (`EnterLaptop`), so `warp` now empties the queue and stops the speech
  afterwards (`JA2PPCTestAfterWarp`), as if the quotes had played on the map.
  Because no sector is loaded (`gWorldSectorX` 0), the first merc gets the
  north insertion instead of the chopper one and his arrival quote plays;
  Phase 4 (Omerta loaded) brings the original helicopter path back.
- **Random availability after daily updates:** with `MercDailyUpdate` ported,
  mercs go on and off assignment each day, as on Windows. With `seed 1`,
  Biff is "nicht da" on day 3, so `phase3-time.txt` hires the next
  M.E.R.C. merc, Haywire.
- Still stand-ins on these paths: `HandleUnhiredMercImprovement`/`Deaths`
  (Campaign.c: unhired mercs' stats and deaths over the days),
  `DailyMoraleUpdate` and `HandleMoraleEvent` (Morale.c), the map screen's
  waiting-list queue (`AddSoldierToWaitingListQueue`), Strategic Pathing
  (merc paths), town reputation and creature events.


## Phase 3 exit against Windows (m3.6, 2026-11-30)

- **Modal notices stop scripts silently:** the insurance contract page
  shows "Ihre Söldner kommen nicht in Betracht" when no A.I.M. merc is
  hired. Unconfirmed, it swallowed every later click of `phase3-sites.txt`
  on both systems, so equal-but-wrong shots matched 100 %. Read the shots
  of a new script once; matching Windows is not enough.
- **IMP is random in the original:** the two skills (`Random` in IMP
  Compile Character.c) and the steel helmet (`PreRandom(100) < wisdom`,
  IMP Confirm.c). Windows cannot be seeded, so these differ from winref;
  `seed 2` before the character is compiled makes host and Mac roll alike.
- **`IMP.dat` byte order confirmed:** the Mac's and Windows' files for the
  same answers differ only in those rolled bytes (4 of 724).
- Windows writes `IMP.dat` into `Data\`, as the port does.

## Tactical layer (Phase 4, 2026-11-30)

- **The whole remaining game compiles at once:** the tactical, AI and
  strategic files depend on each other too tightly to bring in one by one
  (`gamescreen.c` reaches into nearly every module), so all remaining
  `.c` files of TileEngine, Tactical, TacticalAI and Strategic plus
  `gamescreen.c`, `Loading Screen.c`, `SaveLoadGame.c`, `SaveLoadScreen.c`
  and five Utils files came in together (126 files). `ja2_ppc_unported.c`
  now holds only the autotest hooks, `AniEditScreen` (editor) and the
  registry stub. `Tactical/PATHAI.C` and `QARRAY.C` have an uppercase
  `.C` and need the `JA2_UPPERCASE_C` list, or the Mac link misses
  `PlotPath`/`FindBestPath`.
- **Byte order of the map formats:** every load site of `LoadWorld` and
  its helpers swaps explicitly (behind `JA2_PPC`, size asserts beside
  them): `.jsd` structure files (header, aux tile data, each
  `DB_STRUCTURE` and its tiles, `SwapStructureDataLE`), tileset counts
  (`WorldDat.c`), the map header (the major version is a `FLOAT`:
  `SGPSwapLE32Bytes`), per-tile heights and type indices, lights
  (`LIGHT_SPRITE`, `.lht` templates), `MAPCREATE_STRUCT`, world items
  (`SwapWorldItemLE`, `SwapObjectTypeLE` with the union picked by the item
  class: bomb, gun ammo or money), soldier placements
  (`SwapBasicSoldierCreateLE`, `SwapSoldierCreateLE`), exit grids, doors,
  schedules, ambience and edge points. Host and PPC struct sizes match
  (e.g. `SOLDIERCREATE` 1040, `WORLDITEM` 52, `OBJECTTYPE` 36).
- **Blitters:** all 45 16-bit-destination blitters of
  `vobject_blitters.c` and the 8 asm blocks of `renderworld.c` are C now,
  each checked against the original assembly (compiled with
  `clang -m32 -fasm-blocks`) on 20000 random cases with 0 mismatches.
  Quirks kept: the obscured trans-shadow blitter reads an uninitialised
  line flag in the asm (the port starts it at `(y + top skip) & 1`, so
  the obscured checkerboard stays aligned to screen rows); clipped ETRLE
  blitters skip by the asm's rules. The ETRLE hit test in
  `Interactive Tiles.c` and `FPMult32` in `LOS.c` (64-bit multiply) were
  asm too.
- **Prototype mismatches MSVC accepted:** `DeleteStructureFromTile`,
  `HandleAirRaidEndTurn`,
  `ResetAssignmentsForMercsTrainingUnpaidSectorsInSelectedList`; declared
  as defined behind `JA2_PPC` (a PPC call through the wrong prototype
  passes arguments in the wrong registers).
- **Busy waits on the game clock:** `BeginLoadScreen` (strategicmap.c)
  spins on `guiBaseJA2Clock` until the load screen has been up long
  enough. The Mac clock is a Time Manager task and runs, but the host's
  timers ran only from the message pump, so the host hung there; host
  timers are serviced by a thread every 1 ms now (`sgp_win32_msg.c`).
- **Test hooks:** `check`/`waitcheck`/`state` read the tactical state and
  `move_at`/`click_at` click on the selected merc, the nearest seen enemy
  or a gridno (`ja2_test_hooks.h`, game side in `ja2_ppc_unported.c`),
  so combat scripts do not depend on where the camera is. `winref.sh run`
  replays the positions from a port run's log (`WINREF_POSITIONS`).
- **Fights depend on frame timing, not only on the seed:** with `seed 1`
  the landing is the same in every run, but when Gus spots the roof
  soldier, who gets the interrupt and where the AI moves differ between
  host runs and QEMU (the game's sight and AI checks run per frame and per
  clock tick). Combat scripts wait for states (`waitcheck turnbased == 1`,
  `waitcheck team == 0`) and branch with `if` (surrender box, enemy in
  view); they never assume a fixed outcome. On the PowerBook (about 300
  frames per second against QEMU's 1400 in the same script time) the
  landing goes another way: everything up to Gus on the ground is
  pixel-identical to QEMU, then Gus hears a movement and the enemies take
  the first turn instead of his interrupt (2026-12-02).
  `phase4-combat.txt` passes on both.
- **Turn-based input is two clicks:** on button down in move mode the UI
  plans the path (`C_WAIT_FOR_CONFIRM`), the next release moves
  (`CONFIRM_MOVE_MODE`); on an enemy the first release aims
  (`CONFIRM_ACTION_MODE`), the second fires. The first click after the
  AI's turn can be taken by the UI message. The tactical UI polls the
  button state once per frame, so a press and release in the same frame
  is lost: `click_at` holds the button for 150 ms.
- **The AI offers surrender** when three or more enemies face fewer than
  four mercs and no militia (`DecideAction.c`), once per sector
  (`ENEMY_OFFERED_SURRENDER`); Gus alone in Omerta meets it. It shows a
  yes/no box on the enemy's turn.
