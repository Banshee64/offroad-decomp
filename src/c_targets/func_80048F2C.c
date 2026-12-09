/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gNumPlayers;
extern float *gCameraTargets[];
extern u32 *gPlayerSection[], *gStepSection;
extern s32 gWindowForward[];
extern s32 TrackSectionStep(u32 *, s32, s32);
extern void TrackMarkWindow(u32 *, s32, s32);
extern void TrackUnloadSections(void), TrackLoadSections(void);

/* Settles each player record on its window (retrying until the selector stops),
   then refreshes every player window. */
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
