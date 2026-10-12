/* Acquire the first pending buffer when none is selected, then publish its state. */
#include "offroad_dma_matching.h"
extern volatile s32 D_801001E8;
extern u32 D_800971D0,D_80096374,D_8009599C,D_80103894;
extern u32 D_80105EB0[],D_80105EBC[],D_80105EC0[];
s32 func_8004F538(void)
{
    s32 index=0;
    u32 offset;
    SCHEDULER_RESULT(s32,result);
    if(D_801001E8<0)goto search;
    goto selected;
found:
    *(u32 *)((u8 *)D_80105EBC+offset)=0;
    D_801001E8=index;
selected:
    {
        u32 first=D_801001E8,second=D_801001E8;
        u32 buffer;
        D_80096374=D_800971D0;
        buffer=D_80105EB0[first*5];
        D_80105EC0[second*5]=D_8009599C;
        D_80103894=buffer;
        result=0;
    }
    goto done;
search:
    offset=0;
    do {
        if(*(u32 *)((u8 *)D_80105EBC+offset))goto found;
        index++;offset+=20;
    }while(index<2);
    result=-1;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
