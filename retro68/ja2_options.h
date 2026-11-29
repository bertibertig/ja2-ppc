#ifndef JA2_OPTIONS_H
#define JA2_OPTIONS_H

#include <Quickdraw.h>

void JA2OptionsLoad(void);
Boolean JA2OptionsSkipIntros(void);
Boolean JA2OptionsShowFPS(void);
unsigned long JA2OptionsProfileFrames(void);
Boolean JA2OptionsProfileUncapped(void);
const char *JA2OptionsProfileLabel(void);
const char *JA2OptionsAutotestScript(void);
/* Taken over from RA2/Siedler 4 PPC (docs/plan.md, m3.4). */
unsigned long JA2OptionsYieldTicks(void);     /* yield_ticks, default 600 */
unsigned long JA2OptionsLoadYieldTicks(void); /* load_yield_ticks, default 12 */
Boolean JA2OptionsDirectPresent(void);        /* direct_present=copybits (default) | sdl */
Boolean JA2OptionsSwitchDisplay(void);        /* display_mode=switch | window (default) */
Boolean JA2OptionsRecordInput(void);          /* record_input, default 0 */

#endif
