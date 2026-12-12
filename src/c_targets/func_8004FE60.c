/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gVideoQueue[];
extern s32 osSendMesg(void *, u32, s32);

void VideoKick(void)
{
    osSendMesg(gVideoQueue, 4, 1);
}
