/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80101B1C;
extern u32 D_80090440[], D_80101F30[];
extern u32 D_80103BF0[];
void func_800313CC(void)
{
    s32 i;
    u32 *rec;
    for (i = 0; i < D_80101B1C; i++) {
        rec = &D_80103BF0[i * 189];
        rec[5] = D_80090440[i];
        rec[6] = D_80101F30[i];
    }
}
