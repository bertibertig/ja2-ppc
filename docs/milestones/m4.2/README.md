# m4.2 — Mercs in the sector (2026-11-30)

**PowerBook G3 (2026-12-02):** `phase4-landing.txt` passes (232 s); up to
Gus on the ground every shot is 100 % identical to QEMU. Then the fight
goes another way, as between host and QEMU: the PowerBook runs about 300
frames per second against QEMU's 1400, and the sight checks run per frame,
so Gus hears a movement ("Psst! Ich hör' was, Woody.") and the enemies
move first instead of his interrupt (docs/findings.md).

![](pb-01-gus-landed.png)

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
