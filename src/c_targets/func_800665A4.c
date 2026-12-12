#include "offroad_types.h"
extern s32 __osSiAccessQueueEnabled;  /* __osSiAccessQueueEnabled */
extern u8 __osSiAccessQueue[]; /* __osSiAccessQueue */
extern void *siAccessBuf[];
extern void func_80061EF0(void *, void **, s32); /* osCreateMesgQueue */
extern s32 osSendMesg(void *, void *, s32);   /* osSendMesg */
extern s32 func_800623F0(void *, void **, s32);  /* osRecvMesg */

/* __osSiCreateAccessQueue (also emitted at 0x80066550), inlined here */
static __inline__ void create_access_queue(void)
{
    __osSiAccessQueueEnabled = 1;
    func_80061EF0(__osSiAccessQueue, siAccessBuf, 1);
    osSendMesg(__osSiAccessQueue, 0, 0);
}

/* __osSiGetAccess */
void __osSiGetAccess(void)
{
    void *dummy;

    if (!__osSiAccessQueueEnabled) {
        create_access_queue();
    }
    func_800623F0(__osSiAccessQueue, &dummy, 1);
}
