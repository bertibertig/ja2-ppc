#include "ja2_options.h"

#include <Quickdraw.h>

void DebugLog(const char *format, ...);

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Boolean gOptionsLoaded;
static Boolean gSkipIntros;
static Boolean gShowFPS = 1;
static unsigned long gProfileFrames;
static Boolean gProfileUncapped;
static char gProfileLabel[32] = "default";
static char gAutotestScript[32];
static unsigned long gYieldTicks = 60;
static unsigned long gLoadYieldTicks = 12;
static Boolean gDirectPresent = 1;
static Boolean gSwitchDisplay;
static Boolean gRecordInput;

static char *Trim(char *text)
{
    char *end;

    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') {
        ++text;
    }
    end = text + strlen(text);
    while (end > text &&
           (end[-1] == ' ' || end[-1] == '\t' ||
            end[-1] == '\r' || end[-1] == '\n')) {
        --end;
    }
    *end = 0;
    return text;
}

static Boolean EqualIgnoreCase(const char *left, const char *right)
{
    while (*left != 0 && *right != 0) {
        char leftChar = *left++;
        char rightChar = *right++;
        if (leftChar >= 'A' && leftChar <= 'Z') {
            leftChar = (char)(leftChar - 'A' + 'a');
        }
        if (rightChar >= 'A' && rightChar <= 'Z') {
            rightChar = (char)(rightChar - 'A' + 'a');
        }
        if (leftChar != rightChar) {
            return 0;
        }
    }
    return *left == 0 && *right == 0;
}

static Boolean ParseBoolean(const char *value)
{
    return EqualIgnoreCase(value, "1") ||
           EqualIgnoreCase(value, "true") ||
           EqualIgnoreCase(value, "yes") ||
           EqualIgnoreCase(value, "on");
}

static FILE *OpenOptionsFile(const char **path)
{
    FILE *file;

    *path = "options.cfg";
    file = fopen(*path, "r");
    if (file == NULL) {
        *path = ":options.cfg";
        file = fopen(*path, "r");
    }
    return file;
}

void JA2OptionsLoad(void)
{
    FILE *file;
    const char *path;
    char line[160];

    if (gOptionsLoaded) {
        return;
    }
    gOptionsLoaded = 1;
    gSkipIntros = 0;
    gShowFPS = 1;

    file = OpenOptionsFile(&path);
    if (file == NULL) {
        DebugLog("Options: options.cfg not found; skip_intros=0 show_fps=1");
        return;
    }
    DebugLog("Options: reading %s", path);
    while (fgets(line, sizeof(line), file) != NULL) {
        char *key;
        char *value;
        char *separator;

        key = Trim(line);
        if (*key == 0 || *key == '#' || *key == ';') {
            continue;
        }
        separator = strchr(key, '=');
        if (separator == NULL) {
            DebugLog("Options: ignored line without '='");
            continue;
        }
        *separator = 0;
        value = Trim(separator + 1);
        key = Trim(key);
        if (EqualIgnoreCase(key, "skip_intros")) {
            gSkipIntros = ParseBoolean(value);
            DebugLog("Options: skip_intros=%d", gSkipIntros);
        } else if (EqualIgnoreCase(key, "show_fps")) {
            gShowFPS = ParseBoolean(value);
            DebugLog("Options: show_fps=%d", gShowFPS);
        } else if (EqualIgnoreCase(key, "profile_frames")) {
            gProfileFrames = strtoul(value, NULL, 10);
            DebugLog("Options: profile_frames=%lu", gProfileFrames);
        } else if (EqualIgnoreCase(key, "profile_uncapped")) {
            gProfileUncapped = ParseBoolean(value);
            DebugLog("Options: profile_uncapped=%d", gProfileUncapped);
        } else if (EqualIgnoreCase(key, "profile_label")) {
            strncpy(gProfileLabel, value, sizeof(gProfileLabel) - 1);
            gProfileLabel[sizeof(gProfileLabel) - 1] = 0;
            DebugLog("Options: profile_label=%s", gProfileLabel);
        } else if (EqualIgnoreCase(key, "autotest")) {
            strncpy(gAutotestScript, value, sizeof(gAutotestScript) - 1);
            gAutotestScript[sizeof(gAutotestScript) - 1] = 0;
            DebugLog("Options: autotest=%s", gAutotestScript);
        } else if (EqualIgnoreCase(key, "yield_ticks")) {
            gYieldTicks = strtoul(value, NULL, 10);
            DebugLog("Options: yield_ticks=%lu", gYieldTicks);
        } else if (EqualIgnoreCase(key, "load_yield_ticks")) {
            gLoadYieldTicks = strtoul(value, NULL, 10);
            DebugLog("Options: load_yield_ticks=%lu", gLoadYieldTicks);
        } else if (EqualIgnoreCase(key, "direct_present")) {
            gDirectPresent = EqualIgnoreCase(value, "copybits") || ParseBoolean(value);
            DebugLog("Options: direct_present=%d", gDirectPresent);
        } else if (EqualIgnoreCase(key, "display_mode")) {
            gSwitchDisplay = EqualIgnoreCase(value, "switch");
            DebugLog("Options: display_mode=%s", gSwitchDisplay ? "switch" : "window");
        } else if (EqualIgnoreCase(key, "record_input")) {
            gRecordInput = ParseBoolean(value);
            DebugLog("Options: record_input=%d", gRecordInput);
        }
    }
    fclose(file);
    DebugLog("Options: loaded skip_intros=%d show_fps=%d", gSkipIntros, gShowFPS);
}

Boolean JA2OptionsSkipIntros(void)
{
    JA2OptionsLoad();
    return gSkipIntros;
}

Boolean JA2OptionsShowFPS(void)
{
    JA2OptionsLoad();
    return gShowFPS;
}

unsigned long JA2OptionsProfileFrames(void)
{
    JA2OptionsLoad();
    return gProfileFrames;
}

Boolean JA2OptionsProfileUncapped(void)
{
    JA2OptionsLoad();
    return gProfileUncapped;
}

const char *JA2OptionsProfileLabel(void)
{
    JA2OptionsLoad();
    return gProfileLabel;
}

const char *JA2OptionsAutotestScript(void)
{
    JA2OptionsLoad();
    return gAutotestScript;
}

unsigned long JA2OptionsYieldTicks(void)
{
    JA2OptionsLoad();
    return gYieldTicks;
}

unsigned long JA2OptionsLoadYieldTicks(void)
{
    JA2OptionsLoad();
    return gLoadYieldTicks;
}

Boolean JA2OptionsDirectPresent(void)
{
    JA2OptionsLoad();
    return gDirectPresent;
}

Boolean JA2OptionsSwitchDisplay(void)
{
    JA2OptionsLoad();
    return gSwitchDisplay;
}

Boolean JA2OptionsRecordInput(void)
{
    JA2OptionsLoad();
    return gRecordInput;
}
