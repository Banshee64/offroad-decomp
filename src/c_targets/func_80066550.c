#include "offroad_types.h"
#include "offroad_audio.h"
extern s32 __osSiAccessQueueEnabled;
extern u8 __osSiAccessQueue[];
extern void *siAccessBuf[];
extern void osCreateMesgQueue(void *, void **, s32);
extern s32 osSendMesg(void *, void *, s32);

/* __osSiCreateAccessQueue: creates the one-message SI access queue and puts the
 * token message in it, so the first __osSiGetAccess does not block. */
void __osSiCreateAccessQueue(void)
{
    __osSiAccessQueueEnabled = 1;
    osCreateMesgQueue(__osSiAccessQueue, siAccessBuf, 1);
    osSendMesg(__osSiAccessQueue, 0, 0);
}
