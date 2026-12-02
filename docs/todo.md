# To do

Sorted by category since 2026-11-29, as in Siedler 4 PPC: **1. Needed for
a running/playable port** and **2. Performance** are the main focus;
**3. Polish** (small deviations from the original) comes at the end;
**4. New features** not in the original come after that. The phases and
milestones of docs/plan.md stay the roadmap; each open item names its
phase or milestone in brackets. Finished work is kept by phase under
"Done" at the end. Evidence in brackets; details in findings.md.

## Start here (2026-11-29)

Phase 4 is done (m4.1–m4.4): on QEMU and the host since 2026-11-30, on
the PowerBook since 2026-12-02 (`phase4-omerta`, `phase4-landing`,
`phase4-combat` pass; Omerta pixel-identical to QEMU). Next: Phase 5
(map screen, travel) and the tactical scroll performance (section 2).
Phase 3 is done
(m3.6, 2026-11-30). Test paths now: host
`tools/regress.sh`, QEMU agent VM (`tools/os9-emu.sh agent-start`,
`tools/machw.py --target qemu-os9`), PowerBook (`tools/machw.py`), macdbg
debug channel (`dbg_cmd`, `wait_checkpoint`), Windows original
(`tools/winref.sh run`).

PowerBook state (2026-11-29): reachable through macdbg, agent 0.3.1,
project `ja2` selected; the JA2 folder holds the m3.4 build, `Ja2.ini`,
`Ja2.set`, `options.cfg` and `Data/` with all 23 SLF archives. The obsolete
`LaunchAPPLServer` (and its preferences) can be removed from the folder.

## 1. Needed for a running/playable port

### m3.4 platform update — done 2026-11-29 (docs/milestones/m3.4)

Open leftovers:

- [ ] `HoldMemory`/`UnholdMemory` are not reference-counted: two held
      blocks sharing a page edge unhold it when the first is freed (same
      as RA2 PPC). Harmless while the code/data hold covers it; round held
      buffers to whole pages if a hang with VM ever points there.
- [ ] macdbg `mem_history` warns "heap free memory keeps falling" during
      startup and the menus (25.9 → 18.7 MB free of 29.4 MB): loading plus
      pool chunks that are never returned. Watch it over a long laptop
      session; check the `SIZE` partition again with Phase 4 maps.
      With Omerta loaded (2026-12-02): 3.7 MB free in tactical, 2.7 MB at
      the lowest during the map load (profile CSV `free_kb`). Tight: check
      larger maps and a sector change before Phase 5 adds more; raise the
      `SIZE` partition if it drops below ~2 MB [Phase 4/5].
- [x] `display_mode=switch` on the PowerBook (2026-11-29): 640x480 full
      screen without menu bar, colours right, mode restored on quit
      (`phase3-time.txt` ran in it). Default still decided in Phase 8.
- [ ] Profile build (`JA2_PROFILE`) with the m3.4 changes: menu idle and
      laptop zones, the `yield` zone's share.

### Phase 3: laptop

- [x] Leaving the laptop into the map screen: works since Phase 4 (Escape,
      then Space starts the time compression and the helicopter drop);
      the Phase 3 scripts keep `warp`/`landed`, which are still valid.
- [ ] Port what the daily updates still miss: `Tactical/Campaign.c`
      (`HandleUnhiredMercImprovement`/`Deaths`), `Tactical/Morale.c`
      (`DailyMoraleUpdate`, `HandleMoraleEvent`), `Strategic Pathing.c`;
      the map screen's arrival list with Phase 5 [m3.6/Phase 5].
- [ ] A 1-day contract running out while in the laptop (the merc asks for
      a renewal through the dialogue queue): check once the map screen
      runs the quotes [Phase 5].
- [ ] Compare M.E.R.C., Speck's e-mail, arrivals and the broken-link page
      (M.E.R.C. server down) with Windows once the map screen passes time
      there [Phase 5].

### Phase 4: tactical (done 2026-11-30, PowerBook 2026-12-02)

- [x] **PowerBook acceptance** of m4.1–m4.4 (2026-12-02): all three
      scripts pass; up to the landing every shot matches QEMU 100 %, after
      it the fight differs by frame timing (findings.md). Profile in
      section 2, memory in m3.4 leftovers.
- [ ] Battle and ambience sounds by ear (QEMU has no usable sound out of
      the headless VM): gunshots, hits, the helicopter, birds/wind; the
      logs show no sound errors [m4.3/m4.4, Phase 7].
- [ ] Doors, picking up and dropping items, night lighting: not scripted
      yet (`click_at grid N` on a door or item, `check world_items`) [m4.3].
- [ ] The fight in `phase4-combat.txt` differs from Windows after the
      landing: winref cannot be seeded, so the enemies stand and act
      elsewhere. Compare a fight on Windows by hand, or seed through a save
      game once Phase 6 loads Windows saves [m4.4/Phase 6].
- [ ] Host link warns about size discrepancies of common symbols (e.g.
      `FactDescText`: 4 bytes in AimArchives.c, 2004 in QuestText.c):
      `-fcommon` tentative definitions with different sizes. Check each;
      the Mac link (no `-fcommon` warning) may place them differently [Phase 4].
- [ ] 8-bit-destination blitters and `Blt8BPPDataTo16BPPBufferFullTransparent`
      stay unported (no caller hit; the game draws into 16-bit surfaces).

### Later phases

- [ ] Phase 5 strategic, Phase 6 save games (Windows save
      compatibility), Phase 9 English build and Mac OS 8.6 test (see
      plan.md).
- [ ] Laptop temp files (`finances.dat`, `history.dat`, `files.dat`) are
      native-order on the Mac; swap them when Windows save games are
      supported, together with `IMP.dat` [Phase 6].
- [ ] `Compression.c` is a stub (no STI uses zlib so far); revisit if a
      compressed STI appears [Phase 4].
- [ ] Music streams share the SLF library handle with FileMan; confirm no
      read interferes (absolute seeks are in place) [Phase 7].

## 2. Performance (target 604/120)

- [ ] Tactical scrolling is over budget on the G3 (2026-12-02,
      `tests/autotest/phase4-profile.txt`, uncapped): idle 6.2 ms mean /
      9.2 ms p95, scrolling 19.4 ms mean / 39.5 ms p95 (present 7.6 ms),
      idle on a tree-heavy view 14.4 ms (present 9.2 ms). The profiler's
      `logic`/`render` zones are not wired into the game loop yet: add
      them around `RenderWorld`/the blitters first, then decide between
      a cheaper present and faster blitters [Phase 4/8].
- [ ] Remaining load cost is file opens: ~4,100 before the main menu.
      With the m3.4 probe cache launch → menu is 7.1 s (before 7.2–7.6 s);
      profile what the File Manager still costs (`ja2-profile`).
- [ ] Profile the menus with `menu-idle.txt` on the PowerBook.
- [ ] Scale the measurements to the 604/120 and confirm or raise
      docs/requirements.md; window or full screen as default [Phase 8].

## 3. Polish

- [ ] Compare the options screen with an identical `Ja2.set` on both
      sides (`machw.py --put`), so the volume sliders can be checked too.
- [ ] Sync `_GermanText.c`/`_Ja25GermanText.c` with the German 1.12.1
      exe: a tool that lists literals missing from `ja2.exe` and maps them
      to the exe's string at the same array position (86 candidates,
      most only line breaks).
- [ ] Verify German keyboard input (umlauts, `ß`, `#`, `+`) in a text
      field against Windows; the virtual-key table in `sgp_sdl.c` follows
      the German Windows layout, `English.c`'s translation table is the
      source's.
- [ ] System cursor: RA2 PPC found that `SDL_ShowCursor(0)` does not hide
      the arrow on the classic backend and also calls `HideCursor`; check
      that the arrow never shows over the game's own cursor in JA2 (one
      `HideCursor`/`ShowCursor` pair, AGENTS.md cursor rules).
- [ ] Control-click is the right button (one-button trackpad); the game
      still sees Control held. Decide whether to hide Control during the
      click (no other port does).
- [ ] `MessageBox` only logs; `ShutdownWithErrorBox` paths end silently.
      Show a Mac alert with the text (no other port has one yet).
- [ ] `skip_intros` in `options.cfg` has no effect any more; remove it
      or map it to the original flow.
- [ ] `WinMain` returns an uninitialised `Message.wParam` when the loop
      ends through `gfProgramIsRunning` (cosmetic, log only).
- [ ] VGA-out audio quirk on the PowerBook (no sound with VGA attached,
      also on the headphone jack): unresolved, user-side checks pending.

## 4. New features

- [ ] Optional full-screen mode (`display_mode=switch`) if Phase 8 keeps
      the window as default.

## Tools (m3.4)

- [x] Autotest commands `down`/`up`, `wait_log`, `file`, `expect_exit`;
      `record_input=1` writes the player's input to `JA2INPUT.txt` as a
      replayable script (2026-11-29). Not taken from RA2: `env`, `pointer`,
      `tick`, `trace` (no caller in JA2 yet).
- [x] `tools/machw.py --put`, `tools/host_run.sh --asan --build-only`.
- [x] `tools/regress.sh` + `tests/regress.txt` on the host build, which
      now runs the autotest scripts itself (`SGP_HOST_AUTOTEST`);
      `tools/playtest.sh` (QEMU `play` mode in `os9-emu.sh`),
      `.github/ISSUE_TEMPLATE/playtest-bug.yml`, `tools/hooks/pre-commit`
      (`git config core.hooksPath tools/hooks`).
- [ ] First real playtest session with `tools/playtest.sh` and a replay
      of its `JA2INPUT.txt` on the host (checks the recorder end to end).
- [ ] Host key names cover the common keys only (letters, digits, F1-F12,
      arrows, Escape/Return/Space/Tab/Backspace...); extend when a script
      needs more.

## Done

### Phase 0–2 (m0, m1.1, m1.2, m2.1)

- [x] Original game loop, screen table and menu screens on the Mac SGP.
- [x] Win32 messages/hooks/timers, Miles PCM subset, Smacker SDK, MSVC
      wide strings.
- [x] `.edt` text and `Ja2.set` byte order; pixelate blitter.
- [x] Old shell, SGP self-test and legacy laptop removed.
- [x] Host debugging harness `tools/host_run.sh`.
- [x] **Phase 2 on the PowerBook**: `phase2-menus.txt` passed on
      2026-10-29 (`.hw-out/phase2-menus`, 9 shots; found while setting up
      the milestones, the todo still said QEMU only). Button clicks heard
      clean (`listen-buttons.txt`).
- [x] **Startup time**: was 13.2 s of init on the PowerBook (64 KB
      refill per scattered read); now 4.7 s, menu 7.5 s after launch.

### Phase 3 (m3.1–m3.3)

- [x] Laptop files and the strategic/tactical files a new game needs
      (list in AGENTS.md "Laptop layer"); `prof.dat` and AIM bios swapped.
- [x] `phase3-laptop.txt` passes in QEMU and on the PowerBook; seven
      screens match the Windows reference (2026-10-29).
- [x] **Hiring**: Soldier Create/Add/Control, animation data, Assignments
      and Merc Contract ported; a 1-day AIM hire takes the money and the
      merc shows in Personnel (in transit). `phase3-hire.txt` passes on the
      PowerBook.
- [x] Sites on the host and the PowerBook vs. winref (2026-10-29): AIM
      links, Bobby Ray, funeral, florist gallery/order, insurance pages
      99.4-100 %; BSE/IMP test 16 screens 100 % on the host; MERC, Speck and
      BSE-results e-mails via `warp`. IMP.dat now little-endian.

### m3.5 time passing and arrivals (2026-11-29)

- [x] Strategic Merc Handler, Strategic Event Handler, Strategic Movement,
      Squads ported; a hired merc arrives in squad 1 in Omerta.
- [x] Insurance contract, Speck's e-mail, M.E.R.C. account and hire
      (Haywire, arrives the same evening); `phase3-time.txt` passes on the
      host and on the PowerBook (full screen).
- [x] Autotest `landed`; `warp` stops quotes started meanwhile.

### m3.6 Phase 3 exit (2026-11-30)

- [x] `phase3-sites.txt` confirms the insurance notice (before, every
      later click hit it, on both sides); `phase3-imp.txt` new. Sites
      99.4–100 %, IMP 100 % against winref on the PowerBook; `IMP.dat`
      identical except the rolled skills and helmet.
- [x] Stand-ins with a meaningful "none": no laptop file calls a 0/NULL
      stand-in directly; `WhoIsThere2` now `NOBODY`, `ClosestPC`
      `NOWHERE`.

### Phase 4 tactical on QEMU/host (m4.1–m4.4, 2026-11-30)

- [x] All remaining TileEngine, Tactical, TacticalAI and Strategic files
      plus gamescreen, load screen, save/load compiled (126 files); the
      stand-ins are gone.
- [x] Byte order of every map load site; the Z-buffer blitters and the
      `renderworld.c` asm in C, checked against the assembly.
- [x] Host timer thread (load screen busy-waits on the clock).
- [x] Autotest hooks `check`/`waitcheck`/`if`/`state`/`move_at`/
      `click_at` on Mac and host; `winref.sh run` replays positions.
- [x] `phase4-omerta`, `phase4-landing`, `phase4-combat` pass on QEMU
      and the host; Omerta 100 % against winref.

### Phase 7 (m7.1)

- [x] **IMA ADPCM** (format 0x11) in `sgp_mss.c`, bit-identical to FFmpeg
      (`tools/imatest.c`); `Tactical/GAP.C` ported (speech + lip sync).
- [x] Listened on the PowerBook (owner, 2026-10-29): AIM speech clear,
      right pitch, tempo, volume and lip sync; menu/option clicks clean
      after the 16-bit swap fix.

### m3.4 platform update (2026-11-29)

- [x] SDL patches 0002/0003, `yield_ticks` (60: 600 starves macdbg),
      load yield, profiler zone `yield`.
- [x] `HoldMemory` for code/data and Sound Manager buffers under VM.
- [x] `fsRdPerm` read-only opens, file probe cache, folder listings.
- [x] Pooled allocator `sgp_alloc.c`.
- [x] CopyBits present (+20–50 % laptop frames/s on the PowerBook), front
      buffer screenshots, optional `display_mode=switch`.
- [x] Intro still 14.9 fps without audio drops on the new present path.
- [x] macdbg debug channel (`ja2_macdbg.c`): live log, checkpoints per
      screen, variables, `dbg_cmd` with the autotest commands, memory
      history, optional function profiler (`JA2_MACDBG_PROFILE`).
- [x] QEMU VM with MacDbgAgent as macdbg target `qemu-os9` (project
      `ja2-qemu`), `regress.sh --emu`, `EMU_WRITE_BASE` guard,
      `winref.sh run SCRIPT`, `key <name> <ms>`.

### Phase 8 (so far)

- [x] Present only dirty rectangles (2026-10-29): laptop on the
      PowerBook from 16 to ~160 frames/s, program-open animation from
      ~0.62 s to ~0.2 s (Windows under Wine: ~0.05 s).
- [x] Loading: own read buffer in `sgp_win32.c` (startup init 13.2 →
      4.7 s, laptop program loads −30 to −50 %, PowerBook).
