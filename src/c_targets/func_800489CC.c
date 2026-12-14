/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern s32 gNumPlayers;
extern u32 gPlayerSection[], gWindowForward[];
extern void TrackMarkWindow(u32, s32, u32), TrackLoadSections(void);
/* Mark every player's section window (TrackMarkWindow), then spawn the objects
   of sections that just entered a window (TrackLoadSections). */
void TrackRefreshWindows(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++)
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    TrackLoadSections();
}
