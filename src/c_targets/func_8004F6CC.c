/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile s32 gFbDrawing, gFbWaiting;

/* Spin until both words become negative. */
s32 GfxWaitIdle(void)
{
    while (gFbDrawing >= 0 || gFbWaiting >= 0) {
    }
    return 0;
}
