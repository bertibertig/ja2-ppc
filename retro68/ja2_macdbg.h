#ifndef JA2_MACDBG_H
#define JA2_MACDBG_H

/* JA2 PPC: macdbg's in-app debug channel (port file, no original
   counterpart; from the macdbg client library, macppc-debug-interface/
   client). With the client linked (CMake JA2_MACDBG_DIR, set from
   local.env MACDBG_DIR by tools/build-german-debug.sh) and MacDbgAgent
   running on the Mac, the host gets:
     - a live log that survives a crash (every DebugLog line),
     - checkpoints "screen-<name>" at every screen change (macdbg
       wait_checkpoint, scenarios),
     - variables screen, frame, game_clock (dbg_get/dbg_set),
     - commands (dbg_cmd): "screen", every autotest input/check command
       ("click 318 286", "key Escape", "shot menu", "warp 60" ...), and
       macdbg's built-in ping/mem/quit,
     - memory history and, built with JA2_MACDBG_PROFILE, the function
       profiler (profile_start/profile_report).
   Without the client or the agent every call is a cheap no-op. */

void JA2MacDbgInit(void);
void JA2MacDbgFrame(void);
void JA2MacDbgLog(const char *line);
void JA2MacDbgShutdown(void);
int JA2MacDbgQuitRequested(void);

#endif
