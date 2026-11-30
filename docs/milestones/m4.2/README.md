# m4.2 — Mercs in the sector (2026-11-30)

**Emulator and host only: the PowerBook was off. Acceptance on the
PowerBook G3 is still to do** (docs/todo.md).

After the helicopter drop, Gus stands in Omerta. His portrait, his gun
and the team panel are at the bottom, his name and health bar are above
him, and the radar map is on the right. He says "Ich nehme Feinde wahr" and
sees the soldier on the roof. The interrupt ("UNTERBRECHUNG!") starts the
turn-based fight; the enemy's first shot draws its tracer. Soldiers,
animations (`.jsd` structures, animation surfaces) and the interface
panels run from the original code.

Script: `tests/autotest/phase4-landing.txt`. QEMU (Mac OS 9.2.2) and host:
`result=pass`.

| Screen | Match against Windows |
|---|---|
| Gus landed (`t_heli1`) | 95.3 %: on Windows his quote box is still up and the cursor shows the move cursor |
| Later pictures | Differ: Windows cannot be seeded, so the enemies stand elsewhere and the fight goes another way (on Windows an enemy south of the sandbags opens fire) |

![](qemu-01-gus-landed.png) ![](qemu-02-interrupt.png)

Windows | QEMU | differences:

![](compare-ref-landed.png)
