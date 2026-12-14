/* kmc-flags: -g */
#include "offroad_track.h"
extern s32 gNumPlayers;
extern float *gCameraTargets[];
extern TrackSection *gPlayerSection[], *gStepSection;
extern s32 gWindowForward[];
extern s32 TrackSectionStep(TrackSection *, s32, s32);
extern void TrackMarkWindow(TrackSection *, s32, s32);
extern void TrackUnloadSections(void), TrackLoadSections(void);

/* Step each player's section until it holds the player's camera target
   (TrackSectionStep returns 0), then mark every window and unload/load sections. */
void TrackSettleSections(void)
{
    s32 i;
    s32 result;

    for (i = 0; i < gNumPlayers; i++) {
        do {
            result = TrackSectionStep(gPlayerSection[i], gCameraTargets[i][12], gCameraTargets[i][14]);
            gPlayerSection[i] = gStepSection;
        } while (result);
    }
    for (i = 0; i < gNumPlayers; i++) {
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    }
    TrackUnloadSections();
    TrackLoadSections();
}
