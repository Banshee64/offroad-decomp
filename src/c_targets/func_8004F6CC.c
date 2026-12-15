/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
extern volatile s32 gFbDrawing, gFbWaiting;

/* Spin until no framebuffer is being drawn or waiting (both indices negative). */
s32 GfxWaitIdle(s32 unused) /* callers pass 0 */
{
    while (gFbDrawing >= 0 || gFbWaiting >= 0) {
    }
    return 0;
}
