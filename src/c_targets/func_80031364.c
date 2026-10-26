/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80101B1C;
extern u32 D_80103BF0[], D_80090440[], D_80101F30[];

/* Saves each racer's two split counters into D_80090440/D_80101F30 and clears them. */
void func_80031364(void)
{
    s32 i;
    u32 *record;
    u32 saved;

    for (i = 0; i < D_80101B1C; i++) {
        record = &D_80103BF0[i * 189];
        D_80090440[i] = record[5];
        saved = record[6];
        record[5] = 0;
        D_80101F30[i] = saved;
        record[6] = 0;
    }
}
