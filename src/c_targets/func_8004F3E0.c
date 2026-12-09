/* kmc-flags: -g */
/* kmc-rodata: 0x80087B58 40 */
#include "offroad_types.h"

extern u8 D_802EA480[];
extern u8 D_802EEA60[];
extern u8 D_80333C30[];
extern u8 D_8032C100[];
extern u8 D_80311870[];
extern u8 D_802F2B70[];
extern u8 D_802BB8C0[];
extern u8 D_80297200[];
extern u8 D_802B07B0[];
extern u8 D_80322CE0[];
extern u8 D_803B5000[];
extern s32 gNumPlayers;
extern u32 gGfxLists;
extern u32 D_80105EC4;
extern u32 D_8015E5C0;
extern s32 GfxWaitIdle(s32);
extern void GfxBeginFrame(s32);

#define ALIGN16(p) (((u32)(p) + 15) >> 4)

/* Wait for the current frame, then place the two frame buffers after the
   end of the code/data loaded for `mode` (16-byte aligned) and split the
   space up to D_803B5000 between them. Each case shifts back by 4; GCC
   merges those shifts at the join, so an unknown mode skips it and keeps
   whatever was in `base` (retail behaviour). */
void GfxPlaceListBuffers(s32 mode)
{
    u32 base;
    u32 size;

    GfxWaitIdle(0);
    switch (mode) {
    case 0:
        base = ALIGN16(D_802EA480) << 4;
        break;
    case 1:
        base = ALIGN16(D_802EEA60) << 4;
        break;
    case 2:
        base = ALIGN16(D_80333C30) << 4;
        break;
    case 3:
        base = ALIGN16(D_8032C100) << 4;
        break;
    case 4:
        base = ALIGN16(D_80311870) << 4;
        break;
    case 5:
        base = ALIGN16(D_802F2B70) << 4;
        break;
    case 6:
        base = ALIGN16(D_802BB8C0) << 4;
        break;
    case 7:
        base = ALIGN16(D_80297200) << 4;
        break;
    case 8:
        base = ALIGN16(D_802B07B0) << 4;
        break;
    case 9:
        base = ALIGN16(D_80322CE0) << 4;
        break;
    }
    size = ((u32)D_803B5000 - base) & ~0x1F;
    size >>= 1;
    gGfxLists = base;
    D_80105EC4 = base + size;
    D_8015E5C0 = size;
    if (gNumPlayers == 2) {
        GfxBeginFrame(1);
    } else {
        GfxBeginFrame(0);
    }
}
