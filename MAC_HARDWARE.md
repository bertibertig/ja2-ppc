# Real PowerBook G3 Test Workflow

Builds are tested on the real PowerBook G3 through
[macdbg](https://github.com/bertibertig/macppc-debug-interface):

- **MacDbgAgent** runs on the Mac as a Startup Item. It is its own FTP
  server (port 2121, passive ports 2122-2129) and a LaunchAPPL-compatible
  listener (port 1984) that puts uploaded apps into the project's folder.
- **macdbg** runs on the Linux build machine as an MCP server and CLI. It
  uploads and launches builds, fetches logs and screenshots, drives the app
  with mouse/keyboard input and records runs.

RumpusFTP and Retro68's LaunchAPPLServer are not needed. There is no
timeout limit and no port lock; runs can be as long as needed.

macdbg is not a source-level debugger for this port: no breakpoints or PPC
register inspection. Use the debug window, `JA2PPC-Debug.log` and the
in-app autotest runner. MacsBug or another classic debugger is a separate
optional tool if breakpoint debugging is required.

## Build machine

- A working Retro68 `powerpc-apple-macos` toolchain.
- CMake, GNU Make, Python 3, and FFmpeg (intro video conversion, Cam Link
  capture).
- A macdbg checkout, by default `~/Coding/macppc-debug-interface`
  (`tools/machw.py` reads `$MACDBG_HOME` if it lives elsewhere).
- An MCP-compatible client. The checked-in `.mcp.json` starts
  `python3 -m macdbg mcp` with `PYTHONPATH=${HOME}/Coding/macppc-debug-interface`.
- A legally owned JA2 installation containing `Ja2.ini` and `Data/`.
- A network path shared with the PowerBook, preferably a private, trusted LAN.

### Target and project

The Mac is described in `~/.config/macdbg/targets.json` (outside the repo;
example in macdbg's `examples/targets.example.json`). Give the PowerBook a
fixed or reserved IP address. Passwords go in as `${VAR}` from the
environment; never commit them.

The port is registered as macdbg project `ja2` on target `powerbook-g3`
with the Mac folder `/Powerbook G3 OS922/Coding/JA2-PPC` and the app
`JA2PPC`. Check it with:

```sh
export PYTHONPATH=~/Coding/macppc-debug-interface
python3 -m macdbg projects
python3 -m macdbg project_status --project ja2
```

On another machine, register it with `project_add` (see macdbg's README for
the options: name, target, Mac folder, app, repo, build, logs).

## PowerBook G3

1. Mac OS 8.6-9.2.2 (the test machine runs 9.2.2) with Open Transport
   TCP/IP enabled and a stable address.
2. Copy `MacDbgAgent` onto the Mac once (macdbg `agent_deploy`, or floppy/CD
   and StuffIt Expander), start it and put it into the Startup Items folder
   in the System Folder ("Startobjekte" on German systems). macdbg keeps it
   up to date from then on.
3. Optional: set a password in `MacDbgAgent Prefs` (System
   Folder/Preferences) and add it to the target entry.
4. Quit or remove an old LaunchAPPLServer from Startup Items; it would block
   port 1984.
5. The project folder holds `JA2PPC`, `Ja2.ini`, `Data/` and `options.cfg`;
   logs and screenshots are written beside the app.

## Build and run

Build the German debug application (paths come from the git-ignored
`local.env`, see `local.env.example`; or set them in the environment):

```sh
JA2_DATA_DIR="/path/to/legally-owned/Jagged Alliance 2" \
RETRO68_TOOLCHAIN_FILE="/path/to/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake" \
./tools/build-german-debug.sh all
```

The artifact is `retro68/build-german-debug/JA2PPC.bin`.

Scripted run (preferred; uploads script, options and build, waits for the
end, fetches `JA2AUTOTEST.log`, `JA2PPC-Debug.log`, `JA2PROF.csv` and PNG
screenshots into `.hw-out/`):

```sh
python3 tools/machw.py autotest tests/autotest/smoke.txt \
  --build retro68/build-german-debug [--capture 75] [--set skip_intros=1]
```

Exit code 0 means the script reported `result=pass`. The script format is
documented at the top of `retro68/ja2_autotest.c`.

Other useful macdbg tools (MCP names = CLI commands):

- `status` — is the Mac/agent up.
- `project_run` — upload the build into the Mac folder, launch, wait for
  quit, collect logs into a run record (`.macdbg/runs/<id>/`);
  `project_logs` shows them.
- `project_autotest` — the same run as `machw.py autotest`, as a background
  job (`job_wait`).
- `ls`, `get`, `put`, `rm`, `tail --path` — files on the Mac (absolute paths,
  e.g. `/Powerbook G3 OS922/Coding/JA2-PPC/JA2PPC-Debug.log`).
- `screenshot`, `click`, `key`, `type_text` — look at and drive the app.
- `ps`, `app_quit` — find and quit a hung app.
- `video_start`/`video_stop` — Cam Link recording.
- `run_mark` + `commit` — record a result and add a `Tested-on` trailer.

Delete the old `JA2PPC-Debug.log` before every manual run (`machw.py
autotest` does it itself) so each log covers exactly one run.

## Troubleshooting

- `status` gets no answer: check that the PowerBook is on, MacDbgAgent is
  running and the address in `targets.json` is right (`ping`).
- The agent does not start after booting: the Finder may be waiting for a
  server-volume password; move the `srvr` aliases out of
  `System Folder/Servers` (`Systemordner/Server`).
- Port 1984 busy: an old LaunchAPPLServer is still running.
- The app launches but data is missing: the project folder must contain
  `Ja2.ini` and `Data/` with the archive names and case the port expects.
- The app hangs: `ps`, then `app_quit --who JA2PPC`; read
  `JA2PPC-Debug.log` afterwards. Only if that fails, Cmd-Opt-Esc on the Mac.

## Security

Without a password the agent gives full file system access and starts
programs received over the network. Run it only on a trusted, private LAN;
never expose its ports to the Internet.

## References

- macdbg: `~/Coding/macppc-debug-interface/README.en.md`
- Hardware test skill: `.claude/skills/mac-hw-test/SKILL.md`
- Repository build instructions: `README.md` and `retro68/README.md`
