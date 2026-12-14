/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gVideoQueue[];
extern s32 osSendMesg(void *, u32, s32);

/* Ask VideoEventThread to start the next task (message 4). */
void VideoKick(void)
{
    osSendMesg(gVideoQueue, 4, 1);
}
