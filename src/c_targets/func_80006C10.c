/* kmc-flags: -g */
/* Distance of a progress value ahead of the camera: progress minus gCameraTrackDist[0]; with two players (gNumPlayers == 2), the
   smaller of that and progress minus gCameraTrackDist[1]. `best = gap` is written in both
   arms: one copy before the branch is propagated away, but per-arm copies
   keep `gap` and `best` apart (retail's move in the bne delay slot). */
#include "offroad_types.h"
#include "offroad_race.h"
extern s32 gCameraTrackDist[];

s32 CameraProgressDelta(s32 progress)
{
    s32 gap = progress - gCameraTrackDist[0];
    s32 best;

    if (gNumPlayers == 2) {
        best = gap;
        progress -= gCameraTrackDist[1];
        if (progress < best) {
            best = progress;
        }
    } else {
        best = gap;
    }
    return best;
}
