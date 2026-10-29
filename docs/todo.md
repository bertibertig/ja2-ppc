# To do

Sorted by priority. Evidence in brackets; details in findings.md.

## Now (finish Phase 2)

- [ ] **Run Phase 2 on the PowerBook**: `tests/autotest/phase2-menus.txt`
      via `tools/machw.py`; listen for menu music and button clicks; record
      startup time, menu fps and intro fps. Phase 2 was tested in QEMU only.
- [x] **Startup time**: was 13.2 s of init on the PowerBook (64 KB
      refill per scattered read); now 4.7 s, menu 7.5 s after launch.
- [ ] Compare the options screen with an identical `Ja2.set` on both
      sides, so the volume sliders can be checked too.

## Phase 3: laptop

- [x] Laptop files and the strategic/tactical files a new game needs
      (list in AGENTS.md "Laptop layer"); `prof.dat` and AIM bios swapped.
- [x] Autotest `tests/autotest/phase3-laptop.txt` (new game, help, mail,
      web, AIM index and merc page, video conference, files, history,
      personnel, finances): passes in QEMU; seven screens match the
      Windows reference at 100 %.
- [x] `phase3-laptop.txt` on the PowerBook: passes; the seven screens
      match Windows at 100 % (2026-10-29).
- [x] **Hiring**: Soldier Create/Add/Control, animation data, Assignments
      and Merc Contract ported; a 1-day AIM hire takes the money and the
      merc shows in Personnel (in transit). `tests/autotest/phase3-hire.txt`
      passes on the PowerBook (not compared with Windows: its random
      rolls cannot be seeded).
- [ ] After a hire: arrival (`EVENT_DELAYED_HIRING_OF_MERC`), the
      leaving-the-laptop path into the map screen (Phase 5 stand-in),
      MERC hiring after Speck's e-mail, insurance contract.
- [x] Sites on the host and the PowerBook vs. winref (2026-10-29): AIM
      links, Bobby Ray ("In Arbeit" until Drassen airport, Phase 5),
      funeral, florist gallery/order, insurance pages 99.4-100 %; BSE/IMP
      test 16 screens 100 % on the host (skills are random); MERC, Speck and
      BSE-results e-mails via `warp`. IMP.dat now little-endian.
- [ ] **IMP part of `phase3-sites.txt` on the PowerBook** matches only
      36 % (title area differs from impform on): look at `.hw-out/sites`
      shots; probably the script drifts (timing), not the game.
- [ ] Walk the remaining sites against winref: MERC (after Speck's mail,
      day 2-3), Bobby Ray (bookmark after a hire), IMP (questionnaire,
      portraits, voices, `IMP.dat` via `SwapMercProfileLE`), funeral,
      florist, insurance, broken link; e-mail with attachments/pages.
- [ ] Time passing in the laptop: hourly/daily events (`Hourly Update.c`,
      `Strategic Event Handler.c` stand-in), Speck's e-mail on day 2-3.
- [ ] Review generated stand-ins whose `0` result means something on the
      laptop paths (e.g. `WhoIsThere2` should be `NOBODY`).
- [ ] Laptop temp files (`finances.dat`, `history.dat`, `files.dat`) are
      native-order on the Mac; swap them when Windows save games are
      supported (Phase 6), together with `IMP.dat`.

## Sound (Phase 7, next: moved ahead of Phase 4 on 2026-10-29)

- [x] **IMA ADPCM** (format 0x11) in `sgp_mss.c`: samples decoded at
      load, streams per buffer; bit-identical to FFmpeg (`tools/imatest.c`,
      mono and stereo). `Tactical/GAP.C` ported (speech + lip-sync gaps).
      AIM speech streams play on the PowerBook (log; 2026-10-29).
- [x] Listened on the PowerBook (user, 2026-10-29): AIM speech clear,
      right pitch, tempo, volume and lip sync (`listen-aim-speech.txt`);
      menu/option button clicks clean after the 16-bit swap fix
      (`listen-buttons.txt`).
- [ ] Ambience, random sounds, battle sounds as samples: need tactical
      maps (Phase 4); the IMA sample path is checked only by `imatest`.
- [ ] Check `SoundPlayRandom`/ambience once tactical maps load.
- [ ] Music streams share the SLF library handle with FileMan; confirm no
      read interferes (absolute seeks are in place).

## Text

- [ ] Sync `_GermanText.c`/`_Ja25GermanText.c` with the German 1.12.1
      exe: a tool that lists literals missing from `ja2.exe` and maps them
      to the exe's string at the same array position (86 candidates,
      most only line breaks).
- [ ] Verify German keyboard input (umlauts, `ß`, `#`, `+`) in a text
      field against Windows; the virtual-key table in `sgp_sdl.c` follows
      the German Windows layout, `English.c`'s translation table is the
      source's.

## Graphics

- [ ] 74 blitters still log "not ported yet" (Z-buffer, tactical,
      8-bit destination). Port each when its first caller arrives
      (Phase 4), against the assembly.
- [ ] `Compression.c` is a stub (no STI uses zlib so far); revisit if a
      compressed STI appears.

## Performance (target 604/120)

- [x] Present only dirty rectangles (2026-10-29): laptop on the
      PowerBook from 16 to ~160 frames/s, program-open animation from
      ~0.62 s to ~0.2 s (Windows under Wine: ~0.05 s).
- [x] Loading: own read buffer in `sgp_win32.c` (startup init 13.2 →
      4.7 s, laptop program loads −30 to −50 %, PowerBook).
- [ ] Remaining load cost is file opens: ~4,100 before the main menu,
      many failing existence probes before the library lookup; 110-170 ms
      per laptop program. Profile the File Manager share on the PowerBook.
- [ ] Movies: frames now go through the frame buffer and the normal
      present path (original behaviour); measure on the PowerBook against
      the Phase 1 direct-to-window path (14.4–14.9 fps).
- [ ] Profile the menus with `menu-idle.txt` on the PowerBook.

## Platform details

- [ ] Control-click is the right button (one-button trackpad); the game
      still sees Control held. Decide whether to hide Control during the
      click.
- [ ] `MessageBox` only logs; `ShutdownWithErrorBox` paths end silently.
      Show a Mac alert with the text.
- [ ] `skip_intros` in `options.cfg` has no effect any more; remove it
      or map it to the original flow.
- [ ] `WinMain` returns an uninitialised `Message.wParam` when the loop
      ends through `gfProgramIsRunning` (cosmetic, log only).

## Later phases

- [ ] Phase 4 tactical, Phase 5 strategic, Phase 6 save games (Windows
      save compatibility), Phase 9 English build and Mac OS 8.6 test
      (see plan.md).
- [ ] VGA-out audio quirk on the PowerBook (no sound with VGA attached,
      also on the headphone jack): unresolved, user-side checks pending.

## Done in Phase 2 (for reference)

- [x] Original game loop, screen table and menu screens on the Mac SGP.
- [x] Win32 messages/hooks/timers, Miles PCM subset, Smacker SDK, MSVC
      wide strings.
- [x] `.edt` text and `Ja2.set` byte order; pixelate blitter.
- [x] Old shell, SGP self-test and legacy laptop removed.
- [x] Host debugging harness `tools/host_run.sh`.
