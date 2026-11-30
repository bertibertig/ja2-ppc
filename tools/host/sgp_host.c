/* Headless host platform layer for the JA2 PPC port (debugging aid).
 *
 * Replaces Standard Gaming Platform/sgp_sdl.c when tools/host_run.sh
 * builds the same original sources as a 32-bit Linux program: no window,
 * no sound, frames are written as PPM files on request. Little-endian
 * like the x86 original, so it finds logic errors, not byte-order ones.
 *
 * Environment:
 *   SGP_ROOT        bundle directory with Data/ and Ja2.ini (sgp_win32.c)
 *   SGP_HOST_FRAMES quit after this many game loops (default 600; one
 *                   loop takes about 10 ms)
 *   SGP_HOST_SCRIPT "<frame> <command> [args];..." with commands
 *                   shot <name> | move <x> <y> | click <x> <y> [right] |
 *                   key <vk>    (vk = Windows virtual-key code) |
 *                   seed <n>    (reseed rand(), as the autotest command) |
 *                   warp <min>  (advance the game clock, as the autotest command)
 *   SGP_HOST_AUTOTEST  file: run an autotest script (tests/autotest/*.txt,
 *                   format in retro68/ja2_autotest.c) instead of
 *                   SGP_HOST_SCRIPT; times are real milliseconds as on
 *                   the Mac, results go to the log as "Autotest: ..."
 *                   ending with "result=pass|fail|timeout" (tools/regress.sh)
 *   SGP_HOST_OUT    directory for <name>.ppm (default .)
 *   SGP_HOST_RECTLOG set: log the rectangles of every present
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "screenids.h"
#include "sgp_sdl.h"
#include "sgp_win32.h"

void SGPSrand(unsigned int seed);
void WarpGameTime(unsigned int seconds, unsigned char warpCode);
void JA2PPCTestLanded(void);
void JA2PPCTestAfterWarp(void);
#include "ja2_test_hooks.h"

extern unsigned char gfProgramIsRunning;
extern unsigned int guiCurrentScreen;
extern void (*gpSGPDDPresent)(const unsigned short *pixels, unsigned int pitch,
                              unsigned int width, unsigned int height,
                              const RECT *rects, unsigned int rectCount);

static unsigned long gFrame;
static unsigned long gMaxFrames = 600;
static LONG gMouseX = 320, gMouseY = 240;
static unsigned short gLastFrame[640 * 480];
static char gScript[4096];

static void AutotestLogLine(const char *line);

void DebugLog(const char *format, ...)
{
    va_list arguments;
    char line[512];
    va_start(arguments, format);
    vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    fprintf(stderr, "[%5lu] %s\n", gFrame, line);
    AutotestLogLine(line);
}

/* Autotest/options/profiler entry points the SGP files reference. */
void JA2AutotestGetMouseState(int *x, int *y) { *x = (int)gMouseX; *y = (int)gMouseY; }

/* Copies what the Mac window would get: the changed rectangles only (all
   of the frame when rects is NULL), so screenshots show missed areas. */
static void Present(const unsigned short *pixels, unsigned int pitch, unsigned int width, unsigned int height,
                    const RECT *rects, unsigned int rectCount)
{
    unsigned int row, index;
    if (getenv("SGP_HOST_RECTLOG")) {
        if (rects == NULL) DebugLog("present FULL");
        else for (index = 0; index < rectCount; ++index)
            DebugLog("present rect %ld,%ld-%ld,%ld", rects[index].left, rects[index].top, rects[index].right, rects[index].bottom);
    }
    if (rects == NULL) {
        for (row = 0; row < height && row < 480; ++row)
            memcpy(gLastFrame + row * 640, (const char *)pixels + row * pitch, 2 * (width < 640 ? width : 640));
        return;
    }
    for (index = 0; index < rectCount; ++index)
        for (row = (unsigned int)rects[index].top; row < (unsigned int)rects[index].bottom; ++row)
            memcpy(gLastFrame + row * 640 + rects[index].left,
                   (const char *)pixels + row * pitch + 2 * rects[index].left,
                   2 * (size_t)(rects[index].right - rects[index].left));
}

void SGPPlatformPresentWindowSurface(const char *name) { (void)name; }
void SGPPlatformShutdown(void) { }
void SGPPlatformLoadYield(void) { }

static void Shot(const char *name)
{
    char path[512];
    const char *dir = getenv("SGP_HOST_OUT");
    FILE *file;
    int index;
    snprintf(path, sizeof(path), "%s/%s.ppm", dir ? dir : ".", name);
    file = fopen(path, "wb");
    if (!file)
        return;
    fprintf(file, "P6\n640 480\n255\n");
    for (index = 0; index < 640 * 480; ++index) {
        unsigned short p = gLastFrame[index];
        unsigned char rgb[3];
        rgb[0] = (unsigned char)(((p >> 10) & 31) * 255 / 31);
        rgb[1] = (unsigned char)(((p >> 5) & 31) * 255 / 31);
        rgb[2] = (unsigned char)((p & 31) * 255 / 31);
        fwrite(rgb, 1, 3, file);
    }
    fclose(file);
    DebugLog("host: shot %s (screen %u)", path, guiCurrentScreen);
}

static void CursorPos(LONG *x, LONG *y) { *x = gMouseX; *y = gMouseY; }
static void Warp(LONG x, LONG y) { gMouseX = x; gMouseY = y; }


/* ---- Autotest scripts on the host (SGP_HOST_AUTOTEST) ----
   The same commands as retro68/ja2_autotest.c, driving the hooks directly
   instead of pushing SDL events. Key names are SDL's, mapped to the
   Windows virtual keys sgp_sdl.c would produce. */

#define HOST_AT_LINES 1024
static char gAtLines[HOST_AT_LINES][96];
static int gAtCount, gAtNext, gAtActive, gAtFailures, gAtShots;
static unsigned long gAtStart, gAtWaitUntil, gAtDeadline, gAtTimeout = 600000;
static int gAtWaitScreen = -1, gAtWaitLog, gAtWaitFrames;
static char gAtWaitCheck[64];
static unsigned long gAtWaitCheckDeadline;
static char gAtLogText[96];
static long gAtHeldKey = -1;
static int gAtHeldButton;

static const char *gAtScreenNames[] = {
    "main", "difficulty", "intro", "load_game", "options", "credits",
    "laptop", "init", "msgbox", "fade", "map", "game"
};
static const unsigned int gAtScreenIds[] = {
    MAINMENU_SCREEN, GAME_INIT_OPTIONS_SCREEN, INTRO_SCREEN, SAVE_LOAD_SCREEN,
    OPTIONS_SCREEN, CREDIT_SCREEN, LAPTOP_SCREEN, INIT_SCREEN, MSG_BOX_SCREEN,
    FADE_SCREEN, MAP_SCREEN, GAME_SCREEN
};

static unsigned long NowMs(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned long)tv.tv_sec * 1000UL + (unsigned long)(tv.tv_usec / 1000);
}

static void AtLog(const char *format, ...)
{
    va_list arguments;
    char line[512];
    va_start(arguments, format);
    vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    fprintf(stderr, "[%5lu] Autotest: t=%lu %s\n", gFrame, NowMs() - gAtStart, line);
}

static void AutotestLogLine(const char *line)
{
    if (gAtActive && gAtWaitLog && strstr(line, gAtLogText) != NULL)
        gAtWaitLog = 0;
}

static int AtScreen(const char *name)
{
    int index;
    for (index = 0; index < (int)(sizeof(gAtScreenNames) / sizeof(gAtScreenNames[0])); ++index)
        if (!strcmp(gAtScreenNames[index], name))
            return index;
    return -1;
}

static const char *AtCurrent(void)
{
    int index;
    for (index = 0; index < (int)(sizeof(gAtScreenIds) / sizeof(gAtScreenIds[0])); ++index)
        if (gAtScreenIds[index] == guiCurrentScreen)
            return gAtScreenNames[index];
    return "unknown";
}

static long AtKey(const char *name)
{
    static const struct { const char *name; long vk; } keys[] = {
        { "Escape", 27 }, { "Return", 13 }, { "Space", 32 }, { "Tab", 9 },
        { "Backspace", 8 }, { "Delete", 46 }, { "Insert", 45 }, { "Home", 36 },
        { "End", 35 }, { "PageUp", 33 }, { "PageDown", 34 }, { "Left", 37 },
        { "Up", 38 }, { "Right", 39 }, { "Down", 40 }, { "Left Shift", 16 },
        { "Left Ctrl", 17 }, { "Left Alt", 18 }
    };
    int index;
    if (name[0] && !name[1]) {
        char c = name[0];
        if (c >= 'a' && c <= 'z') c -= 32;
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
            return c;
    }
    if ((name[0] == 'F' || name[0] == 'f') && name[1] >= '1' && name[1] <= '9') {
        int n = atoi(name + 1);
        if (n >= 1 && n <= 12)
            return 111 + n;
    }
    for (index = 0; index < (int)(sizeof(keys) / sizeof(keys[0])); ++index)
        if (!strcasecmp(keys[index].name, name))
            return keys[index].vk;
    return -1;
}

static void AtFinish(const char *reason)
{
    AtLog("result=%s failures=%d shots=%d frames=%lu",
          gAtFailures == 0 && !strcmp(reason, "done") ? "pass" : (!strcmp(reason, "done") ? "fail" : reason),
          gAtFailures, gAtShots, gFrame);
    gAtActive = 0;
    gfProgramIsRunning = 0;
}

static void AtLoad(const char *path)
{
    FILE *file = fopen(path, "r");
    char line[96];
    if (file == NULL) {
        fprintf(stderr, "host: autotest script %s not found\n", path);
        exit(2);
    }
    while (gAtCount < HOST_AT_LINES && fgets(line, sizeof(line), file)) {
        char *end = line + strlen(line);
        while (end > line && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' '))
            *--end = 0;
        if (line[0] == 0 || line[0] == '#')
            continue;
        strcpy(gAtLines[gAtCount++], line);
    }
    fclose(file);
    gAtActive = 1;
    gAtStart = NowMs();
    gMaxFrames = (unsigned long)-1;
    AtLog("start %s lines=%d", path, gAtCount);
}

FILE *SGPFOpen(const char *windowsPath, const char *mode);

/* Returns 1 when the command waits (input yields a frame). */
static int AtCommand(char *line)
{
    char command[24] = "", *argument = line;
    int x = 0, y = 0;
    char extra[16] = "";
    while (*argument && *argument != ' ')
        ++argument;
    snprintf(command, sizeof(command), "%.*s", (int)(argument - line), line);
    while (*argument == ' ')
        ++argument;

    if (!strcmp(command, "wait")) {
        gAtWaitUntil = NowMs() + strtoul(argument, NULL, 10);
        return 1;
    }
    if (!strcmp(command, "frames")) {
        gAtWaitFrames = atoi(argument);
        return 1;
    }
    if (!strcmp(command, "move") || !strcmp(command, "click") || !strcmp(command, "down") || !strcmp(command, "up")) {
        int right;
        sscanf(argument, "%d %d %15s", &x, &y, extra);
        right = !strcmp(extra, "right");
        gMouseX = x; gMouseY = y;
        SGPCallMouseHook(WM_MOUSEMOVE, gMouseX, gMouseY);
        if (command[0] == 'c' || command[0] == 'd')
            SGPCallMouseHook(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, gMouseX, gMouseY);
        if (command[0] == 'c' || command[0] == 'u')
            SGPCallMouseHook(right ? WM_RBUTTONUP : WM_LBUTTONUP, gMouseX, gMouseY);
        AtLog("%s %d %d%s", command, x, y, right ? " right" : "");
        return 1;
    }
    if (!strcmp(command, "check") || !strcmp(command, "waitcheck")) {
        char text[96];
        int result = JA2TestCheck(argument, text, sizeof(text));
        if (result < 0) {
            ++gAtFailures;
            AtLog("FAIL %s", text);
            return 0;
        }
        if (command[0] == 'w') {
            char *space = strrchr(argument, ' ');
            *space = 0;
            snprintf(gAtWaitCheck, sizeof(gAtWaitCheck), "%s", argument);
            gAtWaitCheckDeadline = NowMs() + strtoul(space + 1, NULL, 10);
            return 1;
        }
        if (result) {
            AtLog("ok check %s", text);
        } else {
            ++gAtFailures;
            AtLog("FAIL check %s", text);
        }
        return 0;
    }
    if (!strcmp(command, "if")) {
        char text[96], then[96];
        char *rest;
        int result = JA2TestIf(argument, &rest, text, sizeof(text));
        if (result < 0) {
            ++gAtFailures;
            AtLog("FAIL %s", text);
            return 0;
        }
        AtLog("if %s: %s", text, result ? "yes" : "no");
        snprintf(then, sizeof(then), "%s", rest);
        return result ? AtCommand(then) : 0;
    }
    if (!strcmp(command, "state")) {
        char text[320];
        JA2TestState(text, sizeof(text));
        AtLog("state %s", text);
        return 0;
    }
    if (!strcmp(command, "move_at") || !strcmp(command, "click_at")) {
        int right = JA2TestRightButton(argument);
        if (!JA2PPCTestScreenPos(argument, &x, &y)) {
            ++gAtFailures;
            AtLog("FAIL %s: no '%s'", command, argument);
            return 0;
        }
        gMouseX = x; gMouseY = y;
        SGPCallMouseHook(WM_MOUSEMOVE, gMouseX, gMouseY);
        if (command[0] == 'c') {
            /* The tactical UI polls the button state each frame: release later. */
            SGPCallMouseHook(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, gMouseX, gMouseY);
            gAtHeldButton = right ? 2 : 1;
            gAtWaitUntil = NowMs() + 150;
        }
        AtLog("%s %s = %d,%d", command, argument, x, y);
        return 1;
    }
    if (!strcmp(command, "key")) {
        char name[32] = "";
        unsigned long ms = 0;
        long vk;
        sscanf(argument, "%31s %lu", name, &ms);
        vk = AtKey(name);
        if (vk < 0) {
            ++gAtFailures;
            AtLog("FAIL unknown key name '%s'", argument);
            return 0;
        }
        SGPCallKeyboardHook((DWORD)vk, 1);
        if (ms > 0) {
            gAtHeldKey = vk;
            gAtWaitUntil = NowMs() + ms;
        } else {
            SGPCallKeyboardHook((DWORD)vk, 0xC0000001UL);
        }
        AtLog("key %s", argument);
        return 1;
    }
    if (!strcmp(command, "shot")) {
        Shot(argument);
        ++gAtShots;
        AtLog("shot %s", argument);
        return 0;
    }
    if (!strcmp(command, "expect")) {
        if (!strcmp(AtCurrent(), argument)) {
            AtLog("ok expect %s", argument);
        } else {
            ++gAtFailures;
            AtLog("FAIL expect %s actual=%s", argument, AtCurrent());
        }
        return 0;
    }
    if (!strcmp(command, "waitfor")) {
        char screen[16];
        unsigned long limit = 0;
        if (sscanf(argument, "%15s %lu", screen, &limit) != 2 || AtScreen(screen) < 0) {
            ++gAtFailures;
            AtLog("FAIL bad waitfor '%s'", argument);
            return 0;
        }
        gAtWaitScreen = AtScreen(screen);
        gAtDeadline = NowMs() + limit;
        return 1;
    }
    if (!strcmp(command, "wait_log")) {
        unsigned long limit = 60000;
        char *space = strrchr(argument, ' ');
        if (space && space[1] >= '0' && space[1] <= '9') {
            limit = strtoul(space + 1, NULL, 10);
            *space = 0;
        }
        snprintf(gAtLogText, sizeof(gAtLogText), "%s", argument);
        gAtWaitLog = 1;
        gAtDeadline = NowMs() + limit;
        return 1;
    }
    if (!strcmp(command, "file")) {
        FILE *file = SGPFOpen(argument, "rb");
        if (file) {
            fclose(file);
            AtLog("ok file %s", argument);
        } else {
            ++gAtFailures;
            AtLog("FAIL file %s not found", argument);
        }
        return 0;
    }
    if (!strcmp(command, "seed")) {
        SGPSrand((unsigned int)strtoul(argument, NULL, 10));
        AtLog("seed %s", argument);
        return 0;
    }
    if (!strcmp(command, "warp")) {
        unsigned long minutes = strtoul(argument, NULL, 10), done;
        for (done = 0; done < minutes; done += 15)
            WarpGameTime((unsigned int)((minutes - done < 15 ? minutes - done : 15) * 60), 1);
        JA2PPCTestAfterWarp();
        AtLog("warp %lu minutes", minutes);
        return 0;
    }
    if (!strcmp(command, "landed")) {
        JA2PPCTestLanded();
        AtLog("landed");
        return 0;
    }
    if (!strcmp(command, "timeout")) {
        gAtTimeout = strtoul(argument, NULL, 10) * 1000UL;
        return 0;
    }
    if (!strcmp(command, "mark") || !strcmp(command, "log")) {
        AtLog("%s %s", command, argument);
        return 0;
    }
    if (!strcmp(command, "quit") || !strcmp(command, "expect_exit")) {
        gAtNext = gAtCount;
        return 1;
    }
    ++gAtFailures;
    AtLog("FAIL bad command '%s %s'", command, argument);
    return 0;
}

static void AtFrame(void)
{
    unsigned long now = NowMs();
    if (!gAtActive)
        return;
    if (now - gAtStart > gAtTimeout) {
        AtFinish("timeout");
        return;
    }
    if (gAtWaitScreen >= 0) {
        if (!strcmp(AtCurrent(), gAtScreenNames[gAtWaitScreen])) {
            AtLog("ok waitfor %s", gAtScreenNames[gAtWaitScreen]);
            gAtWaitScreen = -1;
        } else if ((long)(now - gAtDeadline) >= 0) {
            ++gAtFailures;
            AtLog("FAIL waitfor %s actual=%s", gAtScreenNames[gAtWaitScreen], AtCurrent());
            gAtWaitScreen = -1;
        } else {
            return;
        }
    }
    if (gAtWaitLog) {
        if ((long)(now - gAtDeadline) < 0)
            return;
        ++gAtFailures;
        AtLog("FAIL wait_log '%s' timed out", gAtLogText);
        gAtWaitLog = 0;
    }
    if (gAtWaitCheck[0]) {
        char text[96];
        if (JA2TestCheck(gAtWaitCheck, text, sizeof(text)) > 0) {
            AtLog("ok waitcheck %s", text);
            gAtWaitCheck[0] = 0;
        } else if ((long)(now - gAtWaitCheckDeadline) >= 0) {
            ++gAtFailures;
            AtLog("FAIL waitcheck %s timed out", text);
            gAtWaitCheck[0] = 0;
        } else {
            return;
        }
    }
    if (gAtWaitFrames > 0) {
        --gAtWaitFrames;
        return;
    }
    if ((long)(now - gAtWaitUntil) < 0)
        return;
    if (gAtHeldButton) {
        SGPCallMouseHook(gAtHeldButton == 2 ? WM_RBUTTONUP : WM_LBUTTONUP, gMouseX, gMouseY);
        gAtHeldButton = 0;
        return;
    }
    if (gAtHeldKey >= 0) {
        SGPCallKeyboardHook((DWORD)gAtHeldKey, 0xC0000001UL);
        gAtHeldKey = -1;
        return;
    }
    while (gAtNext < gAtCount) {
        char line[96];
        strcpy(line, gAtLines[gAtNext++]);
        if (AtCommand(line))
            return;
    }
    AtFinish("done");
}

static void RunScript(void)
{
    char *entry = gScript;
    while (*entry) {
        char *next = strchr(entry, ';');
        char command[32] = "", a[64] = "", b[32] = "", c[32] = "";
        unsigned long frame;
        if (next)
            *next = 0;
        if (sscanf(entry, "%lu %31s %63s %31s %31s", &frame, command, a, b, c) >= 2 && frame == gFrame) {
            if (!strcmp(command, "shot")) {
                Shot(a);
            } else if (!strcmp(command, "move")) {
                gMouseX = atol(a); gMouseY = atol(b);
                SGPCallMouseHook(WM_MOUSEMOVE, gMouseX, gMouseY);
            } else if (!strcmp(command, "click")) {
                int right = !strcmp(c, "right");
                gMouseX = atol(a); gMouseY = atol(b);
                SGPCallMouseHook(WM_MOUSEMOVE, gMouseX, gMouseY);
                SGPCallMouseHook(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, gMouseX, gMouseY);
                SGPCallMouseHook(right ? WM_RBUTTONUP : WM_LBUTTONUP, gMouseX, gMouseY);
            } else if (!strcmp(command, "warp")) {
                unsigned long minutes = strtoul(a, NULL, 10), done;
                for (done = 0; done < minutes; done += 15)
                    WarpGameTime((unsigned int)((minutes - done < 15 ? minutes - done : 15) * 60), 1);
                JA2PPCTestAfterWarp();
            } else if (!strcmp(command, "landed")) {
                JA2PPCTestLanded();
            } else if (!strcmp(command, "seed")) {
                SGPSrand((unsigned int)strtoul(a, NULL, 10));
            } else if (!strcmp(command, "key")) {
                DWORD vk = (DWORD)atol(a);
                SGPCallKeyboardHook(vk, 1);
                SGPCallKeyboardHook(vk, 0xC0000001UL);
            }
        }
        if (!next)
            break;
        *next = ';';
        entry = next + 1;
    }
}

static void Pump(BOOL wait) { (void)wait; }

int SGPPlatformInitialize(void)
{
    const char *frames = getenv("SGP_HOST_FRAMES");
    const char *script = getenv("SGP_HOST_SCRIPT");
    if (frames)
        gMaxFrames = strtoul(frames, NULL, 10);
    if (script)
        strncpy(gScript, script, sizeof(gScript) - 1);
    if (getenv("SGP_HOST_AUTOTEST"))
        AtLoad(getenv("SGP_HOST_AUTOTEST"));
    gpSGPDDPresent = Present;
    gpSGPGetCursorPos = CursorPos;
    gpSGPPumpEvents = Pump;
    gpSGPWarpMouse = Warp;
    return 1;
}

void SGPPlatformFrameBegin(void)
{
    RunScript();
    AtFrame();
}

void SGPPlatformFrameEnd(void)
{
    static unsigned int lastScreen = 0xffffffff;
    if (guiCurrentScreen != lastScreen) {
        DebugLog("host: screen %u -> %u", lastScreen, guiCurrentScreen);
        lastScreen = guiCurrentScreen;
    }
    /* About 100 frames per second, so frame numbers in scripts map to
       game time (the menus wait on the JA2 clock). */
    usleep(10000);
    if (++gFrame >= gMaxFrames)
        gfProgramIsRunning = 0;
}

int main(int argc, char *argv[])
{
    extern int SDL_main(int, char **);
    return SDL_main(argc, argv);
}
