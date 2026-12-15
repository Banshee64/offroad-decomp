#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
extern s32 __osSiAccessQueueEnabled;
extern void *siAccessBuf[];

/* __osSiCreateAccessQueue: creates the one-message SI access queue and puts the
 * token message in it, so the first __osSiGetAccess does not block. */
void __osSiCreateAccessQueue(void)
{
    __osSiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osSiAccessQueue, siAccessBuf, 1);
    osSendMesg(&__osSiAccessQueue, 0, 0);
}
