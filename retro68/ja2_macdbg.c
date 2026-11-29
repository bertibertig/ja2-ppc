/* JA2 PPC: macdbg's in-app debug channel; see ja2_macdbg.h. */
#include "ja2_macdbg.h"

#if defined(JA2_MACDBG)

#include "ja2_autotest.h"
#include "macdbg.h"

#include <stdio.h>
#include <string.h>

void DebugLog(const char *format, ...);

/* gameloop.c and Game Clock.c. */
extern unsigned int guiCurrentScreen;
extern unsigned int guiGameClock;

static unsigned long gFrame;
static unsigned int gLastScreen = 0xffffffffU;
static int gAttached;

static int OnCommand(const char *command, char *reply, int replySize)
{
    if (strcmp(command, "screen") == 0) {
        snprintf(reply, (size_t)replySize, "%s (%u), frame %lu", JA2AutotestScreenName(),
                 guiCurrentScreen, gFrame);
        return 0;
    }
    return JA2AutotestRemoteCommand(command, reply, replySize);
}

void JA2MacDbgInit(void)
{
    gAttached = MDB_Init("JA2PPC");
    if (!gAttached) {
        DebugLog("macdbg: no agent (debug channel off)");
        return;
    }
    MDB_Var("screen", MDB_T_U32, &guiCurrentScreen, sizeof(guiCurrentScreen));
    MDB_Var("frame", MDB_T_U32, &gFrame, sizeof(gFrame));
    MDB_Var("game_clock", MDB_T_U32, &guiGameClock, sizeof(guiGameClock));
    MDB_SetCommandHandler(OnCommand);
    DebugLog("macdbg: debug channel on (checkpoints, variables, dbg_cmd)");
}

void JA2MacDbgFrame(void)
{
    char name[32];

    if (!gAttached)
        return;
    ++gFrame;
    if (guiCurrentScreen != gLastScreen) {
        gLastScreen = guiCurrentScreen;
        snprintf(name, sizeof(name), "screen-%s", JA2AutotestScreenName());
        MDB_Checkpoint(name);
    }
    MDB_Poll();
}

void JA2MacDbgLog(const char *line)
{
    if (gAttached)
        MDB_Log("%s", line);
}

void JA2MacDbgShutdown(void)
{
    if (gAttached)
        MDB_Shutdown();
    gAttached = 0;
}

int JA2MacDbgQuitRequested(void)
{
    return gAttached && MDB_QuitRequested();
}

#else

void JA2MacDbgInit(void) { }
void JA2MacDbgFrame(void) { }
void JA2MacDbgLog(const char *line) { (void)line; }
void JA2MacDbgShutdown(void) { }
int JA2MacDbgQuitRequested(void) { return 0; }

#endif
