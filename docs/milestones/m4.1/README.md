# m4.1 — The first tactical map: Omerta (A9) (2026-11-30)

**PowerBook G3 (2026-12-02):** `phase4-omerta.txt` passes (154 s); the
map screen, the helicopter and Omerta with the tactical help are 100 %
identical to QEMU. Map screen → Omerta loaded takes 8.4 s.

![](pb-01-omerta-help.png)

The rest of the original game is compiled in at once: all remaining files
of TileEngine, Tactical, TacticalAI and Strategic, plus `gamescreen.c`,
the load screen and save/load (126 files, commit 8b4e5f4). From the
laptop, Escape opens the map screen and Space starts time compression.
With Gus hired, the original `HandleTimeCompressWithTeamJackedInAndGearedToGo`
then loads A9 Omerta, plays the helicopter drop and shows the tactical
help, as on Windows.

Build: `retro68/build-german-debug`. Scripts: `tests/autotest/phase4-omerta.txt`
(up to the tactical help) and `tests/autotest/phase4-landing.txt` (help
closed, helicopter, landing, interrupt).

| Where | Result |
|---|---|
| QEMU mac99, Mac OS 9.2.2 (`tools/machw.py --target qemu-os9`) | both scripts `result=pass` |
| Host (`tools/host_run.sh`) | both scripts `result=pass` |

What it took (docs/findings.md "Tactical layer"):

- Byte swaps at every map load site: structure files (`.jsd`), tilesets,
  the map header, tile heights, lights, map info, world items, soldier
  placements, exit grids, doors, schedules, ambience and edge points.
- All 45 Z-buffer and tactical blitters of `vobject_blitters.c` and the 8
  asm blocks of `renderworld.c` ported to C, each checked against the
  original assembly on 20000 random cases with no mismatch.
- A host timer thread: `BeginLoadScreen` busy-waits on the game clock.

## Against Windows

Same script under Wine (`tools/winref.sh run tests/autotest/phase4-landing.txt`),
compared with the QEMU pictures (`tools/compare_screens.py`):

| Screen | Match |
|---|---|
| Laptop after hiring, map screen, map screen help closed | 100 % |
| Omerta with the tactical help (helicopter on its way) | 100 % |
| Omerta, help closed | 99.3 %: the helicopter's shadow is further on Windows (the emulator runs slower) |

![](qemu-01-map.png) ![](qemu-02-omerta-help.png) ![](qemu-03-omerta.png)

Windows | QEMU | differences (helicopter shadow, timing):

![](compare-ref-omerta.png)
