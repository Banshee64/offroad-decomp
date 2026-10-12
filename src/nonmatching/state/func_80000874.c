/* Move an eligible object one slot earlier in the ordered object table. */
#include "offroad_dma_matching.h"
extern u32 *D_80105FA4[];
void func_80000874(u32 *object)
{
    u32 index=object[25];
    u32 *previous;
    if(!index)goto done;
    previous=D_80105FA4[index];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    if(!previous)goto done;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    if((s32)object[21]<=(s32)previous[21])goto done;
    if(object[0]&previous[0]&8)goto done;
    object[25]=index-1;
    previous[25]=index;
    (D_80105FA4+1)[object[25]]=object;
    (D_80105FA4+1)[previous[25]]=previous;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
