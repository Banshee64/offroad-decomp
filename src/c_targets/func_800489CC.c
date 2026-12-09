/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern s32 gNumPlayers;
extern u32 gPlayerSection[], gWindowForward[];
extern void TrackMarkWindow(u32, s32, u32), TrackLoadSections(void);
void TrackRefreshWindows(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++)
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    TrackLoadSections();
}
