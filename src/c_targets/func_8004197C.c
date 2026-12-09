/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gPausePlayer;
extern s32 PauseMenuUpdate(void), PauseCheckStart(s32);

s32 PauseUpdate(s32 mode)
{
    s32 result;
    if (gPausePlayer) result = PauseMenuUpdate();
    else result = PauseCheckStart(mode);
    return result;
}
