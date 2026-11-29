# m0 — Foundations (2026-10-28)

Phase 0, no game picture yet:

- Retro68 toolchain with GCC 16.1 (`3bab277`, `387e46a`); sdl2macos9 at
  upstream `ecad0d6` with the port's patch `0001-throttle-waitnextevent`
  (main-menu event pump 50 ms → 0.04 ms per frame on the PowerBook).
- Autotest mode (`b70598d`), ja2prof frame profiler (`fb994b5`).
- Emulators: QEMU Mac OS 9.2.2 matched to the PowerBook (`90ee5ba`),
  DingusPPC Power Mac 7600 with Mac OS 8.6 (`abb0c2c`).
- Windows reference `winref` (`348500c`) and `tools/compare_screens.py`
  (`81387a2`).
- Machine paths in the git-ignored `local.env` (`43c0fd2`).
