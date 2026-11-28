---
name: mac-hw-test
description: Deploy and run a JA2 PPC build on the real PowerBook G3 Lombard (Mac OS 9.2.2) through macdbg (MacDbgAgent on the Mac, macdbg MCP/CLI on Linux; project `ja2`, target `powerbook-g3`), fetch JA2PPC-Debug.log / profiler CSVs / screenshots, drive the app remotely, and record the screen with the Cam Link. Use for every acceptance test and every performance measurement; emulators never replace this step.
---

# Real-hardware test on the PowerBook G3

macdbg project `ja2`, target `powerbook-g3` (G3 333 MHz, 384 MB, Mac OS 9.2.2,
Open Transport). On the Mac, MacDbgAgent runs as a Startup Item: FTP on
port 2121 plus a LaunchAPPL-compatible listener on port 1984. The app runs
in the project's Mac folder `/Powerbook G3 OS922/Coding/JA2-PPC` as
`JA2PPC`; `Data/`, `Ja2.ini` and `options.cfg` live there, and debug logs
and screenshots are written there. Target and LAN address are in
`~/.config/macdbg/targets.json` (outside the repo); `projects` shows the
project entry.

MCP tool names are also CLI commands:
`PYTHONPATH=~/Coding/macppc-debug-interface python3 -m macdbg <cmd>`.
Agent paths are absolute (`/Powerbook G3 OS922/Coding/JA2-PPC/...`).
There is no timeout limit and no port lock: runs may be as long as needed.

## 0. Is the Mac up?

`status` (MCP or CLI). It reports whether the Mac and the agent answer.

If it does not answer, stop and tell the user the PowerBook must be switched
on with MacDbgAgent running. Do not fall back to an emulator for
acceptance.

## Fast path: scripted autotest (preferred)

Interactive steps (clicks, keys, screen checks) are scripted instead of
asking the user to operate the Mac. `tools/machw.py` calls macdbg directly
(works even when the MCP tools are not loaded in the session) and does
steps 1-4 below in one command:

```sh
python3 tools/machw.py autotest tests/autotest/smoke.txt \
  --build retro68/build-german-debug [--capture 75] [--set skip_intros=1]
```

- The script format is documented at the top of `retro68/ja2_autotest.c`
  (`wait`, `frames`, `move`, `click`, `key`, `shot`, `expect`, `mark`,
  `log`, `timeout`, `quit`). Coordinates are 640x480 window coordinates.
- Outputs land in `.hw-out/` (or `--out`): `JA2AUTOTEST.log` (with
  `result=pass|...`), `JA2PPC-Debug.log`, `JA2PROF.csv` (profile builds),
  one PNG per `shot` (exact window surface, including the game cursor),
  `capture.mp4`. A run record also goes to `.macdbg/runs/<id>/`.
- Exit code 0 only on `result=pass`. Afterwards the bundle's normal
  `options.cfg` is restored on the Mac, so a manual start is not scripted.
- `--max-wait` (default 900 s) is how long the app may run before it
  counts as hung.
- Keep reusable scripts in `tests/autotest/`; write a new one per feature
  and commit it with the feature. Read the PNGs before reporting.
- The same run as an MCP tool: `project_autotest --script
  tests/autotest/x.txt [--overrides k=v ...] [--capture N]` (background
  job, then `job_wait`; outputs in the run folder or `--out`).
- `python3 tools/machw.py call TOOL '{json}'` issues raw macdbg calls;
  project/target are filled in
  (e.g. `ls '{"path":"/Powerbook G3 OS922/Coding/JA2-PPC"}'`).

Comparing with the Windows original: take the same states in the
reference (`winref` skill, same coordinates and waits; e.g.
`tests/autotest/menu-compare.txt` and `phase2-menus.txt` mirror winref
click sequences), then
`python3 tools/compare_screens.py WIN.png MAC.png OUT` reports the share of
matching pixels (5 bits per channel, one step tolerance), the differing
32x32 areas and writes OUT-side.png (Windows | Mac | differences in
magenta). Mouse cursors differ by position; everything else should match.

Only ask the user to operate the Mac for things outside the app (control
panels, Finder dialogs, hardware). Inside the app use a script, or drive
it remotely with `click`/`key`/`type_text` and check with `screenshot`.

## 1. Connection

1. `status` — Mac and agent up.
2. `project_status` (project `ja2`) — folder, app, last run.

## 2. Prepare a bounded run

- `rm` `/Powerbook G3 OS922/Coding/JA2-PPC/JA2PPC-Debug.log` — always, so
  the log contains only this run. Same for `JA2PROF.csv` on profile runs.
  (`machw.py autotest` does this itself.)
- If `options.cfg` changed, `put` it into the folder as `options.cfg`.
- Data on the Mac only changes when `Data/` changed (rare; it is large).
  Use `ls` on `.../JA2-PPC/Data` to check before uploading single files.

## 3. Run (with optional screen capture)

Find the capture node first: `v4l2-ctl --list-devices`; make sure it is free:
`fuser -v /dev/video0` (never kill another process holding it).
Either use `video_start`/`video_stop`, or start ffmpeg in the background,
then immediately launch:

```sh
OUT=/tmp/claude-1000/ja2-capture; mkdir -p $OUT
ffmpeg -y -f v4l2 -framerate 30 -video_size 1024x768 -i /dev/video0 \
  -t 45 -an -c:v libx264 -preset ultrafast -crf 18 $OUT/run.mp4
```

`project_run` uploads `retro68/build-german-debug/JA2PPC.bin` into the
project folder, launches it, waits until it quits and collects the logs
into a run record. Adjust `-t` to the expected run length.

A hung app: `ps`, then `app_quit` (`--who JA2PPC`); only if that fails ask
the user for Cmd-Opt-Esc on the PowerBook.

## 4. Collect evidence

- `project_logs` (or `get` `.../JA2-PPC/JA2PPC-Debug.log` into the
  scratchpad) and read the log before diagnosing; `tail --path ...` for a
  live view while the app runs.
- Profile runs: also `JA2PROF.csv` (see `ja2-profile`).
- `screenshot` returns a PNG of the Mac screen at any moment.
- Frames from the capture:
  `ffmpeg -y -i $OUT/run.mp4 -vf fps=1/3 $OUT/frame-%02d.png`, then read
  the PNGs and compare them with log timestamps and the Windows original.
- Record the result with `run_mark`; `commit` then adds a `Tested-on`
  trailer.

Optional, not required for the port: macdbg's client library
(`client/macdbg.c`: `MDB_Log`/`MDB_Checkpoint`/`MDB_VAR`, live log, crash
detection, profiler) and JSON scenarios (`project_test`). The port's own
in-app runner (`retro68/ja2_autotest.c`, options.cfg `autotest=`) stays the
primary test path.

## 5. Report

State what was verified on hardware and what was not. A feature counts as
working only when the log and the captured frames (or screenshots) both
confirm it.

## History

- 2026-11-28: switched from the classic-mac-hardware MCP (RumpusFTP +
  LaunchAPPLServer) to macdbg (MacDbgAgent).
