/* Dispatch the first matching unsigned object ID; the failure mask is not inverted. */
#include "offroad_dma_matching.h"
extern u32 *D_80094B54,D_8007F96C;
extern s32 (*D_8006D1E0[])(u32 *,u32,u32);
s32 func_80028460(u32 *object)
{
    u32 *entry=D_80094B54;
    u32 key=((u16 *)object)[12];
    SCHEDULER_RESULT(s32,result);
    while(entry[0]!=65535){
        if(entry[0]==key){result=D_8006D1E0[entry[1]](object,entry[1],entry[0]);goto done;}
        entry+=2;
    }
    object[5]&=D_8007F96C;
    result=0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
