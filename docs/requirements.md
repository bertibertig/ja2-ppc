# System requirements

What the Mac needs to run JA2 PPC, derived from the Windows original's
requirements and the work the port does in place of Windows, DirectX and
the PC hardware. The values are a **plan until Phase 8** (docs/plan.md):
then they are confirmed or raised by measurement on the PowerBook G3
(`ja2-profile`), and this file says which values are measured.

## Windows original

| | Original release (1999, box) | GOG 1.12.1 (readme.txt) |
|---|---|---|
| OS | Windows 95/98 | Windows 98/ME/2000/XP |
| CPU | Intel Pentium 133 MHz | Pentium 233 MHz |
| RAM | 32 MB | 32 MB |
| Disk | 373 MB (rest from CD) | 1 GB |
| Video | SVGA, DirectX | 4 MB, DirectX 6.0 |

The game itself is 2D only: DirectDraw 2, 640x480 at 16 bits, no Direct3D
(docs/plan.md, "Rendering").

## Mac OS (PowerPC), planned

| | Minimum | Recommended |
|---|---|---|
| OS | Mac OS 8.6 | Mac OS 9.2.2 |
| CPU | PowerPC 604 120 MHz (or 603e ≥160 MHz with L2 cache) | PowerPC G3 266 MHz or faster |
| RAM (physical) | 64 MB | 128 MB |
| App memory partition | 32 MB (`SIZE` in `ja2_mac.r`; reviewed with the pooled allocator and Phase 4 maps) | |
| Display | 800x600 at thousands of colors (the 640x480 window plus the menu bar) | 1024x768 at thousands |
| VRAM | 1 MB (only the screen; all game surfaces are in main memory) | 2 MB or more |
| Disk | ~1 GB (the complete `Data/` tree, 930 MB) on HFS or HFS+ | |
| Sound | Sound Manager 3.x, 16-bit | |
| Input | mouse (Control-click = right click), keyboard | two-button USB mouse |

Acceptance machine: PowerBook G3 "Lombard" (333 MHz G3, ATI Rage LT Pro,
1024x768 LCD, Mac OS 9.2.2). Smoke tests: QEMU (G3, 9.2.2) and DingusPPC
(Power Mac 7600/120, 604, 64 MB, 8.6), which is the minimum machine.

## Why these values

- **CPU:** a 604/120 matches a Pentium 133 in integer throughput. A 603e
  at 100–120 MHz (16 KB caches, often no L2) is clearly slower and is not
  a target. The G3/333 numbers below must therefore become roughly 3x
  cheaper before the 604/120 is confirmed (Phase 8).
- **RAM:** Mac OS 8.6 needs 12–16 MB itself and the partition 32 MB; with
  32 MB of RAM it would page heavily (Windows 95 paged transparently).
- **Display:** the game runs windowed at 640x480, so the screen must be
  larger. A full-screen mode (Display Manager switch to 640x480) is an
  option decided in Phase 8; then 640x480 screens would do.
- **Disk:** the port reads the complete install; no CD.

## Measured so far (PowerBook G3/333, Mac OS 9.2.2)

| What | Result | Source |
|---|---|---|
| Launch → main menu | 7.5 s (init 4.7 s) | findings.md "Loading times" |
| Laptop frame, changed rectangles only | 6 ms mean, 164 fps | findings.md "Measurements" |
| Full 640x480 present (blit + update) | 11–21 + 19–37 ms | findings.md "Measurements" |
| Intro movies | 14.4–14.9 of 15 fps, no audio drops | m1.1 |
| Tactical frame, map load | not yet (Phase 4) | |
