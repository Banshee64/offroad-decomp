#include "offroad_types.h"
extern s32 __osSiAccessQueueEnabled;  /* __osSiAccessQueueEnabled */
extern u8 __osSiAccessQueue[]; /* __osSiAccessQueue */
extern void *siAccessBuf[];
extern void func_80061EF0(void *, void **, s32); /* osCreateMesgQueue */
extern s32 osSendMesg(void *, void *, s32);   /* osSendMesg */

/* __osSiCreateAccessQueue */
void __osSiCreateAccessQueue(void)
{
    __osSiAccessQueueEnabled = 1;
    func_80061EF0(__osSiAccessQueue, siAccessBuf, 1);
    osSendMesg(__osSiAccessQueue, 0, 0);
}
