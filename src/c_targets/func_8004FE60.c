/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gVideoQueue[];
extern s32 func_80062570(void *, u32, s32);

void VideoKick(void)
{
    func_80062570(gVideoQueue, 4, 1);
}
