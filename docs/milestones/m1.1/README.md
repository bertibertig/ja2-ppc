# m1.1 — Intro movies (2026-10-28)

`ee8f709`: the intro movies play natively from `Intro.slf` with the port's
Smacker decoder (`retro68/Smacker/smacker.c`, video and audio byte-identical
to FFmpeg, `tools/smktest.c`). Replaces the earlier QuickTime/MPEG-1
conversion (5–7 fps).

Build: `retro68/build-german-debug`, script `tests/autotest/intro.txt`.

## PowerBook G3 Lombard (Mac OS 9.2.2)

`result=pass`. `Video: stats` from the log:

| Movie | Frames | fps (of 15) | Late | Audio dropped |
|---|---|---|---|---|
| REBEL_CR | 187 | 14.4 | 6 | 0 |
| OMERTA | 671 | 14.5 | 18 | 0 |
| PRAGUE_CR | 185 | 14.9 | 1 | 0 |

![](powerbook-01-intro-rebel.png)

At that time the movies ran in the Phase 1 shell straight into the window;
since Phase 2 they go through the original `Cinematics.c` into the frame
buffer (findings.md, Measurements).
