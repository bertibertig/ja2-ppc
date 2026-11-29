# m1.2 — SGP core and video layer (2026-10-28)

Phase 1 exit. `5f041b5` (files, SLF libraries, containers, random, timer,
debug) and `1630665` (STCI/PCX/TGA, video objects and surfaces, software
DirectDraw with flip chain, the 2D blitters ported from the x86 assembly).

Build: `retro68/build-german-debug`, script `sgp-video.txt` (the SGP
self-test, replaced in Phase 2 by the original screens).

## PowerBook G3 Lombard (Mac OS 9.2.2)

`result=pass`: the main-menu background and button frames drawn through
video objects, blitters and the flip chain.

![](powerbook-01-sgp-video.png)
