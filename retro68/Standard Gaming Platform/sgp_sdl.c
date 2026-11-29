/* JA2 PPC: SDL platform layer under the Standard Gaming Platform (see
 * sgp_sdl.h). This file deliberately does not include the SGP's Types.h:
 * the Mac and SDL headers define types of the same names. */

#include <SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Toolbox headers before the Win32 subset, whose ShowCursor/ShowWindow
   macros would clash with the Toolbox. */
#include <CodeFragments.h>
#include <Displays.h>
#include <Events.h>
#include <MacMemory.h>
#include <Menus.h>
#include <Quickdraw.h>
#include <Windows.h>

/* The port tools pull in QuickDraw too. */
#include "../ja2_autotest.h"
#include "../ja2_macdbg.h"
#include "../ja2_options.h"
#include "../ja2_prof.h"
#include "sgp_sdl.h"
#include "sgp_win32.h"

#define SGP_SCREEN_WIDTH 640
#define SGP_SCREEN_HEIGHT 480

/* Shared with the autotest (ja2_autotest.c), which pushes SDL events into
   this window and saves its surface. */
SDL_Window *gWindow;

/* Owned by the original SGP. */
extern unsigned char gfProgramIsRunning; /* BOOLEAN */
extern unsigned int guiCurrentScreen; /* gameloop.c */
extern void (*gpSGPDDPresent)(const unsigned short *pixels, unsigned int pitch,
                              unsigned int width, unsigned int height,
                              const RECT *rects, unsigned int rectCount);

/* sdl2macos9: the native window (macvideo.c) and, with patch 0003, the
   ticks between two WaitNextEvent yields and a hook around each yield
   (taken over from RA2/Siedler 4 PPC, docs/plan.md m3.4). */
extern WindowPtr macwindow;
extern unsigned long Mac_YieldTicks;
extern void (*Mac_YieldHook)(int after);

/* The picture last presented (the front buffer of the flip chain; valid
   until the next flip): redrawn when the window is uncovered, and the
   source of the autotest's screenshots. */
static const unsigned short *gFrontPixels;
static unsigned int gFrontPitch, gFrontWidth, gFrontHeight;
/* options.cfg direct_present: one CopyBits per changed rectangle from the
   front buffer into the window (the ATI driver accelerates it; Siedler 4
   PPC findings "Present cost": 47.6 ms through SDL vs. 22.1 ms per full
   picture at 1024x768) instead of SDL_BlitSurface into SDL's window buffer
   and SDL's CopyBits from there. */
static int gDirectPresent;
static void PresentFront(void);

static int gLeftDown;
static int gRightDown;
static int gRightFromControlClick;

void DebugLog(const char *format, ...)
{
#if defined(JA2_DEBUG_BUILD)
    char line[512];
    va_list arguments;
    FILE *file;

    va_start(arguments, format);
    vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    JA2AutotestLogLine(line);
    JA2MacDbgLog(line);
    /* Opened per line so the log survives a crash. */
    file = fopen("JA2PPC-Debug.log", "a");
    if (file != NULL) {
        fprintf(file, "%7lu ", (unsigned long)SDL_GetTicks());
        fputs(line, file);
        fputc('\n', file);
        fclose(file);
    }
#else
    (void)format;
#endif
}

/* ------------------------------------------------------------------ */
/* Mouse                                                               */

static void ClampToClip(LONG *x, LONG *y)
{
    RECT clip;
    if (*x < 0)
        *x = 0;
    if (*y < 0)
        *y = 0;
    if (*x >= SGP_SCREEN_WIDTH)
        *x = SGP_SCREEN_WIDTH - 1;
    if (*y >= SGP_SCREEN_HEIGHT)
        *y = SGP_SCREEN_HEIGHT - 1;
    /* ClipCursor keeps the Windows pointer inside the rectangle, right and
       bottom exclusive. */
    if (SGPGetCursorClip(&clip)) {
        if (*x < clip.left)
            *x = clip.left;
        if (*y < clip.top)
            *y = clip.top;
        if (*x >= clip.right)
            *x = clip.right - 1;
        if (*y >= clip.bottom)
            *y = clip.bottom - 1;
    }
}

static void MousePosition(LONG *x, LONG *y)
{
    int mouseX, mouseY;
    JA2AutotestGetMouseState(&mouseX, &mouseY);
    *x = mouseX;
    *y = mouseY;
    ClampToClip(x, y);
}

static void CursorPos(LONG *x, LONG *y)
{
    MousePosition(x, y);
}

static void WarpMouse(LONG x, LONG y)
{
    if (gWindow)
        SDL_WarpMouseInWindow(gWindow, (int)x, (int)y);
}

static void MouseButton(const SDL_MouseButtonEvent *button, int down)
{
    LONG x = button->x, y = button->y;
    int right = button->button == SDL_BUTTON_RIGHT;

    ClampToClip(&x, &y);
    /* One-button Mac mice and the PowerBook trackpad: Control-click is the
       right button, as for contextual menus in Mac OS. */
    if (button->button == SDL_BUTTON_LEFT) {
        if (down && (SDL_GetModState() & KMOD_CTRL)) {
            gRightFromControlClick = 1;
            right = 1;
        } else if (!down && gRightFromControlClick) {
            gRightFromControlClick = 0;
            right = 1;
        }
    } else if (!right) {
        return;
    }
    if (right) {
        if (down == gRightDown)
            return;
        gRightDown = down;
        SGPCallMouseHook(down ? WM_RBUTTONDOWN : WM_RBUTTONUP, x, y);
    } else {
        if (down == gLeftDown)
            return;
        gLeftDown = down;
        SGPCallMouseHook(down ? WM_LBUTTONDOWN : WM_LBUTTONUP, x, y);
    }
}

/* ------------------------------------------------------------------ */
/* Keyboard                                                            */

typedef struct {
    SDL_Keycode key;
    unsigned char virtualKey;
    unsigned char scanCode; /* PC set 1, as Windows reports it */
    unsigned char extended;
} SGPKeyMap;

/* Windows virtual-key codes and scan codes of a German keyboard (the
   letters and digits are mapped below by character). The scan codes matter
   for the numeric keypad: input.c's KeyChange tells keypad keys from the
   separate navigation keys by them. */
static const SGPKeyMap gKeyMap[] = {
    {SDLK_BACKSPACE, 8, 14, 0},
    {SDLK_TAB, 9, 15, 0},
    {SDLK_RETURN, 13, 28, 0},
    {SDLK_KP_ENTER, 13, 28, 1},
    {SDLK_LSHIFT, 16, 42, 0},
    {SDLK_RSHIFT, 16, 54, 0},
    {SDLK_LCTRL, 17, 29, 0},
    {SDLK_RCTRL, 17, 29, 1},
    {SDLK_LALT, 18, 56, 0},
    {SDLK_RALT, 18, 56, 1},
    {SDLK_PAUSE, 19, 69, 0},
    {SDLK_CAPSLOCK, 20, 58, 0},
    {SDLK_ESCAPE, 27, 1, 0},
    {SDLK_SPACE, 32, 57, 0},
    {SDLK_PAGEUP, 33, 73, 1},
    {SDLK_PAGEDOWN, 34, 81, 1},
    {SDLK_END, 35, 79, 1},
    {SDLK_HOME, 36, 71, 1},
    {SDLK_LEFT, 37, 75, 1},
    {SDLK_UP, 38, 72, 1},
    {SDLK_RIGHT, 39, 77, 1},
    {SDLK_DOWN, 40, 80, 1},
    {SDLK_PRINTSCREEN, 44, 55, 1},
    {SDLK_INSERT, 45, 82, 1},
    {SDLK_DELETE, 46, 83, 1},
    {SDLK_KP_0, 96, 82, 0},
    {SDLK_KP_1, 97, 79, 0},
    {SDLK_KP_2, 98, 80, 0},
    {SDLK_KP_3, 99, 81, 0},
    {SDLK_KP_4, 100, 75, 0},
    {SDLK_KP_5, 101, 76, 0},
    {SDLK_KP_6, 102, 77, 0},
    {SDLK_KP_7, 103, 71, 0},
    {SDLK_KP_8, 104, 72, 0},
    {SDLK_KP_9, 105, 73, 0},
    {SDLK_KP_MULTIPLY, 106, 55, 0},
    {SDLK_KP_PLUS, 107, 78, 0},
    {SDLK_KP_MINUS, 109, 74, 0},
    {SDLK_KP_PERIOD, 110, 83, 0},
    {SDLK_KP_DIVIDE, 111, 53, 1},
    {SDLK_F1, 112, 59, 0},
    {SDLK_F2, 113, 60, 0},
    {SDLK_F3, 114, 61, 0},
    {SDLK_F4, 115, 62, 0},
    {SDLK_F5, 116, 63, 0},
    {SDLK_F6, 117, 64, 0},
    {SDLK_F7, 118, 65, 0},
    {SDLK_F8, 119, 66, 0},
    {SDLK_F9, 120, 67, 0},
    {SDLK_F10, 121, 68, 0},
    {SDLK_F11, 122, 87, 0},
    {SDLK_F12, 123, 88, 0},
    {SDLK_NUMLOCKCLEAR, 144, 69, 0},
    {SDLK_SCROLLLOCK, 145, 70, 0},
    /* German layout: VK_OEM_* by key position. */
    {0xFC /* ü */, 186, 26, 0},
    {SDLK_PLUS, 187, 27, 0},
    {SDLK_COMMA, 188, 51, 0},
    {SDLK_MINUS, 189, 53, 0},
    {SDLK_PERIOD, 190, 52, 0},
    {SDLK_HASH, 191, 43, 0},
    {0xF6 /* ö */, 192, 39, 0},
    {0xDF /* ß */, 219, 12, 0},
    {SDLK_CARET, 220, 41, 0},
    {0xB4 /* ´ */, 221, 13, 0},
    {0xE4 /* ä */, 222, 40, 0},
    {SDLK_LESS, 226, 86, 0},
};

static const unsigned char gLetterScanCodes[26] = {
    30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
    49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 44, 21,
};
static const unsigned char gDigitScanCodes[10] = {11, 2, 3, 4, 5, 6, 7, 8, 9, 10};

static int VirtualKey(SDL_Keycode key, DWORD *virtualKey, DWORD *scanCode, DWORD *extended)
{
    size_t index;
    *extended = 0;
    if (key >= SDLK_a && key <= SDLK_z) {
        *virtualKey = (DWORD)('A' + (key - SDLK_a));
        *scanCode = gLetterScanCodes[key - SDLK_a];
        return 1;
    }
    if (key >= SDLK_0 && key <= SDLK_9) {
        *virtualKey = (DWORD)key;
        *scanCode = gDigitScanCodes[key - SDLK_0];
        return 1;
    }
    for (index = 0; index < sizeof(gKeyMap) / sizeof(gKeyMap[0]); ++index) {
        if (gKeyMap[index].key == key) {
            *virtualKey = gKeyMap[index].virtualKey;
            *scanCode = gKeyMap[index].scanCode;
            *extended = gKeyMap[index].extended;
            return 1;
        }
    }
    return 0;
}

static void Key(const SDL_KeyboardEvent *event, int down)
{
    DWORD virtualKey, scanCode, extended, keyData;

    if (down && event->keysym.sym == SDLK_q && (event->keysym.mod & KMOD_GUI)) {
        DebugLog("SGP: Command-Q, quitting");
        gfProgramIsRunning = FALSE;
        return;
    }
    if (!VirtualKey(event->keysym.sym, &virtualKey, &scanCode, &extended)) {
        DebugLog("SGP: no Windows key for SDL key %d", (int)event->keysym.sym);
        return;
    }
    /* WM_KEYDOWN/WM_KEYUP lParam layout. */
    keyData = 1 | (scanCode << 16) | (extended << 24);
    if (!down)
        keyData |= 0xC0000000UL;
    else if (event->repeat)
        keyData |= 0x40000000UL;
    SGPCallKeyboardHook(virtualKey, keyData);
}

/* ------------------------------------------------------------------ */
/* Events                                                              */

static void HandleEvent(const SDL_Event *event)
{
    JA2RecordEvent(event);
    switch (event->type) {
    case SDL_WINDOWEVENT:
        /* Uncovered or moved: the game redraws only what it changes, so the
           whole picture goes to the window again. */
        if (event->window.event == SDL_WINDOWEVENT_EXPOSED)
            PresentFront();
        break;
    case SDL_QUIT:
        DebugLog("SGP: window close requested");
        gfProgramIsRunning = FALSE;
        break;
    case SDL_KEYDOWN:
        Key(&event->key, 1);
        break;
    case SDL_KEYUP:
        Key(&event->key, 0);
        break;
    case SDL_MOUSEMOTION: {
        LONG x = event->motion.x, y = event->motion.y;
        ClampToClip(&x, &y);
        SGPCallMouseHook(WM_MOUSEMOVE, x, y);
        break;
    }
    case SDL_MOUSEBUTTONDOWN:
        MouseButton(&event->button, 1);
        break;
    case SDL_MOUSEBUTTONUP:
        MouseButton(&event->button, 0);
        break;
    case SDL_MOUSEWHEEL: {
        LONG x, y;
        MousePosition(&x, &y);
        PostMessage((HWND)1, WM_MOUSEWHEEL, (WPARAM)((event->wheel.y * WHEEL_DELTA) << 16),
                    (LPARAM)((y << 16) | (x & 0xffff)));
        break;
    }
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Yields (RA2 PPC "RA2LoadYield")                                     */

static unsigned long gLoadYieldTicks = 12;
static unsigned long gLastPumpTicks;

#if defined(JA2_PROFILE)
static void YieldHook(int after)
{
    if (after)
        JA2_PROF_END(JA2_PROF_YIELD);
    else
        JA2_PROF_BEGIN(JA2_PROF_YIELD);
}
#endif

/* Startup and, later, map loads run for seconds without the message pump;
   Mac OS 9's cooperative multitasking then starves every other process
   (macdbg's agent stops answering, the Finder freezes). WaitNextEvent with
   an empty mask takes no event (mouse and keys stay queued for SDL and the
   game) but hands the CPU to the other processes. Called by the file
   layer (sgp_win32.c) on every open and read. */
void SGPPlatformLoadYield(void)
{
    unsigned long now = TickCount();
    EventRecord event;

    if (gLoadYieldTicks == 0 || now - gLastPumpTicks < gLoadYieldTicks)
        return;
    JA2_PROF_BEGIN(JA2_PROF_YIELD);
    WaitNextEvent(0, &event, 0, NULL);
    JA2_PROF_END(JA2_PROF_YIELD);
    gLastPumpTicks = TickCount();
}

static void PumpEvents(BOOL wait)
{
    SDL_Event event;
    gLastPumpTicks = TickCount();
    JA2_PROF_BEGIN(JA2_PROF_EVENTS);
    if (wait && SDL_WaitEventTimeout(&event, 100))
        HandleEvent(&event);
    while (SDL_PollEvent(&event))
        HandleEvent(&event);
    JA2_PROF_END(JA2_PROF_EVENTS);
}

/* ------------------------------------------------------------------ */
/* Presentation                                                        */

/* The software DirectDraw passes the areas that changed since the last
   present (rects NULL: all of it); only those are converted and copied to
   the window. A full 640x480 present costs about 30 ms on the G3/333. */
/* One CopyBits per rectangle from the RGB555 front buffer (as a PixMap)
   into the window's port, the same call SDL makes from its own buffer
   (macvideo.c), so clipping, window position and a 32-bit screen are
   handled by QuickDraw. rects NULL: all of it. */
static void PresentCopyBits(const unsigned short *pixels, unsigned int pitch, unsigned int width,
                            unsigned int height, const RECT *rects, unsigned int rectCount)
{
    static PixMap source;
    GrafPtr saved;
    Rect area;
    unsigned int index;

    source.baseAddr = (Ptr)pixels;
    source.rowBytes = (short)(pitch | 0x8000);
    source.bounds.left = 0;
    source.bounds.top = 0;
    source.bounds.right = (short)width;
    source.bounds.bottom = (short)height;
    source.pmVersion = 0;
    source.packType = 0;
    source.packSize = 0;
    source.hRes = source.vRes = 72L << 16;
    source.pixelType = RGBDirect;
    source.pixelSize = 16;
    source.cmpCount = 3;
    source.cmpSize = 5;
    source.pmTable = (**(**GetMainDevice()).gdPMap).pmTable;
    GetPort(&saved);
    SetPort((GrafPtr)macwindow);
    if (rects == NULL) {
        CopyBits((BitMap *)&source, &((GrafPtr)macwindow)->portBits, &source.bounds, &source.bounds,
                 srcCopy, NULL);
    } else {
        for (index = 0; index < rectCount; ++index) {
            area.left = (short)rects[index].left;
            area.top = (short)rects[index].top;
            area.right = (short)rects[index].right;
            area.bottom = (short)rects[index].bottom;
            if (area.left < area.right && area.top < area.bottom)
                CopyBits((BitMap *)&source, &((GrafPtr)macwindow)->portBits, &area, &area, srcCopy,
                         NULL);
        }
    }
    SetPort(saved);
}

static void PresentSDL(const unsigned short *pixels, unsigned int pitch, unsigned int width,
                       unsigned int height, const RECT *rects, unsigned int rectCount);

static void Present(const unsigned short *pixels, unsigned int pitch, unsigned int width,
                    unsigned int height, const RECT *rects, unsigned int rectCount)
{
    gFrontPixels = pixels;
    gFrontPitch = pitch;
    gFrontWidth = width;
    gFrontHeight = height;
    if (rects != NULL && rectCount == 0)
        return;
    if (gDirectPresent) {
        JA2_PROF_BEGIN(JA2_PROF_PRESENT);
        PresentCopyBits(pixels, pitch, width, height, rects, rectCount);
        JA2_PROF_END(JA2_PROF_PRESENT);
        return;
    }
    PresentSDL(pixels, pitch, width, height, rects, rectCount);
}

/* The last picture again, whole (window uncovered). */
static void PresentFront(void)
{
    if (gFrontPixels != NULL)
        Present(gFrontPixels, gFrontPitch, gFrontWidth, gFrontHeight, NULL, 0);
}

/* The autotest's screenshots: the game's picture itself (RGB555), whatever
   the present path; the caller frees the surface. */
SDL_Surface *SGPPlatformCreateShotSurface(void)
{
    if (gFrontPixels == NULL)
        return NULL;
    return SDL_CreateRGBSurfaceWithFormatFrom((void *)gFrontPixels, (int)gFrontWidth,
                                              (int)gFrontHeight, 16, (int)gFrontPitch,
                                              SDL_PIXELFORMAT_RGB555);
}

/* The old path (direct_present=sdl): convert into SDL's window buffer,
   then SDL copies it to the window. */
static void PresentSDL(const unsigned short *pixels, unsigned int pitch, unsigned int width,
                       unsigned int height, const RECT *rects, unsigned int rectCount)
{
    SDL_Surface *frame, *window;
    SDL_Rect areas[64];
    unsigned int index;
    int count = 0;
    window = SDL_GetWindowSurface(gWindow);
    if (window == NULL) {
        DebugLog("SGP present: SDL_GetWindowSurface failed: %s", SDL_GetError());
        return;
    }
    frame = SDL_CreateRGBSurfaceWithFormatFrom((void *)pixels, (int)width, (int)height, 16,
                                               (int)pitch, SDL_PIXELFORMAT_RGB555);
    if (frame == NULL) {
        DebugLog("SGP present: cannot wrap the primary surface: %s", SDL_GetError());
        return;
    }
    /* The only conversion out of RGB555, into the display's format. */
    JA2_PROF_BEGIN(JA2_PROF_BLIT);
    if (rects == NULL || rectCount > sizeof(areas) / sizeof(areas[0])) {
        if (SDL_BlitSurface(frame, NULL, window, NULL) != 0)
            DebugLog("SGP present: SDL_BlitSurface failed: %s", SDL_GetError());
    } else {
        for (index = 0; index < rectCount; ++index) {
            SDL_Rect area;

            area.x = (int)rects[index].left;
            area.y = (int)rects[index].top;
            area.w = (int)(rects[index].right - rects[index].left);
            area.h = (int)(rects[index].bottom - rects[index].top);
            areas[count] = area;
            if (SDL_BlitSurface(frame, &area, window, &areas[count]) != 0)
                DebugLog("SGP present: SDL_BlitSurface failed: %s", SDL_GetError());
            areas[count] = area;
            ++count;
        }
    }
    JA2_PROF_END(JA2_PROF_BLIT);
    SDL_FreeSurface(frame);
    JA2_PROF_BEGIN(JA2_PROF_PRESENT);
    if (count > 0) {
        if (SDL_UpdateWindowSurfaceRects(gWindow, areas, count) != 0)
            DebugLog("SGP present: SDL_UpdateWindowSurfaceRects failed: %s", SDL_GetError());
    } else if (SDL_UpdateWindowSurface(gWindow) != 0) {
        DebugLog("SGP present: SGP primary surface: SDL_UpdateWindowSurface failed: %s",
                 SDL_GetError());
    }
    JA2_PROF_END(JA2_PROF_PRESENT);
}

void SGPPlatformPresentWindowSurface(const char *name)
{
    JA2_PROF_BEGIN(JA2_PROF_PRESENT);
    if (SDL_UpdateWindowSurface(gWindow) != 0)
        DebugLog("SGP present: %s: SDL_UpdateWindowSurface failed: %s", name, SDL_GetError());
    JA2_PROF_END(JA2_PROF_PRESENT);
}

/* ------------------------------------------------------------------ */
/* Full screen (options.cfg display_mode=switch; from RA2 PPC sdl.c)    */

/* The Display Manager switches the main screen to 640x480 in thousands of
   colors where it offers that mode, as the original's exclusive
   DirectDraw mode did on Windows; the desktop's mode, the menu bar and the
   PowerBook's Control Strip come back on quit. Without such a mode the
   game stays in its window. */
typedef struct {
    unsigned long width, height;
    unsigned long mode, depthMode;
    int found, preferred;
} ModeSearch;

static VDSwitchInfoRec gSavedMode;
static int gModeSwitched;

static pascal void ModeIterator(void *userData, DMListIndexType index, DMDisplayModeListEntryPtr info)
{
    ModeSearch *search = (ModeSearch *)userData;
    VDResolutionInfoPtr resolution = info->displayModeResolutionInfo;
    DMDepthInfoBlockPtr depths = info->displayModeDepthBlockInfo;
    int preferred = (info->displayModeFlags & kDisplayModeListNotPreferredMask) == 0;
    unsigned long i;

    (void)index;
    if (resolution == NULL || depths == NULL || info->displayModeSwitchInfo == NULL)
        return;
    if (resolution->csHorizontalPixels != search->width || resolution->csVerticalLines != search->height)
        return;
    if (search->found && (search->preferred || !preferred))
        return;
    for (i = 0; i < depths->depthBlockCount; ++i) {
        DMDepthInfoPtr depth = &depths->depthVPBlock[i];
        if (depth->depthVPBlock != NULL && depth->depthSwitchInfo != NULL &&
            depth->depthVPBlock->vpPixelSize == 16) {
            search->mode = info->displayModeSwitchInfo->csData;
            search->depthMode = depth->depthSwitchInfo->csMode;
            search->found = 1;
            search->preferred = preferred;
            return;
        }
    }
}

static void SwitchDisplay(unsigned long width, unsigned long height)
{
    GDHandle device = GetMainDevice();
    DisplayIDType display;
    DMListIndexType count = 0, index;
    DMListType list = NULL;
    DMDisplayModeListIteratorUPP iterator;
    ModeSearch search;
    Handle state = NULL;
    unsigned long depthMode;
    OSErr error;

    memset(&search, 0, sizeof(search));
    search.width = width;
    search.height = height;
    if (DMGetDisplayIDByGDevice(device, &display, false) != noErr ||
        DMNewDisplayModeList(display, kDMModeListPreferStretchedModesMask | kDMModeListPreferSafeModesMask, 0,
                             &count, &list) != noErr) {
        DebugLog("SGP: display mode list not available; staying in the window");
        return;
    }
    iterator = NewDMDisplayModeListIteratorUPP(ModeIterator);
    for (index = 0; index < count; ++index)
        DMGetIndexedDisplayModeFromList(list, index, 0, iterator, &search);
    DisposeDMDisplayModeListIteratorUPP(iterator);
    DMDisposeList(list);
    if (!search.found) {
        DebugLog("SGP: no %lux%lu mode in thousands of colors; staying in the window", width, height);
        return;
    }
    memset(&gSavedMode, 0, sizeof(gSavedMode));
    if (DMGetDisplayMode(device, &gSavedMode) != noErr) {
        DebugLog("SGP: current display mode unknown; not switching");
        return;
    }
    depthMode = search.depthMode;
    DMBeginConfigureDisplays(&state);
    error = DMSetDisplayMode(device, search.mode, &depthMode, 0, state);
    DMEndConfigureDisplays(state);
    if (error != noErr) {
        DebugLog("SGP: switching to %lux%lu failed (%d)", width, height, (int)error);
        return;
    }
    gModeSwitched = 1;
    DebugLog("SGP: display switched to %lux%lu, mode %lu depth 0x%lx%s", width, height, search.mode,
             search.depthMode, search.preferred ? "" : " (not preferred)");
}

static void RestoreDisplay(void)
{
    Handle state = NULL;
    unsigned long depthMode = gSavedMode.csMode;

    if (!gModeSwitched)
        return;
    gModeSwitched = 0;
    DMBeginConfigureDisplays(&state);
    DMSetDisplayMode(GetMainDevice(), gSavedMode.csData, &depthMode, 0, state);
    DMEndConfigureDisplays(state);
    DebugLog("SGP: display mode restored");
}

/* The PowerBook's Control Strip floats above every window; ControlStripLib
   is missing on Macs without it, so it is looked up at run time. */
typedef pascal Boolean (*ControlStripVisibleProc)(void);
typedef pascal void (*ControlStripShowProc)(Boolean show);
static ControlStripShowProc gShowControlStrip;
static int gControlStripHidden;

static void HideControlStrip(void)
{
    CFragConnectionID connection;
    Ptr main = NULL, visible = NULL, show = NULL;
    Str255 error;

    if (GetSharedLibrary((ConstStr63Param) "\pControlStripLib", kPowerPCCFragArch, kReferenceCFrag,
                         &connection, &main, error) != noErr)
        return;
    if (FindSymbol(connection, (ConstStr255Param) "\pSBIsControlStripVisible", &visible, NULL) != noErr ||
        FindSymbol(connection, (ConstStr255Param) "\pSBShowHideControlStrip", &show, NULL) != noErr)
        return;
    gShowControlStrip = (ControlStripShowProc)show;
    if (((ControlStripVisibleProc)visible)()) {
        gShowControlStrip(false);
        gControlStripHidden = 1;
        DebugLog("SGP: Control Strip hidden");
    }
}

static void RestoreControlStrip(void)
{
    if (gControlStripHidden && gShowControlStrip)
        gShowControlStrip(true);
    gControlStripHidden = 0;
}

/* ------------------------------------------------------------------ */

int SGPPlatformInitialize(void)
{
    SDL_Surface *surface;

    /* First, so macdbg's live log has every line. */
    JA2MacDbgInit();
    DebugLog("JA2 PPC startup: original game on the Mac SGP (language %s)",
#if defined(JA2_LANGUAGE_GERMAN)
             "german"
#else
             "english"
#endif
    );
    JA2OptionsLoad();
    /* Before any sound channel or Time Manager task exists. */
    SGPHoldApplication();
    /* Before SDL_Init, which takes the desktop's size. */
    if (JA2OptionsSwitchDisplay())
        SwitchDisplay(SGP_SCREEN_WIDTH, SGP_SCREEN_HEIGHT);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        RestoreDisplay();
        return 0;
    }
    /* RA2/Siedler 4 PPC: yield to other processes only every
       yield_ticks (default 10 s); each yield can lose a quarter of a
       second to a background process. Input comes from GetOSEvent in
       between (SDL patches 0001, 0003). */
    Mac_YieldTicks = JA2OptionsYieldTicks();
    gLoadYieldTicks = JA2OptionsLoadYieldTicks();
#if defined(JA2_PROFILE)
    Mac_YieldHook = YieldHook;
#endif
    DebugLog("SGP: yield every %lu ticks, during loads every %lu ticks", Mac_YieldTicks,
             gLoadYieldTicks);
    JA2ProfInit();
    gWindow = SDL_CreateWindow("JA2 PPC", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                               SGP_SCREEN_WIDTH, SGP_SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (gWindow == NULL) {
        DebugLog("SGP: SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 0;
    }
    if (gModeSwitched) {
        if (SDL_SetWindowFullscreen(gWindow, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0)
            DebugLog("SGP: full screen failed: %s", SDL_GetError());
        /* The full-screen window lies under the menu bar otherwise. */
        HideMenuBar();
        HideControlStrip();
    }
    surface = SDL_GetWindowSurface(gWindow);
    if (surface != NULL)
        DebugLog("SGP: window surface format %s",
                 SDL_GetPixelFormatName(surface->format->format));
    gDirectPresent = JA2OptionsDirectPresent() && macwindow != NULL;
    DebugLog("SGP: present %s", gDirectPresent ? "with one CopyBits per rectangle (direct)"
                                               : "through the SDL window buffer");
    /* The SGP draws its own mouse cursor into the frame (video.c). */
    SDL_ShowCursor(SDL_DISABLE);

    gpSGPDDPresent = Present;
    gpSGPGetCursorPos = CursorPos;
    gpSGPPumpEvents = PumpEvents;
    gpSGPWarpMouse = WarpMouse;
    JA2AutotestInit();
    JA2RecordInit();
    return 1;
}

void SGPPlatformFrameBegin(void)
{
    JA2ProfFrameBegin();
}

void SGPPlatformShutdown(void)
{
    /* Ends a script the game quit before its end (expect_exit: "done",
       else "interrupted") and closes the input recording. */
    JA2AutotestShutdown();
    JA2ProfShutdown();
    JA2MacDbgShutdown();
    if (gModeSwitched) {
        ShowMenuBar();
        RestoreControlStrip();
        RestoreDisplay();
    }
}

void SGPPlatformFrameEnd(void)
{
    static unsigned int lastScreen = 0xffffffff;
    static unsigned long frames;

    ++frames;
    if (guiCurrentScreen != lastScreen) {
        DebugLog("SGP: frame %lu, screen %u -> %u", frames, lastScreen, guiCurrentScreen);
        lastScreen = guiCurrentScreen;
    }
    JA2ProfFrameEnd();
    JA2AutotestFrame();
    if (JA2ProfShouldQuit()) {
        DebugLog("Profiler: frame limit reached; quitting");
        gfProgramIsRunning = FALSE;
    }
    if (JA2AutotestShouldQuit())
        gfProgramIsRunning = FALSE;
    JA2MacDbgFrame();
    if (JA2MacDbgQuitRequested()) {
        DebugLog("macdbg: quit requested by the host");
        gfProgramIsRunning = FALSE;
    }
}
