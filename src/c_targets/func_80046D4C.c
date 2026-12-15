/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
#include "offroad_draw.h"
#include "offroad_race.h"

extern s32 gRetraceCount;
extern s32 D_80105EDC;

/* Zero the retrace and frame-tick counters, D_80105EDC and gScreenBlanked; returns 0. */
s32 FrameCountersReset(void) {
    gRetraceCount = 0;
    D_80105EDC = 0;
    gFrameTicks = 0;
    gFrameTicksMax = 0;
    gScreenBlanked = 0;
    return 0;
}
