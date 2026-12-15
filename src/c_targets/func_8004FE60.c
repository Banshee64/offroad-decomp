/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"

/* Ask VideoEventThread to start the next task (message 4). */
void VideoKick(void)
{
    osSendMesg(&gVideoQueue, (OSMesg)4, 1);
}
