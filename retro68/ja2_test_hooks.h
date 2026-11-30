/* JA2 PPC: tactical test hooks shared by the Mac autotest (ja2_autotest.c)
 * and the host build (tools/host/sgp_host.c). The game side lives in
 * ja2_ppc_unported.c (JA2PPCTestQuery, JA2PPCTestScreenPos).
 *
 *   check KEY OP N          fail unless the value compares (== != < <= > >=)
 *   waitcheck KEY OP N MS   wait until it does, fail after MS milliseconds
 *   state                   log every value
 *   if KEY OP N COMMAND...  run COMMAND only when the condition holds
 *   move_at / click_at WHAT [right]
 *                           WHAT = merc | enemy (nearest seen one inside the
 *                           tactical view) | grid N | rel DX DY */

#ifndef JA2_TEST_HOOKS_H
#define JA2_TEST_HOOKS_H

#include <stdio.h>
#include <string.h>

int JA2PPCTestQuery(const char *key, long *value);
int JA2PPCTestScreenPos(const char *what, int *x, int *y);

static const char *const gJA2TestKeys[] = {
    "turnbased", "team", "ui_mode", "msgbox", "player_or_box", "minutes", "world_items", "ambients", "lights", "light_level", "mercs", "enemies",
    "enemies_seen", "enemy_life", "enemy_on_screen", "enemy_grid", "merc_id", "merc_grid",
    "merc_life", "merc_ap", "merc_ammo", "merc_hand", "merc_items",
    "merc_moving", NULL
};

/* Parses "KEY OP N"; returns -1 on a syntax error or unknown key, else
 * whether the condition holds. *text gets "key=value". */
static int JA2TestCheck(const char *argument, char *text, size_t size)
{
    char key[32], op[4];
    long want, have;
    int ok;

    if (sscanf(argument, "%31s %3s %ld", key, op, &want) != 3 || !JA2PPCTestQuery(key, &have)) {
        snprintf(text, size, "bad check '%s'", argument);
        return -1;
    }
    if (!strcmp(op, "==")) ok = have == want;
    else if (!strcmp(op, "!=")) ok = have != want;
    else if (!strcmp(op, "<")) ok = have < want;
    else if (!strcmp(op, "<=")) ok = have <= want;
    else if (!strcmp(op, ">")) ok = have > want;
    else if (!strcmp(op, ">=")) ok = have >= want;
    else {
        snprintf(text, size, "bad operator '%s'", op);
        return -1;
    }
    snprintf(text, size, "%s %s %ld (%s=%ld)", key, op, want, key, have);
    return ok;
}

static void JA2TestState(char *text, size_t size)
{
    size_t used = 0;
    int i;

    text[0] = 0;
    for (i = 0; gJA2TestKeys[i] != NULL && used + 1 < size; i++) {
        long value;

        if (JA2PPCTestQuery(gJA2TestKeys[i], &value)) {
            used += snprintf(text + used, size - used, "%s%s=%ld", used ? " " : "", gJA2TestKeys[i], value);
        }
    }
}

/* "if KEY OP N COMMAND...": returns the condition (-1 on error) and points
 * *command at COMMAND. */
static int JA2TestIf(char *argument, char **command, char *text, size_t size)
{
    char *p = argument;
    int i;
    char saved;
    int result;

    for (i = 0; i < 3 && *p; i++) {
        while (*p == ' ') ++p;
        while (*p && *p != ' ') ++p;
    }
    while (*p == ' ') ++p;
    if (*p == 0) {
        snprintf(text, size, "bad if '%s'", argument);
        return -1;
    }
    saved = p[-1];
    p[-1] = 0;
    result = JA2TestCheck(argument, text, size);
    p[-1] = saved;
    *command = p;
    return result;
}

/* Splits a trailing " right" off WHAT; returns 1 for the right button. */
static int JA2TestRightButton(char *what)
{
    size_t length = strlen(what);

    if (length > 6 && !strcmp(what + length - 6, " right")) {
        what[length - 6] = 0;
        return 1;
    }
    return 0;
}

#endif
