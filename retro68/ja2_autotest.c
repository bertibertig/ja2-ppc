#include "ja2_autotest.h"

#include "ja2_options.h"
#include "ja2_prof.h"
#include "screenids.h"

#include <SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The MSVC rand() of the port (sgp_win32.c). */
void SGPSrand(unsigned int seed);
/* Strategic/Game Clock.c; 1 = WARPTIME_PROCESS_EVENTS_NORMALLY. */
void WarpGameTime(unsigned int seconds, unsigned char warpCode);
/* ja2_ppc_unported.c: the first tactical entry's end of the game start. */
void JA2PPCTestLanded(void);
void JA2PPCTestAfterWarp(void);
#include "ja2_test_hooks.h"

/*
 * Script format, one command per line, '#' starts a comment:
 *
 *   wait <ms>            pause the script (game keeps running)
 *   frames <n>           pause for n main-loop frames
 *   move <x> <y>         move the game's mouse to window coordinates
 *   click <x> <y> [right]
 *   down|up <x> <y> [right]  press or release a button there (drags)
 *   key <name> [ms]      SDL key name: Escape, Return, Space, Q, Left, F1...;
 *                        with ms the key stays down that long (RA2/S4)
 *   shot <name>          save the game's picture (the front buffer) to
 *                        <name>.bmp
 *   wait_log <text> [ms] pause until the game logs a line containing
 *                        <text> (JA2PPC-Debug.log; debug builds); fail
 *                        after ms (default 60000)
 *   file <windows path>  fail unless the game would find that file
 *                        (the SGP's path mapping and file cache)
 *   expect_exit          the game quits by itself next: the script stops
 *                        here and that exit ends the test as "done"
 *   expect <screen>      fail unless the game shows that screen
 *                        (main, difficulty, intro, load_game, options,
 *                        credits, laptop, init, msgbox, fade, map, game)
 *   waitfor <screen> <ms> pause until that screen shows; fail after ms
 *   mark <label>         profiler marker (profile builds) + log line
 *   log <text>           log line
 *   seed <n>             reseed the game's rand() (MSVC generator), so the
 *                        random parts of what follows (e.g. which AIM
 *                        mercs start on assignment) repeat every run
 *   warp <minutes>       advance the game clock in 15-minute steps with
 *                        the original WarpGameTime, processing the events
 *                        due (time only passes on the unported map screen);
 *                        quotes started meanwhile are stopped, as entering
 *                        the laptop from the map screen does
 *   landed               end the game start as the first entry into the
 *                        tactical screen does (DidGameJustStart() FALSE),
 *                        so later hires arrive the next day (Phase 4 does
 *                        this for real)
 *   timeout <s>          watchdog, quits with result=timeout (default 600)
 *   quit                 end the test and quit the game
 *
 * Input commands yield one frame so the game handles the event before the
 * next command. The end of the script behaves like "quit".
 *
 * Recording (options.cfg record_input=1, playtests; from RA2/Siedler 4
 * PPC): without a script, the player's own input is written to
 * JA2INPUT.txt in this format ("wait <ms>" since the last input, then
 * "down"/"up" with the window position and "key <name>"; a "# t=<ms>"
 * comment gives the time since the start), so a playtest can be replayed
 * as a script (docs/playtest.md).
 */

#define AUTOTEST_MAX_LINES 1024
#define AUTOTEST_LINE_LENGTH 96
#define AUTOTEST_LOG_NAME "JA2AUTOTEST.log"

static Boolean gActive;
static Boolean gQuit;
static char (*gLines)[AUTOTEST_LINE_LENGTH];
static short gLineCount;
static short gNextLine;
static Uint32 gStartTicks;
static Uint32 gWaitUntilTicks;
static unsigned long gWaitFrames;
static short gWaitForScreen = -1;
static Uint32 gWaitForDeadline;
static unsigned long gFrame;
static Uint32 gTimeoutMs = 600000;
static short gFailures;
static short gShots;
static Boolean gMouseScripted;
/* key <name> <ms>: the key to release when the wait ends (0: none). */
static SDL_Keycode gHeldKey;
static Uint8 gHeldButton;
static int gMouseX;
static int gMouseY;
static char gWaitLog[64];
static Boolean gWaitLogSeen;
static Uint32 gWaitLogDeadline;
static Boolean gExpectExit;
static char gWaitCheck[64];
static Uint32 gWaitCheckDeadline;
static FILE *gRecord;
static Uint32 gRecordLast;

void DebugLog(const char *format, ...);

/* The window the platform layer (sgp_sdl.c) draws into. */
extern SDL_Window *gWindow;
/* The original game loop's current screen (gameloop.c). */
extern unsigned int guiCurrentScreen;

/* Script names for the original screens (ScreenIds, screenids.h). */
static const char *gScreenNames[] = {
    "main", "difficulty", "intro", "load_game", "options", "credits",
    "laptop", "init", "msgbox", "fade", "map", "game"
};
static const unsigned int gScreenIds[] = {
    MAINMENU_SCREEN, GAME_INIT_OPTIONS_SCREEN, INTRO_SCREEN, SAVE_LOAD_SCREEN,
    OPTIONS_SCREEN, CREDIT_SCREEN, LAPTOP_SCREEN, INIT_SCREEN, MSG_BOX_SCREEN,
    FADE_SCREEN, MAP_SCREEN, GAME_SCREEN
};

static short CurrentScreenIndex(void)
{
    short index;

    for (index = 0; index < (short)(sizeof(gScreenIds) / sizeof(gScreenIds[0])); ++index) {
        if (gScreenIds[index] == guiCurrentScreen) {
            return index;
        }
    }
    return -1;
}

static void AutotestLog(const char *format, ...)
{
    va_list arguments;
    char line[400];
    FILE *file;

    va_start(arguments, format);
    vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    DebugLog("Autotest: %s", line);
    file = fopen(AUTOTEST_LOG_NAME, "a");
    if (file != NULL) {
        fprintf(file, "t=%lu f=%lu %s\n",
                (unsigned long)(SDL_GetTicks() - gStartTicks), gFrame, line);
        fclose(file);
    }
}

static FILE *OpenScript(const char *name)
{
    FILE *file;
    char macPath[64];

    file = fopen(name, "r");
    if (file == NULL) {
        snprintf(macPath, sizeof(macPath), ":%s", name);
        file = fopen(macPath, "r");
    }
    return file;
}

void JA2AutotestInit(void)
{
    const char *name = JA2OptionsAutotestScript();
    FILE *file;
    char line[AUTOTEST_LINE_LENGTH];

    if (*name == 0) {
        return;
    }
    remove(AUTOTEST_LOG_NAME);
    gStartTicks = SDL_GetTicks();
    file = OpenScript(name);
    if (file == NULL) {
        AutotestLog("result=error script %s not found", name);
        gQuit = 1;
        return;
    }
    gLines = malloc(sizeof(*gLines) * AUTOTEST_MAX_LINES);
    if (gLines == NULL) {
        fclose(file);
        AutotestLog("result=error out of memory");
        gQuit = 1;
        return;
    }
    while (gLineCount < AUTOTEST_MAX_LINES && fgets(line, sizeof(line), file) != NULL) {
        char *text = line;
        char *end;

        while (*text == ' ' || *text == '\t') {
            ++text;
        }
        end = text + strlen(text);
        while (end > text && (end[-1] == '\r' || end[-1] == '\n' ||
                              end[-1] == ' ' || end[-1] == '\t')) {
            --end;
        }
        *end = 0;
        if (*text == 0 || *text == '#') {
            continue;
        }
        strcpy(gLines[gLineCount++], text);
    }
    if (gLineCount == AUTOTEST_MAX_LINES && fgets(line, sizeof(line), file) != NULL) {
        ++gFailures;
        AutotestLog("FAIL script has more than %d commands; the rest is ignored", AUTOTEST_MAX_LINES);
    }
    fclose(file);
    gActive = 1;
    AutotestLog("start script=%s commands=%d", name, gLineCount);
}

/* macdbg (ja2_macdbg.c): the current screen's script name, and one
   autotest command sent from the host with `macdbg dbg_cmd`. */
const char *JA2AutotestScreenName(void)
{
    short index = CurrentScreenIndex();
    return index >= 0 ? gScreenNames[index] : "unknown";
}

static Boolean RunCommand(char *line);

int JA2AutotestRemoteCommand(const char *command, char *reply, int replySize)
{
    char line[AUTOTEST_LINE_LENGTH];
    int failures = gFailures;

    snprintf(line, sizeof(line), "%s", command);
    if (line[0] == 0 || strcmp(line, "wait") == 0 || strncmp(line, "wait", 4) == 0 ||
        strcmp(line, "quit") == 0 || strcmp(line, "expect_exit") == 0) {
        snprintf(reply, (size_t)replySize, "not a remote command: %s", command);
        return 2;
    }
    gMouseScripted = gMouseScripted || strncmp(line, "move", 4) == 0 ||
                     strncmp(line, "click", 5) == 0 || strncmp(line, "down", 4) == 0 ||
                     strncmp(line, "up", 2) == 0;
    RunCommand(line);
    if (gFailures != failures) {
        gFailures = failures;
        snprintf(reply, (size_t)replySize, "failed: %s (JA2AUTOTEST.log)", command);
        return 1;
    }
    snprintf(reply, (size_t)replySize, "ok %s, screen %s", command, JA2AutotestScreenName());
    return 0;
}

Boolean JA2AutotestActive(void)
{
    return gActive;
}

Boolean JA2AutotestShouldQuit(void)
{
    return gQuit;
}

void JA2AutotestGetMouseState(int *x, int *y)
{
    if (gMouseScripted) {
        *x = gMouseX;
        *y = gMouseY;
        return;
    }
    SDL_GetMouseState(x, y);
}

static void PushMouseMotion(int x, int y)
{
    SDL_Event event;

    gMouseScripted = 1;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.windowID = SDL_GetWindowID(gWindow);
    event.motion.x = x;
    event.motion.y = y;
    event.motion.xrel = x - gMouseX;
    event.motion.yrel = y - gMouseY;
    gMouseX = x;
    gMouseY = y;
    SDL_PushEvent(&event);
}

static void PushMouseButton(Uint32 type, Uint8 button, int x, int y)
{
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = type;
    event.button.windowID = SDL_GetWindowID(gWindow);
    event.button.button = button;
    event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.button.clicks = 1;
    event.button.x = x;
    event.button.y = y;
    SDL_PushEvent(&event);
}

static void PushKey(Uint32 type, SDL_Keycode key)
{
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = type;
    event.key.windowID = SDL_GetWindowID(gWindow);
    event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.key.keysym.sym = key;
    event.key.keysym.scancode = SDL_GetScancodeFromKey(key);
    SDL_PushEvent(&event);
}

/* sgp_sdl.c: the game's last picture (with the direct present, SDL's
   window buffer is not drawn). */
extern SDL_Surface *SGPPlatformCreateShotSurface(void);

static void TakeShot(const char *name)
{
    SDL_Surface *surface = SGPPlatformCreateShotSurface();
    int owned = surface != NULL;
    int saved;
    char path[32];

    if (surface == NULL)
        surface = SDL_GetWindowSurface(gWindow);
    /* HFS names are limited to 31 characters. */
    snprintf(path, sizeof(path), "%.27s.bmp", name);
    saved = surface != NULL && SDL_SaveBMP(surface, path) == 0;
    if (owned)
        SDL_FreeSurface(surface);
    if (!saved) {
        ++gFailures;
        AutotestLog("FAIL shot %s: %s", path, SDL_GetError());
        return;
    }
    ++gShots;
    AutotestLog("shot %s", path);
}

static short ScreenIndex(const char *screen)
{
    short index;

    for (index = 0; index < (short)(sizeof(gScreenNames) / sizeof(gScreenNames[0])); ++index) {
        if (strcmp(gScreenNames[index], screen) == 0) {
            return index;
        }
    }
    return -1;
}

static void Expect(const char *screen)
{
    const char *actual = "unknown";

    if (CurrentScreenIndex() >= 0) {
        actual = gScreenNames[CurrentScreenIndex()];
    }
    if (strcmp(actual, screen) == 0) {
        AutotestLog("ok expect %s", screen);
    } else {
        ++gFailures;
        AutotestLog("FAIL expect %s actual=%s", screen, actual);
    }
}

static void Finish(const char *reason)
{
    AutotestLog("result=%s failures=%d shots=%d frames=%lu",
                gFailures == 0 && strcmp(reason, "done") == 0 ? "pass" : reason,
                gFailures, gShots, gFrame);
    gActive = 0;
    gQuit = 1;
}

/* sgp_win32.c: fopen through the SGP's path mapping. */
FILE *SGPFOpen(const char *windowsPath, const char *mode);

/* Every DebugLog line (sgp_sdl.c), for wait_log. */
void JA2AutotestLogLine(const char *line)
{
    if (gWaitLog[0] != 0 && !gWaitLogSeen && strncmp(line, "Autotest:", 9) != 0 &&
        strstr(line, gWaitLog) != NULL)
        gWaitLogSeen = 1;
}

/* Runs one command. Returns 1 when the script must yield this frame. */
static Boolean RunCommand(char *line)
{
    char *command = strtok(line, " \t");
    char *argument = strtok(NULL, "");
    int x = 0;
    int y = 0;
    char extra[16] = "";

    while (argument != NULL && (*argument == ' ' || *argument == '\t')) {
        ++argument;
    }
    if (argument == NULL) {
        argument = "";
    }
    if (strcmp(command, "wait") == 0) {
        gWaitUntilTicks = SDL_GetTicks() + (Uint32)strtoul(argument, NULL, 10);
        return 1;
    }
    if (strcmp(command, "frames") == 0) {
        gWaitFrames = strtoul(argument, NULL, 10);
        return 1;
    }
    if (strcmp(command, "move") == 0 && sscanf(argument, "%d %d", &x, &y) == 2) {
        PushMouseMotion(x, y);
        return 1;
    }
    if (strcmp(command, "click") == 0 && sscanf(argument, "%d %d %15s", &x, &y, extra) >= 2) {
        Uint8 button = strcmp(extra, "right") == 0 ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;

        PushMouseMotion(x, y);
        PushMouseButton(SDL_MOUSEBUTTONDOWN, button, x, y);
        PushMouseButton(SDL_MOUSEBUTTONUP, button, x, y);
        AutotestLog("click %d,%d", x, y);
        return 1;
    }
    if ((strcmp(command, "down") == 0 || strcmp(command, "up") == 0) &&
        sscanf(argument, "%d %d %15s", &x, &y, extra) >= 2) {
        Uint8 button = strcmp(extra, "right") == 0 ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;

        PushMouseMotion(x, y);
        PushMouseButton(command[0] == 'd' ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP, button, x, y);
        AutotestLog("%s %d,%d", command, x, y);
        return 1;
    }
    if (strcmp(command, "wait_log") == 0) {
        unsigned long limit = 60000;
        char *space = strrchr(argument, ' ');

        /* A trailing number is the time limit. */
        if (space != NULL && space[1] >= '0' && space[1] <= '9' &&
            strspn(space + 1, "0123456789") == strlen(space + 1)) {
            limit = strtoul(space + 1, NULL, 10);
            *space = 0;
        }
        strncpy(gWaitLog, argument, sizeof(gWaitLog) - 1);
        gWaitLog[sizeof(gWaitLog) - 1] = 0;
        gWaitLogSeen = 0;
        gWaitLogDeadline = SDL_GetTicks() + (Uint32)limit;
        return 1;
    }
    if (strcmp(command, "file") == 0) {
        FILE *file = SGPFOpen(argument, "rb");

        if (file != NULL) {
            fclose(file);
            AutotestLog("ok file %s", argument);
        } else {
            ++gFailures;
            AutotestLog("FAIL file %s not found", argument);
        }
        return 0;
    }
    if (strcmp(command, "expect_exit") == 0) {
        gExpectExit = 1;
        gNextLine = gLineCount;
        AutotestLog("expect_exit: waiting for the game to quit");
        return 1;
    }
    if (strcmp(command, "key") == 0) {
        char name[32];
        SDL_Keycode key;

        sscanf(argument, "%31[^ ]", name);
        key = SDL_GetKeyFromName(name);

        if (key == SDLK_UNKNOWN) {
            ++gFailures;
            AutotestLog("FAIL unknown key name '%s'", argument);
            return 0;
        }
        {
            char *hold = strchr(argument, ' ');
            unsigned long ms = hold ? strtoul(hold + 1, NULL, 10) : 0;

            PushKey(SDL_KEYDOWN, key);
            if (ms > 0) {
                /* Released by JA2AutotestFrame when the time is up. */
                gHeldKey = key;
                gWaitUntilTicks = SDL_GetTicks() + (Uint32)ms;
            } else {
                PushKey(SDL_KEYUP, key);
            }
            AutotestLog("key %s", argument);
        }
        return 1;
    }
    if (strcmp(command, "waitfor") == 0) {
        char screen[16];
        unsigned long limit = 0;

        if (sscanf(argument, "%15s %lu", screen, &limit) != 2 || ScreenIndex(screen) < 0) {
            ++gFailures;
            AutotestLog("FAIL bad waitfor '%s'", argument);
            return 0;
        }
        gWaitForScreen = ScreenIndex(screen);
        gWaitForDeadline = SDL_GetTicks() + (Uint32)limit;
        return 1;
    }
    if (strcmp(command, "check") == 0 || strcmp(command, "waitcheck") == 0) {
        char text[96];
        int result = JA2TestCheck(argument, text, sizeof(text));

        if (result < 0) {
            ++gFailures;
            AutotestLog("FAIL %s", text);
            return 0;
        }
        if (command[0] == 'w') {
            char *space = strrchr(argument, ' ');

            *space = 0;
            strncpy(gWaitCheck, argument, sizeof(gWaitCheck) - 1);
            gWaitCheck[sizeof(gWaitCheck) - 1] = 0;
            gWaitCheckDeadline = SDL_GetTicks() + (Uint32)strtoul(space + 1, NULL, 10);
            return 1;
        }
        if (result) {
            AutotestLog("ok check %s", text);
        } else {
            ++gFailures;
            AutotestLog("FAIL check %s", text);
        }
        return 0;
    }
    if (strcmp(command, "if") == 0) {
        char text[96];
        char *then;
        int result = JA2TestIf(argument, &then, text, sizeof(text));

        if (result < 0) {
            ++gFailures;
            AutotestLog("FAIL %s", text);
            return 0;
        }
        AutotestLog("if %s: %s", text, result ? "yes" : "no");
        return result ? RunCommand(then) : 0;
    }
    if (strcmp(command, "state") == 0) {
        char text[320];

        JA2TestState(text, sizeof(text));
        AutotestLog("state %s", text);
        return 0;
    }
    if (strcmp(command, "move_at") == 0 || strcmp(command, "click_at") == 0) {
        int right = JA2TestRightButton(argument);
        Uint8 button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;

        if (!JA2PPCTestScreenPos(argument, &x, &y)) {
            ++gFailures;
            AutotestLog("FAIL %s: no '%s'", command, argument);
            return 0;
        }
        PushMouseMotion(x, y);
        if (command[0] == 'c') {
            /* The tactical UI polls the button state each frame, so the
               release comes later (JA2AutotestFrame). */
            PushMouseButton(SDL_MOUSEBUTTONDOWN, button, x, y);
            gHeldButton = button;
            gWaitUntilTicks = SDL_GetTicks() + 150;
        }
        AutotestLog("%s %s = %d,%d", command, argument, x, y);
        return 1;
    }
    if (strcmp(command, "shot") == 0) {
        TakeShot(argument);
        return 0;
    }
    if (strcmp(command, "expect") == 0) {
        Expect(argument);
        return 0;
    }
    if (strcmp(command, "mark") == 0) {
        JA2_PROF_MARK(argument);
        AutotestLog("mark %s", argument);
        return 0;
    }
    if (strcmp(command, "log") == 0) {
        AutotestLog("log %s", argument);
        return 0;
    }
    if (strcmp(command, "warp") == 0) {
        unsigned long minutes = strtoul(argument, NULL, 10), done;
        for (done = 0; done < minutes; done += 15)
            WarpGameTime((unsigned int)((minutes - done < 15 ? minutes - done : 15) * 60), 1);
        JA2PPCTestAfterWarp();
        AutotestLog("warp %lu minutes", minutes);
        return 0;
    }
    if (strcmp(command, "landed") == 0) {
        JA2PPCTestLanded();
        AutotestLog("landed");
        return 0;
    }
    if (strcmp(command, "seed") == 0) {
        SGPSrand((unsigned int)strtoul(argument, NULL, 10));
        AutotestLog("seed %s", argument);
        return 0;
    }
    if (strcmp(command, "timeout") == 0) {
        gTimeoutMs = (Uint32)strtoul(argument, NULL, 10) * 1000;
        return 0;
    }
    if (strcmp(command, "quit") == 0) {
        gNextLine = gLineCount;
        return 1;
    }
    ++gFailures;
    AutotestLog("FAIL bad command '%s %s'", command, argument);
    return 0;
}

void JA2AutotestFrame(void)
{
    if (!gActive) {
        return;
    }
    ++gFrame;
    if (SDL_GetTicks() - gStartTicks > gTimeoutMs) {
        Finish("timeout");
        return;
    }
    if (gWaitFrames > 0) {
        --gWaitFrames;
        return;
    }
    if (gWaitForScreen >= 0) {
        if (CurrentScreenIndex() == gWaitForScreen) {
            AutotestLog("ok waitfor %s", gScreenNames[gWaitForScreen]);
            gWaitForScreen = -1;
        } else if ((Sint32)(SDL_GetTicks() - gWaitForDeadline) >= 0) {
            ++gFailures;
            AutotestLog("FAIL waitfor %s timed out", gScreenNames[gWaitForScreen]);
            gWaitForScreen = -1;
        } else {
            return;
        }
    }
    if (gWaitLog[0] != 0) {
        if (gWaitLogSeen) {
            AutotestLog("ok wait_log %s", gWaitLog);
            gWaitLog[0] = 0;
        } else if ((Sint32)(SDL_GetTicks() - gWaitLogDeadline) >= 0) {
            ++gFailures;
            AutotestLog("FAIL wait_log %s timed out", gWaitLog);
            gWaitLog[0] = 0;
        } else {
            return;
        }
    }
    if (gWaitCheck[0] != 0) {
        char text[96];

        if (JA2TestCheck(gWaitCheck, text, sizeof(text)) > 0) {
            AutotestLog("ok waitcheck %s", text);
            gWaitCheck[0] = 0;
        } else if ((Sint32)(SDL_GetTicks() - gWaitCheckDeadline) >= 0) {
            ++gFailures;
            AutotestLog("FAIL waitcheck %s timed out", text);
            gWaitCheck[0] = 0;
        } else {
            return;
        }
    }
    if (gExpectExit) {
        return;
    }
    if (gWaitUntilTicks != 0) {
        if ((Sint32)(SDL_GetTicks() - gWaitUntilTicks) < 0) {
            return;
        }
        gWaitUntilTicks = 0;
        if (gHeldKey != 0) {
            PushKey(SDL_KEYUP, gHeldKey);
            gHeldKey = 0;
            return;
        }
        if (gHeldButton != 0) {
            PushMouseButton(SDL_MOUSEBUTTONUP, gHeldButton, gMouseX, gMouseY);
            gHeldButton = 0;
            return;
        }
    }
    while (gNextLine < gLineCount) {
        char line[AUTOTEST_LINE_LENGTH];

        strcpy(line, gLines[gNextLine++]);
        if (RunCommand(line)) {
            return;
        }
    }
    Finish("done");
}

void JA2AutotestShutdown(void)
{
    if (gActive) {
        Finish(gExpectExit ? "done" : "interrupted");
    }
    if (gRecord != NULL) {
        fclose(gRecord);
        gRecord = NULL;
    }
    free(gLines);
    gLines = NULL;
}

/* ------------------------------------------------------------------ */
/* Input recording (options.cfg record_input=1)                        */

void JA2RecordInit(void)
{
    if (gActive || !JA2OptionsRecordInput()) {
        return;
    }
    gRecord = fopen("JA2INPUT.txt", "w");
    if (gRecord == NULL) {
        DebugLog("Record: cannot write JA2INPUT.txt");
        return;
    }
    gStartTicks = gRecordLast = SDL_GetTicks();
    fputs("# JA2 PPC input recording (record_input=1); replay with autotest=\n", gRecord);
    DebugLog("Record: player input goes to JA2INPUT.txt");
}

static void RecordLine(const char *format, ...)
{
    Uint32 now = SDL_GetTicks();
    va_list arguments;

    fprintf(gRecord, "# t=%lu\nwait %lu\n", (unsigned long)(now - gStartTicks),
            (unsigned long)(now - gRecordLast));
    gRecordLast = now;
    va_start(arguments, format);
    vfprintf(gRecord, format, arguments);
    va_end(arguments);
    fputc('\n', gRecord);
    /* Flushed per input so a crash keeps everything up to it. */
    fflush(gRecord);
}

/* Called by sgp_sdl.c for every SDL event it hands to the game. */
void JA2RecordEvent(const void *sdlEvent)
{
    const SDL_Event *event = (const SDL_Event *)sdlEvent;

    if (gRecord == NULL || gActive) {
        return;
    }
    switch (event->type) {
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
        /* Control-click is the right button (sgp_sdl.c); its release counts
           as right too, even if Control was let go first. */
        static int controlClick;
        int right = event->button.button == SDL_BUTTON_RIGHT;

        if (event->button.button == SDL_BUTTON_LEFT) {
            if (event->type == SDL_MOUSEBUTTONDOWN)
                controlClick = (SDL_GetModState() & KMOD_CTRL) != 0;
            right = controlClick;
            if (event->type == SDL_MOUSEBUTTONUP)
                controlClick = 0;
        }
        RecordLine("%s %d %d%s", event->type == SDL_MOUSEBUTTONDOWN ? "down" : "up",
                   event->button.x, event->button.y, right ? " right" : "");
        break;
    }
    case SDL_KEYDOWN:
        if (!event->key.repeat) {
            RecordLine("key %s", SDL_GetKeyName(event->key.keysym.sym));
        }
        break;
    default:
        break;
    }
}
