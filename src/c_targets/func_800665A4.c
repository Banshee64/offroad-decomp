#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
extern s32 __osSiAccessQueueEnabled;
extern void *siAccessBuf[];

/* __osSiCreateAccessQueue (also emitted at 0x80066550), inlined here */
static __inline__ void create_access_queue(void)
{
    __osSiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osSiAccessQueue, siAccessBuf, 1);
    osSendMesg(&__osSiAccessQueue, 0, 0);
}

/* __osSiGetAccess: takes the SI access token (blocking), creating the queue on
 * first use. __osSiRelAccess gives it back. */
void __osSiGetAccess(void)
{
    void *dummy;

    if (!__osSiAccessQueueEnabled) {
        create_access_queue();
    }
    osRecvMesg(&__osSiAccessQueue, &dummy, 1);
}
