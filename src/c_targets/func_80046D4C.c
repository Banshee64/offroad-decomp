/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 gRetraceCount;
extern s32 D_80105EDC;
extern s32 gFrameTicks;
extern s32 gFrameTicksMax;
extern s32 gScreenBlanked;

/* Clear the shared runtime flags and report the reset result. */
s32 FrameCountersReset(void) {
    gRetraceCount = 0;
    D_80105EDC = 0;
    gFrameTicks = 0;
    gFrameTicksMax = 0;
    gScreenBlanked = 0;
    return 0;
}
