/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000;
extern u32 D_8007F96C;
extern s16 *D_80081830;
extern s32 D_800D5924;
/* 36-byte schedule records; context[7]/[8] and state[2]/[3] name a table and index. */
typedef struct { u32 id; u32 flags; u32 data[7]; } Record;
extern void func_80048068(u32),func_80043EBC(u32,s32),func_8002F42C(void);
void func_8002F2FC(void)
{
    u32 *context=D_80106000;
    /* Retain this state block even if a callback replaces the live context. */
    u32 *state=context+5;
    u32 handle;
    if(!(((Record *)(unsigned long)context[7])[context[8]].flags&4)){
        u32 *object=(u32 *)(unsigned long)context[5];
        u32 *linked=(u32 *)(unsigned long)object[22];
        if(linked==context){
            u32 *owner;
            object[22]=0;
            owner=(u32 *)(unsigned long)linked[5];
            owner[5]&=~D_8007F96C;
        }
    }
    handle=state[5];
    if(handle){
        if(state[6]==(u32)(s32)D_80081830[handle*8+1])func_80048068(handle);
        if((((Record *)(unsigned long)state[2])[state[3]].flags&2) && D_80081830[0]<D_800D5924){
            D_80106000[3]|=1;
            func_80043EBC((u32)(unsigned long)func_8002F42C,0);
            return;
        }
    }
    func_80043EBC(D_80106000[1],-1);
}
