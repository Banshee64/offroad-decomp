/* kmc-flags: -g */
#include "offroad_track.h"
#include "offroad_camera.h"
#include "offroad_race.h"
extern void TrackUnloadSections(void), TrackLoadSections(void);

/* Step each player's section until it holds the player's camera target
   (TrackSectionStep returns 0), then mark every window and unload/load sections. */
void TrackSettleSections(void)
{
    s32 i;
    s32 result;

    for (i = 0; i < gNumPlayers; i++) {
        do {
            result = TrackSectionStep(gPlayerSection[i], gCameraTargets[i]->pos.x, gCameraTargets[i]->pos.z);
            gPlayerSection[i] = gStepSection;
        } while (result);
    }
    for (i = 0; i < gNumPlayers; i++) {
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    }
    TrackUnloadSections();
    TrackLoadSections();
}
