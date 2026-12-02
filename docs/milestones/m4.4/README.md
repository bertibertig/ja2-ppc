# m4.4 — Combat against the AI; Phase 4 exit (2026-11-30)

**PowerBook G3 (2026-12-02):** `phase4-combat.txt` passes: Gus aims
(TORSO), hits (enemy life 140 → 106), ends the turn, the AI moves, and his
second shot kills one of the three enemies. Phase 4 is accepted. Tactical
frame times (profile build): idle 6.2 ms mean, scrolling 19.4 ms mean /
39.5 ms p95, over the budget (docs/todo.md section 2).

![](pb-01-shot.png)

Script: `tests/autotest/phase4-combat.txt`: the whole Phase 3 start
(new game, hire Gus), the map screen, the helicopter drop into Omerta,
then the fight. QEMU (Mac OS 9.2.2): `result=pass` in three runs; host:
`result=pass`.

1. Gus spots the soldier on the roof; "UNTERBRECHUNG!" gives him the
   interrupt (turn-based, the player's team).
2. Over the enemy the cursor turns into the crosshair with the enemy's
   state ("GESUND"); the first click aims (the hit-chance circle with
   "TORSO"), the second fires: AP 25 → 16, ammo 30 → 29. On QEMU the
   burst kills the soldier, who drops his magazine and gear.
3. `d` ends the turn; "SPIELZUG GEGNER": the AI moves its soldiers. With
   three enemies against one merc it offers surrender once ("Ergeben?",
   `DecideAction.c`), as the original does; the script answers no.
4. "SPIELZUG SPIELER" again: Gus walks (m4.3) and fires again if an enemy
   is still in sight.

The autotest checks the game state at each step (`check`, `waitcheck`,
`if`, `state`; `click_at enemy` clicks wherever the nearest seen enemy
stands).

## Against Windows

The map and the landing match Windows (m4.1: 100 %). The fight itself
cannot be compared picture by picture: Windows cannot be seeded, so its
enemies stand elsewhere and act differently (on Windows an enemy south of
the sandbags opened fire on the landing). Even the port's own runs differ
between QEMU and the host, because when Gus spots the enemy depends on the
frame timing; the scripts therefore wait for game states, not for times.

## Sound

The battle sounds (shots, hits) go through the same sample path as the
laptop's ADPCM speech (m7.1). The logs show no sound errors, but nobody
has listened: the QEMU VM has no audio output. This is open for the
PowerBook.

![](qemu-01-aim.png) ![](qemu-02-aimed.png) ![](qemu-03-shot.png)

QEMU, another run: the AI's turn, the soldier (red) who is about to offer
surrender:

![](qemu-04-enemy-turn.png)

Host: the surrender offer:

![](host-04-enemy-turn-surrender.png)
