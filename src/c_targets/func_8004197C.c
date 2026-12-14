/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gPausePlayer;
extern s32 PauseMenuUpdate(void), PauseCheckStart(s32);

/* Pause handling for the frame: run the pause menu while paused, else check
 * for a pause press. Returns nonzero while the game is paused. */
s32 PauseUpdate(s32 mode)
{
    s32 result;
    if (gPausePlayer) result = PauseMenuUpdate();
    else result = PauseCheckStart(mode);
    return result;
}
