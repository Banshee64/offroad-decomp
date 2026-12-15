/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_race.h"
extern void TrackLoadSections(void);
/* Mark every player's section window (TrackMarkWindow), then spawn the objects
   of sections that just entered a window (TrackLoadSections). */
void TrackRefreshWindows(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++)
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    TrackLoadSections();
}
