/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern s32 gGameMode, gScreenBlanked, gPausePlayer, gPauseSelection;
extern volatile u32 gPadInputPressed[2];
extern void RumbleStop(s32), func_80053AC4(s32, s32);

s32 PauseCheckStart(s32 allowSecond)
{
    s32 result;
    if (gGameMode != 3 || gScreenBlanked != 0) {
        result = 0;
    } else {
        if (allowSecond == 0) {
            if (gPadInputPressed[0] & 4) {
                RumbleStop(0);
                RumbleStop(1);
                func_80053AC4(1, 3);
                gPausePlayer = 1;
                gPauseSelection = 0;
            }
        } else if (gPadInputPressed[0] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            func_80053AC4(1, 3);
            gPausePlayer = 1;
            gPauseSelection = 0;
        } else if (gPadInputPressed[1] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            func_80053AC4(1, 3);
            gPausePlayer = 2;
            gPauseSelection = 0;
        }
        result = gPausePlayer;
    }
    return result;
}
