/* kmc-flags: -g */
/* arg0 minus gCameraTrackDist[0]; with two players (gNumPlayers == 2), the
   smaller of that and arg0 minus gCameraTrackDist[1]. `best = a` is written in both
   arms: one copy before the branch is propagated away, but per-arm copies
   keep `a` and `best` apart (retail's move in the bne delay slot). */
#include "offroad_types.h"
extern s32 gCameraTrackDist[];
extern s32 gNumPlayers;

s32 CameraProgressDelta(s32 arg0)
{
    s32 a = arg0 - gCameraTrackDist[0];
    s32 best;

    if (gNumPlayers == 2) {
        best = a;
        arg0 -= gCameraTrackDist[1];
        if (arg0 < best) {
            best = arg0;
        }
    } else {
        best = a;
    }
    return best;
}
