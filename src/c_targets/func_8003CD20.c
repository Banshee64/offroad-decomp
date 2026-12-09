/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006EB10[], D_8006EB34[];
extern u32 D_8009708C, D_801001C8, D_800971B8, D_80090420;
extern u32 D_8010011C, D_8010012C, D_8015E63C, D_80096180;
extern float D_800963D0, D_800963D4;
extern u32 AssetDescUnpack(u32, u32 *);
void HudLoadTrackSprite(u32 index)
{
    D_8009708C = index * 2;
    D_800971B8 = AssetDescUnpack(D_8006EB10[index], &D_801001C8);
    D_80090420 = 5;
    D_8010011C = 0;
    D_8010012C = 0;
    D_8015E63C = 10;
    D_80096180 = D_8006EB34[index];
    D_800963D0 = 180.0f;
    D_800963D4 = -154.0f;
}
