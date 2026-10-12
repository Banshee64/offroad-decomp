/* Initialize the 200-entry, 20-byte descriptor-state free list. */
#include "offroad_dma_matching.h"
extern u8 D_80102340[],D_801032CC[];
extern u32 D_8012C338,D_80105EAC;
void func_80004160(void)
{
    u32 next=(u32)(unsigned long)D_801032CC;
    s32 offset=3960;
    do {
        *(u32 *)(D_80102340+offset)=next;
        offset-=20;next-=20;
    }while(offset>=0);
    *(u32 *)D_801032CC=0;
    D_8012C338=(u32)(unsigned long)D_80102340;
    D_80105EAC=0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
