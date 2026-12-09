/* kmc-flags: -g */
/* kmc-rodata: 0x80087B58 40 */
#include "offroad_types.h"

extern u8 gTrack0DataEnd[];
extern u8 gTrack1DataEnd[];
extern u8 gTrack2DataEnd[];
extern u8 gTrack3DataEnd[];
extern u8 gTrack4DataEnd[];
extern u8 gTrack5DataEnd[];
extern u8 gTrack6DataEnd[];
extern u8 gTrack7DataEnd[];
extern u8 gTrack8DataEnd[];
extern u8 gMenuDataEnd[];
extern u8 gFramebufferMem[];
extern s32 gNumPlayers;
extern u32 gGfxLists;
extern u32 D_80105EC4;
extern u32 gGfxListSize;
extern s32 GfxWaitIdle(s32);
extern void GfxBeginFrame(s32);

#define ALIGN16(p) (((u32)(p) + 15) >> 4)

/* Wait for the current frame, then place the two frame buffers after the
   end of the code/data loaded for `mode` (16-byte aligned) and split the
   space up to gFramebufferMem between them. Each case shifts back by 4; GCC
   merges those shifts at the join, so an unknown mode skips it and keeps
   whatever was in `base` (retail behaviour). */
void GfxPlaceListBuffers(s32 mode)
{
    u32 base;
    u32 size;

    GfxWaitIdle(0);
    switch (mode) {
    case 0:
        base = ALIGN16(gTrack0DataEnd) << 4;
        break;
    case 1:
        base = ALIGN16(gTrack1DataEnd) << 4;
        break;
    case 2:
        base = ALIGN16(gTrack2DataEnd) << 4;
        break;
    case 3:
        base = ALIGN16(gTrack3DataEnd) << 4;
        break;
    case 4:
        base = ALIGN16(gTrack4DataEnd) << 4;
        break;
    case 5:
        base = ALIGN16(gTrack5DataEnd) << 4;
        break;
    case 6:
        base = ALIGN16(gTrack6DataEnd) << 4;
        break;
    case 7:
        base = ALIGN16(gTrack7DataEnd) << 4;
        break;
    case 8:
        base = ALIGN16(gTrack8DataEnd) << 4;
        break;
    case 9:
        base = ALIGN16(gMenuDataEnd) << 4;
        break;
    }
    size = ((u32)gFramebufferMem - base) & ~0x1F;
    size >>= 1;
    gGfxLists = base;
    D_80105EC4 = base + size;
    gGfxListSize = size;
    if (gNumPlayers == 2) {
        GfxBeginFrame(1);
    } else {
        GfxBeginFrame(0);
    }
}
