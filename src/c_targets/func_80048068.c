/* kmc-flags: -g */
/* Reset three fields of a 16-byte runtime slot, then notify handle + 1. */
#include "offroad_dma_matching.h"
typedef struct {s16 a,b,c,d;u32 unused;float scale;} RuntimeSlot;
extern volatile RuntimeSlot D_80103380[];
extern void func_80054718(u32);
void func_80048068(u32 handle)
{
    D_80103380[handle].b=-1;
    D_80103380[handle].scale=1.0f;
    D_80103380[handle].d=0;
    func_80054718(handle+1);
}
