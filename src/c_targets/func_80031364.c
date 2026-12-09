/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gNumRacers;
extern u32 gRacers[], D_80090440[], D_80101F30[];

/* Saves each racer's two split counters into D_80090440/D_80101F30 and clears them. */
void func_80031364(void)
{
    s32 i;
    u32 *record;
    u32 saved;

    for (i = 0; i < gNumRacers; i++) {
        record = &gRacers[i * 189];
        D_80090440[i] = record[5];
        saved = record[6];
        record[5] = 0;
        D_80101F30[i] = saved;
        record[6] = 0;
    }
}
