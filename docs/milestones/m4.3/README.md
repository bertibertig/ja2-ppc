# m4.3 — Movement, items, lighting, ambience (2026-11-30)

**PowerBook G3 (2026-12-02):** `phase4-combat.txt` passes (246 s): path
and AP cost on the first click, Gus walks on the second, the inventory
shows his 8 items. Sound by ear is still to do.

![](pb-01-moved.png) ![](pb-02-inventory.png)

Script: `tests/autotest/phase4-combat.txt`, turn 2 (after the AI's turn).
QEMU (Mac OS 9.2.2) and host: `result=pass`.

- **Movement:** the first click on a tile two to the west shows the path
  and the action points at the cursor, the second click sends Gus there,
  as in the original turn-based UI (`Turn Based Input.c`). He walks from
  gridno 4871 to 4868 and pays 6 AP (25 → 19).
- **Items:** a right click on his portrait opens the single-merc panel:
  attributes, the 8 items he arrived with (gun, ammo, armour, first-aid
  kit…), weight and camouflage. The shot enemy drops his things (the
  "MAG"/"KASTEN" labels in m4.4). Omerta's 10 world items load with the
  map (`SwapWorldItemLE`).
- **Lighting:** day light level 5 at 07:00 (`state light_level`); no
  light sprites are on by day. The obscured blitter draws the soldier
  behind the wall as a silhouette (inventory picture, left).
- **Ambience:** the map's 10 ambience records load (`check ambients >= 1`).
  The logs show the tactical music and speech streams and no sound
  errors. Nobody has listened yet: the QEMU VM has no audio output.

Not scripted yet: doors, picking up and dropping items, night.

![](qemu-01-turn2.png) ![](qemu-02-path.png) ![](qemu-03-moved.png)
![](host-04-inventory.png)
