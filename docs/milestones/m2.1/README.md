# m2.1 — Original game loop and menus (2026-10-29)

Phase 2. `3b94273`, `f119ec2`: the original `sgp.c`, `gameloop.c` and the
screen table run on the Mac SGP: splash, main menu, credits, options, game
options (difficulty), message boxes, fades and the intro through the
original `Cinematics.c`.

Build: `retro68/build-german-debug`, script `tests/autotest/phase2-menus.txt`.

## PowerBook G3 Lombard (Mac OS 9.2.2), 640x480 window

Run 2026-10-29 12:06, `result=pass failures=0 shots=9` (`.hw-out/phase2-menus`).
Until this milestone was written down, docs/todo.md listed Phase 2 as tested
in QEMU only. The run had in fact passed on the PowerBook.

| | |
|---|---|
| Main menu | ![](powerbook-01-menu.png) |
| Options | ![](powerbook-02-options.png) |
| Game options | ![](powerbook-03-difficulty.png) |
| Credits | ![](powerbook-04-credits.png) |
| Intro | ![](powerbook-05-intro.png) |

Windows reference: ![](ref-menu.png) ![](ref-options.png)

Windows | PowerBook | differences (options):

![](compare-ref-options.png)

| Screen | Match |
|---|---|
| Main menu | 99.2 % (one hovered button) |
| Options | 98.4 % (volume sliders: the reference's saved `Ja2.set`) |
