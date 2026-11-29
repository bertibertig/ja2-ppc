# m3.4 — Platform update from the newer PPC ports (2026-11-29)

What RA2, Siedler 4 and Thief PPC learned on the same PowerBook, taken back
into JA2's Standard Gaming Platform (docs/plan.md "What the newer PPC ports
give back"), plus the test tooling of those ports and macdbg's full
feature set.

Build: `retro68/build-german-debug` (with the macdbg client), scripts
`tests/autotest/phase3-laptop.txt`, `phase2-menus.txt`, a startup-only
script (`waitfor main`).

## PowerBook G3 Lombard (Mac OS 9.2.2), before and after

Same script, same machine state; "before" is `b3227ac` built the same way.

| | before (`b3227ac`) | m3.4 |
|---|---|---|
| Launch → main menu (two runs each) | 7.19 / 7.60 s | 7.12 / 7.14 s |
| without the load yield (`load_yield_ticks` off) | | 6.79 / 6.82 s |
| Laptop frames per second, idle waits (mailbox, AIM index, files, finances) | 1206, 1038, 448, 417 | 1476, 1245, 597, 507 |
| AIM video conference | 67 fps | 100 fps |
| Intro film | 14.9 fps, no audio drops | 14.9 fps, no audio drops |
| `phase3-laptop.txt` | pass | pass, 7 screens 100 % vs. Windows, AIM pages 95–96 % (random mercs) |

`yield_ticks` 10, 60 and 600 differ by less than 5 % in the laptop: the
frame-rate gain is the CopyBits present. With 600 (RA2/Siedler 4's value)
MacDbgAgent gets no time for up to 10 s and macdbg times out during a run;
JA2 uses 60. Virtual memory was on: code 2475 KB and data 2469 KB held.

The real screen during the run (macdbg `screenshot`, not the game's own
front-buffer shot), which shows the CopyBits path into the window:

![](powerbook-screen-aim.png)

## macdbg debug channel (PowerBook)

`project_run` without a script: `wait_checkpoint screen-main` reached,
`dbg_vars` shows screen/frame/game_clock, `dbg_cmd "click 318 286"` opened
the difficulty screen (`screen-difficulty` checkpoint), `dbg_log` live,
`mem_history` sampled (partition 29.4 MB, 18.7 MB free on the difficulty
screen), `dbg_cmd quit` ended the game.

## QEMU VM with MacDbgAgent

`tools/os9-emu.sh agent-start`, then `tools/machw.py --target qemu-os9
autotest tests/autotest/phase2-menus.txt`: pass in 58 s. The same script
on the Windows original (`tools/winref.sh run`): menu 99.9 %, options
98.4 % against the VM's shots.

## Host regression

`tools/regress.sh`: smoke, phase2-menus, phase3-laptop, phase3-hire pass on
the host build (now running the autotest scripts itself).
